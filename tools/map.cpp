// The map of the land and the length of the great walk: a tool for its makers.   lanymap [out.png] [x0 z0 metres pixels]
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include "core/jobs.hpp"
#include "world/land.hpp"
#include "world/place.hpp"
using namespace lany; using namespace mc;
int main(int argc, char** argv) {
    const Land land(1);
    const auto& loop = Land::loop();
    double all = 0;
    for (std::size_t k = 0; k < loop.size(); ++k) {
        const auto& a = loop[k]; const auto& b = loop[(k + 1) % loop.size()];
        const auto r = land.between(a.i, a.j, b.i, b.j);
        const auto c = land.cell(a.i, a.j);
        float steep = 0, wet = 1e9f; if (r) for (std::size_t q = 1; q < r->y.size(); ++q) steep = std::max(steep, std::abs(r->y[q] - r->y[q - 1]) / std::max(r->s[q] - r->s[q - 1], 0.1f)), wet = std::min(wet, r->y[q]);
        std::printf("%2zu %-26s %-10s at %8.0f %8.0f level %5.1f  road %6.0f m steepest %.2f lowest %.1f bridges %zu\n", k, a.name, nameOf(c->site.kind), c->site.at.x, c->site.at.z, c->site.level, r ? r->length() : -1.0f, steep, wet, r ? r->bridges.size() : 0);
        if (r) all += r->length(); else std::printf("   NO ROAD to %s\n", b.name);
    }
    for (const auto& [a, b] : Land::exits()) { const auto r = land.between(a.first, a.second, b.first, b.second); std::printf("exit %d,%d - %d,%d: %.0f m, %s\n", a.first, a.second, b.first, b.second, r ? r->length() : -1.0f, nameOf(land.cell(land.loop().size() && (a.first < 0) ? a.first : b.first, a.first < 0 ? a.second : b.second)->site.kind)); }
    std::printf("the walk: %.2f km\n", all / 1000);
    const auto t0 = std::chrono::steady_clock::now();
    Library l; l.make();
    std::printf("library: %zu models, %.2f million triangles, %.1f s\n", l.all.size(), l.millions(), std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
    for (std::size_t k = 0; k < l.all.size(); ++k) { const Model& m = l.all[k]; bool bad = m.lod[0].v.empty(); for (const auto& v : m.lod[0].v) bad |= !(length(v.at) < 1e5f); if (bad) std::printf("  model %zu is empty or broken\n", k); }
    {   const Places places(land, l); std::size_t n = 0, most = 0, souls = 0; const auto t1 = std::chrono::steady_clock::now(); std::mutex g; const Site s = land.cell(0, 0)->site; const int ci = static_cast<int>(s.at.x / kBlock), cj = static_cast<int>(s.at.z / kBlock);
        parallelFor(900, [&](int k) { const auto b = places.block(ci - 15 + k % 30, cj - 28 + k / 30); std::lock_guard<std::mutex> w(g); n += b->things.size(), most = std::max(most, b->things.size()), souls += b->souls.size(); });
        std::printf("900 blocks: %zu things, at most %zu in one, %zu souls, %.2f s\n", n, most, souls, std::chrono::duration<double>(std::chrono::steady_clock::now() - t1).count()); }
    if (argc < 2) return 0;
    const double x0 = argc > 4 ? std::atof(argv[2]) : -3500, z0 = argc > 4 ? std::atof(argv[3]) : -8500, size = argc > 4 ? std::atof(argv[4]) : 10000;
    const int n = argc > 5 ? std::atoi(argv[5]) : 1000, blocks = n / 50;
    std::vector<unsigned char> px(static_cast<std::size_t>(n * n * 3));
    parallelFor(blocks * blocks, [&](int b) {
        const int bx = b % blocks * 50, bz = b / blocks * 50; const double s = size / n;
        const auto near = land.near(x0 + bx * s - 20, z0 + bz * s - 20, x0 + (bx + 50) * s + 20, z0 + (bz + 50) * s + 20);
        for (int x = bx; x < bx + 50; ++x) for (int z = bz; z < bz + 50; ++z) {
            const double wx = x0 + x * s, wz = z0 + z * s; const float h = land.height(near, wx, wz), hx = land.height(near, wx + 4, wz), hz = land.height(near, wx, wz + 4);
            Ground g; land.ground(near, wx, wz, h, std::hypot(hx - h, hz - h) / 4, g);
            Vec3 c = h < 0 ? Vec3{0.03f, 0.08f, 0.12f} : lerp(g.tint, Vec3{0.02f, 0.05f, 0.015f}, g.forest * 0.8f); if (h > 0 && s > 3 && land.road(near, wx, wz).d < s) c = {0.7f, 0.5f, 0.3f};
            const float light = clampf(1.0f + ((hx - h) * 0.6f + (hz - h) * -0.4f) * 0.8f, 0.4f, 1.8f); c = c * light;
            unsigned char* p = &px[static_cast<std::size_t>((z * n + x) * 3)]; p[0] = static_cast<unsigned char>(255 * std::pow(saturate(c.x), 0.45f)), p[1] = static_cast<unsigned char>(255 * std::pow(saturate(c.y), 0.45f)), p[2] = static_cast<unsigned char>(255 * std::pow(saturate(c.z), 0.45f));
        }
    });
    if (size < 3000.0) {   // close to: what stands there, as dots; what stands where roads part, red
        const Places places(land, l);
        const auto dot = [&](double wx, double wz, Vec3 c, double r) { const int cx = static_cast<int>((wx - x0) / size * n), cz = static_cast<int>((wz - z0) / size * n), e = std::max(1, static_cast<int>(r / size * n)); for (int a = -e; a <= e; ++a) for (int b = -e; b <= e; ++b) if (a * a + b * b <= e * e && cx + a >= 0 && cx + a < n && cz + b >= 0 && cz + b < n) { unsigned char* p = &px[static_cast<std::size_t>(((cz + b) * n + cx + a) * 3)]; p[0] = static_cast<unsigned char>(c.x * 255), p[1] = static_cast<unsigned char>(c.y * 255), p[2] = static_cast<unsigned char>(c.z * 255); } };
        for (int i = static_cast<int>(std::floor(x0 / kBlock)); i * kBlock < x0 + size; ++i) for (int j = static_cast<int>(std::floor(z0 / kBlock)); j * kBlock < z0 + size; ++j) {
            const auto b = places.block(i, j);
            const auto in = [](const Set& s, int m) { return m >= s.first && m < s.first + s.many; };
            for (const Thing& t : b->things) { const int m = t.model; const bool stop = in(l.solar, m) || in(l.halt, m) || in(l.armWell, m) || in(l.storehouse, m) || in(l.shrine, m), house = in(l.khata, m) || in(l.barn, m) || in(l.whiteChurch, m) || in(l.church, m), tree = in(l.oak, m) || in(l.birch, m) || in(l.poplar, m) || in(l.willow, m) || in(l.apple, m) || in(l.cherry, m) || in(l.pine, m); if (stop || house || tree) dot(i * kBlock + static_cast<double>(t.at.x), j * kBlock + static_cast<double>(t.at.z), stop ? Vec3{0.9f, 0.1f, 0.05f} : house ? Vec3{0.95f, 0.93f, 0.85f} : Vec3{0.12f, 0.25f, 0.10f}, stop ? 6.0 : house ? 5.0 : 2.5); }
        }
    }
    stbi_write_png(argv[1], n, n, 3, px.data(), n * 3);
}
