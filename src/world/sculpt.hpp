// Shaping in the round: a body is given by how far each point is from its surface; this finds the surface and lays a net over it.
#pragma once

#include <array>
#include <unordered_map>

#include "world/shape.hpp"

namespace lany::sculpt {

inline float ell(Vec3 p, Vec3 r) { const Vec3 a{p.x / r.x, p.y / r.y, p.z / r.z}, b{a.x / r.x, a.y / r.y, a.z / r.z}; const float k = mc::length(a); return k * (k - 1.0f) / std::max(mc::length(b), 1e-5f); }
inline float cap(Vec3 p, Vec3 a, Vec3 b, float ra, float rb) { const Vec3 d = b - a, q = p - a; const float t = mc::saturate(mc::dot(q, d) / std::max(mc::dot(d, d), 1e-9f)); return mc::length(q - d * t) - mc::lerp(ra, rb, t); }
inline float box(Vec3 p, Vec3 h, float r) { const Vec3 q{std::abs(p.x) - h.x + r, std::abs(p.y) - h.y + r, std::abs(p.z) - h.z + r}, o{std::max(q.x, 0.0f), std::max(q.y, 0.0f), std::max(q.z, 0.0f)}; return mc::length(o) + std::min(std::max({q.x, q.y, q.z}), 0.0f) - r; }
inline float disc(Vec3 p, float wide, float high, float r) { const float a = std::hypot(p.x, p.z) - wide + r, b = std::abs(p.y) - high + r; return std::hypot(std::max(a, 0.0f), std::max(b, 0.0f)) + std::min(std::max(a, b), 0.0f) - r; }
inline float join(float a, float b, float k) { const float h = std::max(k - std::abs(a - b), 0.0f) / k; return std::min(a, b) - h * h * k * 0.25f; }
inline float cut(float a, float b, float k) { return -join(-a, b, k); }      // a without b
inline float both(float a, float b, float k) { return -join(-a, -b, k); }
inline float hash(int x, int y, int z) { std::uint32_t h = static_cast<std::uint32_t>(x) * 374761393u + static_cast<std::uint32_t>(y) * 668265263u + static_cast<std::uint32_t>(z) * 2147483647u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xffffu) / 65535.0f; }
inline float noise(float x, float y, float z) {
    const float a = std::floor(x), b = std::floor(y), c = std::floor(z);
    const int i = static_cast<int>(a), j = static_cast<int>(b), k = static_cast<int>(c);
    const auto e = [](float t) { return t * t * (3.0f - 2.0f * t); };
    const float u = e(x - a), v = e(y - b), w = e(z - c);
    const auto l = [&](int q) { return mc::lerp(mc::lerp(hash(i, j, q), hash(i + 1, j, q), u), mc::lerp(hash(i, j + 1, q), hash(i + 1, j + 1, q), u), v); };
    return mc::lerp(l(k), l(k + 1), w);
}

struct Paint { Vec3 tint{0.5f, 0.5f, 0.5f}; int layer = 0; float shade = 1.0f; };
struct Weights { std::array<std::uint8_t, 4> bone{0, 0, 0, 0}, much{255, 0, 0, 0}; };

// far: how far from the surface. region: which of the thing's own measures holds there (a sleeve, a chest). lay(p, region): u, v in metres and after how many u comes round again.
template <class Far, class Region, class Lay, class Colour, class Weigh, class Hidden>
void net(Mesh& m, Mat mat, Vec3 lo, Vec3 hi, float cell, const Far& far, const Region& region, const Lay& lay, const Colour& colour, const Weigh& weigh, const Hidden& hidden) {
    const int nx = static_cast<int>(std::ceil((hi.x - lo.x) / cell)) + 2, ny = static_cast<int>(std::ceil((hi.y - lo.y) / cell)) + 2, nz = static_cast<int>(std::ceil((hi.z - lo.z) / cell)) + 2;
    lo = lo - Vec3{0.5f, 0.5f, 0.5f} * cell;
    const auto at = [&](int x, int y, int z) { return static_cast<std::size_t>(x) + static_cast<std::size_t>(nx) * (static_cast<std::size_t>(y) + static_cast<std::size_t>(ny) * static_cast<std::size_t>(z)); };
    const auto spot = [&](int x, int y, int z) { return lo + Vec3{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)} * cell; };
    std::vector<float> d(at(0, 0, nz), 1.0f);
    constexpr int B = 8;
    const float close = cell * (static_cast<float>(B) * 0.8661f * 1.5f + 1.5f);
    std::vector<std::array<int, 3>> live;
    for (int z = 0; z < nz; z += B) for (int y = 0; y < ny; y += B) for (int x = 0; x < nx; x += B) {
        const float mid = far(spot(x, y, z) + Vec3{1, 1, 1} * (cell * static_cast<float>(B - 1) * 0.5f));
        const bool here = std::abs(mid) < close;
        if (here) live.push_back({x, y, z});
        else if (mid > 0.0f) continue;
        const auto fill = [&](int x0, int y0, int z0, int by, bool look, float v) { for (int c = z0; c < std::min(z0 + by, nz); ++c) for (int b = y0; b < std::min(y0 + by, ny); ++b) for (int a = x0; a < std::min(x0 + by, nx); ++a) d[at(a, b, c)] = look ? far(spot(a, b, c)) : v; };
        if (!here) { fill(x, y, z, B, false, -1.0f); continue; }
        constexpr int H = B / 2;
        const float near = cell * (static_cast<float>(H) * 0.8661f * 1.5f + 1.5f);
        for (int k = 0; k < 8; ++k) {
            const int a = x + (k & 1) * H, b = y + ((k >> 1) & 1) * H, c = z + (k >> 2) * H;
            const float m2 = far(spot(a, b, c) + Vec3{1, 1, 1} * (cell * static_cast<float>(H - 1) * 0.5f));
            if (std::abs(m2) >= near) { fill(a, b, c, H, false, m2 > 0.0f ? 1.0f : -1.0f); continue; }
            constexpr int Q = H / 2;
            const float by = cell * (static_cast<float>(Q) * 0.8661f * 1.5f + 1.5f);
            for (int e = 0; e < 8; ++e) {
                const int a1 = a + (e & 1) * Q, b1 = b + ((e >> 1) & 1) * Q, c1 = c + (e >> 2) * Q;
                const float m3 = far(spot(a1, b1, c1) + Vec3{1, 1, 1} * (cell * static_cast<float>(Q - 1) * 0.5f));
                fill(a1, b1, c1, Q, std::abs(m3) < by, m3 > 0.0f ? 1.0f : -1.0f);
            }
        }
    }
    struct Knot { Vec3 p, n; int region; bool hidden; };
    std::vector<Knot> knots;
    std::unordered_map<std::size_t, int> of;
    const auto grad = [&](Vec3 p, float e) { const float a = far(p + Vec3{e, -e, -e}), b = far(p + Vec3{-e, -e, e}), c = far(p + Vec3{-e, e, -e}), g = far(p + Vec3{e, e, e}); return Vec3{a - b - c + g, c + g - a - b, b + g - a - c} * 0.5f; };      // (four looks do for six)
    const auto knot = [&](int x, int y, int z) {
        const std::size_t id = at(x, y, z);
        if (const auto f = of.find(id); f != of.end()) return f->second;
        Vec3 sum{0, 0, 0};
        int many = 0;
        float q[8];
        for (int k = 0; k < 8; ++k) q[k] = d[at(x + (k & 1), y + ((k >> 1) & 1), z + (k >> 2))];
        for (int k = 0; k < 8; ++k) for (int b = 1; b < 8; b <<= 1) if (!(k & b) && (q[k] < 0.0f) != (q[k | b] < 0.0f)) {
            const float t = q[k] / (q[k] - q[k | b]);
            Vec3 e{static_cast<float>(k & 1), static_cast<float>((k >> 1) & 1), static_cast<float>(k >> 2)};
            (b == 1 ? e.x : b == 2 ? e.y : e.z) += t, sum = sum + e, ++many;
        }
        Vec3 p = spot(x, y, z) + sum * (cell / static_cast<float>(std::max(many, 1)));
        Vec3 n = grad(p, cell * 0.4f);
        const float l = mc::length(n) / (0.8f * cell);
        n = mc::normalize(n);
        if (l > 0.3f) p = p - n * mc::clampf(far(p) / l, -0.45f * cell, 0.45f * cell);
        knots.push_back({p, n, region(p), hidden(p)});
        return of[id] = static_cast<int>(knots.size()) - 1;
    };
    m.of(mat, m.tint);
    std::unordered_map<std::uint64_t, std::uint32_t> put;
    const auto corner = [&](int k, int reg, float near) {
        const Knot& q = knots[static_cast<std::size_t>(k)];
        const Vec3 w = lay(q.p, reg);
        int turns = 0;
        if (w.z > 0.0f && near < 1e8f) turns = static_cast<int>(std::lround((near - w.x) / w.z));
        const std::uint64_t key = (static_cast<std::uint64_t>(k) << 8) | static_cast<std::uint64_t>((reg & 15) << 4) | static_cast<std::uint64_t>((turns + 4) & 15);
        if (const auto f = put.find(key); f != put.end()) return f->second;
        const Paint c = colour(q.p, q.n, reg);
        m.tint = c.tint, m.layer = c.layer;
        const float open = 0.42f + 0.58f * mc::saturate(far(q.p + q.n * 0.028f) / 0.028f);
        const std::uint32_t id = m.put(q.p, q.n, w.x + static_cast<float>(turns) * w.z, w.y, c.shade * open);
        const Weights b = weigh(q.p);
        for (std::size_t e = 0; e < 4; ++e) m.v[id].bone[e] = b.bone[e], m.v[id].much[e] = b.much[e];
        return put[key] = id;
    };
    const auto quad = [&](int a, int b, int c, int e, bool flip) {
        const auto K = [&](int k) -> const Knot& { return knots[static_cast<std::size_t>(k)]; };
        if (K(a).hidden && K(b).hidden && K(c).hidden && K(e).hidden) return;
        const int reg = K(a).region;
        const float u = lay(K(a).p, reg).x;
        const std::uint32_t q[4] = {corner(a, reg, u), corner(b, reg, u), corner(c, reg, u), corner(e, reg, u)};
        if (mc::length(K(a).p - K(c).p) < mc::length(K(b).p - K(e).p)) { if (flip) m.tri(q[0], q[2], q[1]), m.tri(q[0], q[3], q[2]); else m.tri(q[0], q[1], q[2]), m.tri(q[0], q[2], q[3]); }
        else if (flip) m.tri(q[0], q[3], q[1]), m.tri(q[1], q[3], q[2]);
        else m.tri(q[0], q[1], q[3]), m.tri(q[1], q[2], q[3]);
    };
    for (const auto& l : live) for (int z = l[2]; z < std::min(l[2] + B, nz - 1); ++z) for (int y = l[1]; y < std::min(l[1] + B, ny - 1); ++y) for (int x = l[0]; x < std::min(l[0] + B, nx - 1); ++x) {
        const bool in = d[at(x, y, z)] < 0.0f;
        if (y && z && in != (d[at(x + 1, y, z)] < 0.0f)) quad(knot(x, y - 1, z - 1), knot(x, y, z - 1), knot(x, y, z), knot(x, y - 1, z), !in);
        if (x && z && in != (d[at(x, y + 1, z)] < 0.0f)) quad(knot(x - 1, y, z - 1), knot(x - 1, y, z), knot(x, y, z), knot(x, y, z - 1), !in);
        if (x && y && in != (d[at(x, y, z + 1)] < 0.0f)) quad(knot(x - 1, y - 1, z), knot(x, y - 1, z), knot(x, y, z), knot(x - 1, y, z), !in);
    }
    m.layer = 0;
}

}  // namespace lany::sculpt
