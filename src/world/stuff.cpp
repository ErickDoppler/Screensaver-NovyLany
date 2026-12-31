#include "world/stuff.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <functional>
#include <thread>

#include "core/mathx.hpp"

namespace lany {
namespace {
using mc::Vec2;
using mc::Vec3;
using mc::clampf;
using mc::smoothstep;

constexpr int kS = kStuffSize;
constexpr float kPi2 = 6.2831853f;
// how many metres each square is wide (the shaders have the same table)
constexpr float kWide[kStuffLayers] = {2.0f, 1.0f, 1.0f, 2.0f, 3.0f, 1.0f, 0.12f, 0.5f, 1.0f, 1.0f, 0.7f, 0.25f, 0.12f, 2.0f, 2.0f, 2.0f, 0.6f};

std::uint32_t mixed(std::uint32_t h) { h ^= h >> 16, h *= 0x7feb352du, h ^= h >> 15, h *= 0x846ca68bu, h ^= h >> 16; return h; }
float dice(int x, int y, int s) { return static_cast<float>(mixed(static_cast<std::uint32_t>(x) * 0x9E3779B1u ^ static_cast<std::uint32_t>(y) * 0x85EBCA77u ^ static_cast<std::uint32_t>(s) * 0xC2B2AE3Du) >> 8) / 16777216.0f; }
int wrap(int a, int n) { a %= n; return a < 0 ? a + n : a; }
// Smooth noise, 0 to 1, that repeats after px and py of its cells.
float nz(float x, float y, int px, int py, int s) {
    const float fx = std::floor(x), fy = std::floor(y);
    const int i = static_cast<int>(fx), j = static_cast<int>(fy);
    float a = x - fx, b = y - fy;
    a = a * a * a * (a * (a * 6.0f - 15.0f) + 10.0f), b = b * b * b * (b * (b * 6.0f - 15.0f) + 10.0f);
    const int i0 = wrap(i, px), i1 = wrap(i + 1, px), j0 = wrap(j, py), j1 = wrap(j + 1, py);
    const float l = dice(i0, j0, s) + (dice(i1, j0, s) - dice(i0, j0, s)) * a, h = dice(i0, j1, s) + (dice(i1, j1, s) - dice(i0, j1, s)) * a;
    return l + (h - l) * b;
}
float fb(float u, float v, int fx, int fy, int octaves, int s) {
    float sum = 0.0f, w = 0.5f, all = 0.0f;
    for (int k = 0; k < octaves; ++k) sum += w * nz(u * static_cast<float>(fx), v * static_cast<float>(fy), fx, fy, s + k * 17), all += w, w *= 0.5f, fx *= 2, fy *= 2;
    return sum / all;
}
struct Cell { float first = 9.0f, second = 9.0f, id = 0.0f; };
Cell cells(float u, float v, int nx, int ny, int s, float loose = 0.9f) {
    const float x = u * static_cast<float>(nx), y = v * static_cast<float>(ny);
    const int i = static_cast<int>(std::floor(x)), j = static_cast<int>(std::floor(y));
    Cell c;
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) {
        const int p = wrap(i + a, nx), q = wrap(j + b, ny);
        const float dx = static_cast<float>(i + a) + 0.5f + loose * (dice(p, q, s) - 0.5f) - x, dy = static_cast<float>(j + b) + 0.5f + loose * (dice(p, q, s + 1) - 0.5f) - y, d = std::sqrt(dx * dx + dy * dy);
        if (d < c.first) c.second = c.first, c.first = d, c.id = dice(p, q, s + 2); else if (d < c.second) c.second = d;
    }
    return c;
}

struct Square {
    std::vector<float> h = std::vector<float>(kS * kS, 0.0f), rough = std::vector<float>(kS * kS, 0.8f), worn = std::vector<float>(kS * kS, 0.0f);
    std::vector<Vec3> c = std::vector<Vec3>(kS * kS, Vec3{1, 1, 1});
    void each(const std::function<void(float, float, std::size_t)>& f) { for (int y = 0; y < kS; ++y) for (int x = 0; x < kS; ++x) f((static_cast<float>(x) + 0.5f) / kS, (static_cast<float>(y) + 0.5f) / kS, static_cast<std::size_t>(y * kS + x)); }
    // One stalk, blade or lock: round, laid over whatever lies lower. All in parts of the square, its lift in metres.
    void stalk(Vec2 at, float way, float bend, float length, float half, float lift, float thick, Vec3 colour, float darkEnd = 0.0f) {
        const int steps = std::max(static_cast<int>(length * kS * 1.6f), 2);
        const float r = half * kS;
        const int reach = static_cast<int>(std::ceil(r));
        for (int k = 0; k <= steps; ++k) {
            const float t = static_cast<float>(k) / static_cast<float>(steps), a = way + bend * (t - 0.5f);
            const float px = at.x * kS, py = at.y * kS;
            for (int dy = -reach; dy <= reach; ++dy) for (int dx = -reach; dx <= reach; ++dx) {
                const float ix = std::floor(px) + static_cast<float>(dx), iy = std::floor(py) + static_cast<float>(dy), ox = ix + 0.5f - px, oy = iy + 0.5f - py, d = std::abs(ox * std::cos(a) - oy * std::sin(a)) / std::max(r, 0.6f);
                if (ox * ox + oy * oy > (r + 0.5f) * (r + 0.5f) || d > 1.0f) continue;
                const float top = lift + thick * std::sqrt(1.0f - d * d);
                const std::size_t id = static_cast<std::size_t>(wrap(static_cast<int>(iy), kS) * kS + wrap(static_cast<int>(ix), kS));
                if (top > h[id]) h[id] = top, c[id] = colour * ((0.72f + 0.28f * std::sqrt(1.0f - d * d)) * (1.0f - darkEnd * smoothstep(0.75f, 1.0f, t)));
            }
            at.x += std::sin(a) * length / static_cast<float>(steps), at.y += std::cos(a) * length / static_cast<float>(steps);
        }
    }
};

void paintOne(int layer, Square& q) {
    int throwOf = 0;
    const auto r = [&](float lo, float hi) { return lo + (hi - lo) * dice(++throwOf, layer, 991); };
    switch (layer) {
        case SPlaster:      // lime over clay: the hand's strokes in it, hair cracks, and places where it has come away
            q.each([&](float u, float v, std::size_t i) {
                const float wu = u + 0.05f * (fb(u, v, 4, 4, 3, 1) - 0.5f), wv = v + 0.05f * (fb(u, v, 4, 4, 3, 2) - 0.5f);
                const float strokes = nz(wu * 6.0f + 3.0f * nz(u * 3.0f, v * 3.0f, 3, 3, 3), wv * 40.0f, 6, 40, 4), sand = nz(u * 256.0f, v * 256.0f, 256, 256, 5), lumps = fb(u, v, 8, 8, 4, 6);
                const Cell k = cells(wu + 0.02f * (fb(u, v, 16, 16, 3, 7) - 0.5f), wv, 5, 5, 8);
                const float crack = (1.0f - smoothstep(0.004f, 0.020f, k.second - k.first)) * smoothstep(0.50f, 0.62f, fb(u, v, 3, 3, 2, 9));
                const float off = smoothstep(0.665f, 0.685f, fb(wu, wv, 5, 5, 5, 11)), rim = off * (1.0f - smoothstep(0.685f, 0.72f, fb(wu, wv, 5, 5, 5, 11)));
                const float straw = smoothstep(0.80f, 0.9f, nz(u * 90.0f + v * 30.0f, v * 24.0f, 90, 24, 12));
                q.h[i] = 0.0035f * lumps + 0.0011f * strokes + 0.0005f * sand - 0.0030f * crack - off * (0.0048f - 0.0012f * sand - 0.001f * straw);
                const Vec3 lime = Vec3{1.0f, 0.99f, 0.965f} * (0.90f + 0.13f * lumps + 0.045f * strokes + 0.03f * sand), clay = Vec3{0.66f, 0.50f, 0.345f} * (0.72f + 0.35f * fb(u, v, 32, 32, 3, 13) + 0.35f * straw);
                (void)clay, q.c[i] = lime * ((1.0f - 0.45f * crack) * (1.0f - 0.18f * rim)), q.worn[i] = off * (0.72f + 0.28f * sand), q.rough[i] = 0.92f;
            });
            break;
        case SThatch:       // reeds, combed down, a course over a course (v runs up the roof)
            for (auto& c : q.c) c = Vec3{0.30f, 0.27f, 0.22f};
            for (int k = 0; k < 5200; ++k) {
                const float l = r(0.62f, 1.25f), grey = r(0.0f, 1.0f), y = r(0.0f, 1.0f), course = std::fmod(y * 3.0f, 1.0f);
                q.stalk({r(0, 1), y}, 3.14159f + r(-0.10f, 0.10f), r(-0.12f, 0.12f), r(0.12f, 0.34f), r(0.0024f, 0.0046f), 0.002f + 0.012f * course + r(0.0f, 0.007f), 0.0035f, mc::lerp(Vec3{1.18f, 1.0f, 0.72f}, Vec3{0.92f, 0.92f, 0.90f}, grey) * l, 0.55f);
            }
            q.each([&](float u, float v, std::size_t i) { q.c[i] = q.c[i] * (0.62f + 0.55f * smoothstep(0.002f, 0.017f, q.h[i])) * (0.88f + 0.24f * fb(u, v, 5, 3, 3, 21)), q.rough[i] = 0.85f; });
            break;
        case SWood:         // old boards: the grain runs along v, round its knots; weather has opened it
            q.each([&](float u, float v, std::size_t i) {
                float x = u + 0.020f * (fb(u, v, 3, 2, 3, 31) - 0.5f), ring = 0.0f;
                for (int k = 0; k < 5; ++k) {
                    float dx = u - dice(k, 1, 33), dy = v - dice(k, 2, 33);
                    dx -= std::round(dx), dy -= std::round(dy);
                    const float s = 0.010f + 0.010f * dice(k, 3, 33), e = (dx * dx) / (s * s) + (dy * dy) / (s * s * 5.0f), d = std::exp(-e * 0.35f);
                    x += dx * d * -0.75f, ring = std::max(ring, std::exp(-e * 1.1f));
                }
                const float broad = nz(x * 22.0f, v * 1.0f, 22, 1, 34), mid = nz(x * 70.0f, v * 2.0f, 70, 2, 35), fine = nz(x * 190.0f, v * 7.0f, 190, 7, 36), split = smoothstep(0.80f, 0.90f, nz(x * 34.0f, v * 2.0f, 34, 2, 37)) * smoothstep(0.35f, 0.6f, nz(x * 34.0f + 9.0f, v * 5.0f, 34, 5, 38));
                q.h[i] = 0.0011f * mid + 0.0009f * fine + 0.0004f * broad - 0.0034f * split - 0.0006f * ring;
                q.c[i] = mc::lerp(Vec3{1.10f, 1.02f, 0.92f}, Vec3{0.74f, 0.70f, 0.67f}, 0.55f * broad + 0.45f * mid) * ((0.86f + 0.26f * fine) * (1.0f - 0.66f * split) * (1.0f - 0.55f * ring)), q.worn[i] = split, q.rough[i] = 0.80f;
            });
            break;
        case SStones: case SEarth: {
            const bool wall = layer == SStones;
            if (wall) q.each([&](float u, float v, std::size_t i) {      // field stones in clay
                const float wu = u + 0.030f * (fb(u, v, 6, 6, 3, 41) - 0.5f), wv = v + 0.030f * (fb(u, v, 6, 6, 3, 42) - 0.5f);
                const Cell k = cells(wu, wv, 6, 10, 43, 0.72f);
                const float e = k.second - k.first, body = smoothstep(0.05f, 0.30f, e), grain = fb(u, v, 24, 24, 4, 45), joint = 1.0f - smoothstep(0.05f, 0.12f, e);
                q.h[i] = 0.026f * std::sqrt(body) + 0.007f * grain * body + 0.003f * nz(u * 128.0f, v * 128.0f, 128, 128, 46) * joint;
                const Vec3 stone = mc::lerp(Vec3{0.92f, 0.94f, 1.0f}, Vec3{1.14f, 1.0f, 0.82f}, k.id) * (0.70f + 0.45f * dice(static_cast<int>(k.id * 9999.0f), 3, 47)) * (0.70f + 0.55f * grain);
                q.c[i] = mc::lerp(stone * (0.75f + 0.25f * body), Vec3{0.80f, 0.70f, 0.55f} * (0.62f + 0.3f * grain), joint), q.worn[i] = joint, q.rough[i] = 0.88f;
            });
            else q.each([&](float u, float v, std::size_t i) {           // trodden earth, crumbs and small stones
                const float lumps = fb(u, v, 6, 6, 5, 141), crumbs = fb(u, v, 48, 48, 3, 142), sand = nz(u * 256.0f, v * 256.0f, 256, 256, 143);
                const Cell a = cells(u, v, 26, 26, 144), b = cells(u + 0.013f, v, 60, 60, 147);
                const float big = a.id > 0.80f ? smoothstep(0.34f, 0.20f, a.first) : 0.0f, small = b.id > 0.66f ? smoothstep(0.36f, 0.22f, b.first) : 0.0f, stone = std::max(big, small);
                const Cell dry = cells(u + 0.02f * (lumps - 0.5f), v + 0.02f * (crumbs - 0.5f), 14, 14, 150);
                const float crack = (1.0f - smoothstep(0.01f, 0.05f, dry.second - dry.first)) * smoothstep(0.48f, 0.6f, fb(u, v, 4, 4, 2, 151)) * (1.0f - stone);
                q.h[i] = 0.018f * lumps + 0.006f * crumbs + 0.0012f * sand + 0.010f * big + 0.0045f * small - 0.007f * crack;
                q.c[i] = mc::lerp(Vec3{1.0f, 0.97f, 0.92f} * (0.55f + 0.50f * lumps + 0.35f * crumbs + 0.12f * sand), Vec3{1.25f, 1.24f, 1.22f} * (0.75f + 0.5f * (big > small ? a.id : b.id)), stone) * (1.0f - 0.5f * crack), q.worn[i] = stone, q.rough[i] = 0.9f;
            });
            break;
        }
        case SRock:
            q.each([&](float u, float v, std::size_t i) {
                const float wu = u + 0.10f * (fb(u, v, 3, 3, 4, 51) - 0.5f), wv = v + 0.10f * (fb(u, v, 3, 3, 4, 52) - 0.5f);
                float sum = 0.0f, w = 0.5f; int f = 3;
                for (int k = 0; k < 6; ++k) { const float o = 1.0f - std::abs(2.0f * nz(wu * static_cast<float>(f), wv * static_cast<float>(f), f, f, 53 + k) - 1.0f); sum += w * o * o, w *= 0.52f, f *= 2; }
                const Cell k = cells(wu, wv, 4, 6, 61);
                const float crack = 1.0f - smoothstep(0.006f, 0.05f, k.second - k.first), layers = nz(wu * 2.0f, wv * 22.0f, 2, 22, 63), grain = fb(u, v, 64, 64, 3, 64);
                q.h[i] = 0.085f * sum + 0.018f * layers + 0.006f * grain - 0.035f * crack;
                q.c[i] = mc::lerp(Vec3{0.92f, 0.95f, 1.0f}, Vec3{1.10f, 1.0f, 0.86f}, fb(u, v, 4, 4, 3, 65)) * ((0.50f + 0.45f * sum + 0.20f * layers + 0.25f * grain) * (1.0f - 0.5f * crack)), q.worn[i] = clampf(1.2f - sum * 1.1f + 0.4f * crack, 0.0f, 1.0f), q.rough[i] = 0.86f;
            });
            break;
        case SBark:         // long plates with deep clefts between them
            q.each([&](float u, float v, std::size_t i) {
                const float wu = u + 0.045f * (fb(u, v, 4, 5, 4, 71) - 0.5f), wv = v + 0.05f * (fb(u, v, 6, 6, 3, 72) - 0.5f);
                const Cell k = cells(wu, wv, 13, 4, 73);
                const float e = k.second - k.first, plate = smoothstep(0.02f, 0.38f, e), fibre = nz(wu * 90.0f, v * 9.0f, 90, 9, 75), flake = fb(u, v, 20, 12, 4, 76);
                q.h[i] = 0.013f * plate + 0.0035f * flake + 0.0016f * fibre;
                q.c[i] = mc::lerp(Vec3{0.42f, 0.37f, 0.33f}, Vec3{1.12f, 1.06f, 1.0f} * (0.78f + 0.25f * fibre + 0.25f * flake) * (0.88f + 0.24f * k.id), plate), q.worn[i] = 1.0f - plate, q.rough[i] = 0.9f;
            });
            break;
        case SWeave:        // linen: sixty-four threads each way, no two quite as thick
            q.each([&](float u, float v, std::size_t i) {
                const float x = u * 64.0f, y = v * 64.0f;
                const int a = static_cast<int>(x), b = static_cast<int>(y);
                const float fx = x - std::floor(x) - 0.5f, fy = y - std::floor(y) - 0.5f, wa = 0.43f + 0.05f * dice(a, 0, 81), wb = 0.43f + 0.05f * dice(b, 0, 82);
                const bool over = (a + b) % 2 == 0;
                const float up = std::sqrt(std::max(1.0f - fx * fx / (wa * wa), 0.0f)) * (over ? 1.0f : 0.45f) * (0.7f + 0.3f * std::cos(fy * 3.14159f)), across = std::sqrt(std::max(1.0f - fy * fy / (wb * wb), 0.0f)) * (over ? 0.45f : 1.0f) * (0.7f + 0.3f * std::cos(fx * 3.14159f));
                const float t = std::max(up, across), slub = up > across ? 0.95f + 0.1f * nz(static_cast<float>(a) + 0.5f, v * 12.0f, 64, 12, 83) : 0.95f + 0.1f * nz(u * 12.0f, static_cast<float>(b) + 0.5f, 12, 64, 84);
                q.h[i] = 0.0004f * t, q.c[i] = Vec3{1, 1, 1} * ((0.66f + 0.36f * t) * slub), q.rough[i] = 0.95f;
            });
            break;
        case SFolds:        // how cloth hangs: long soft folds that run together and part again, and small creases across them
            q.each([&](float u, float v, std::size_t i) {
                const float x = u * 8.0f + 2.6f * (fb(u, v, 3, 2, 3, 171) - 0.5f), y = v * 2.0f + 0.7f * fb(u, v, 2, 3, 2, 172), a = 1.0f - std::abs(2.0f * nz(x, y, 8, 2, 173) - 1.0f), b = 1.0f - std::abs(2.0f * nz(x * 2.0f + 3.0f, y * 2.0f, 16, 4, 174) - 1.0f), small = fb(u, v, 14, 22, 3, 175);
                const float soft = 0.70f * smoothstep(0.0f, 1.0f, a) + 0.30f * smoothstep(0.0f, 1.0f, b) * smoothstep(0.3f, 0.7f, fb(u, v, 3, 3, 2, 176));
                q.h[i] = 0.0125f * soft + 0.0024f * small, q.c[i] = Vec3{1, 1, 1} * (0.70f + 0.36f * soft + 0.08f * small), q.rough[i] = 0.95f;
            });
            break;
        case SMetal:        // painted plate: scratched, chipped, and brown where it is
            q.each([&](float u, float v, std::size_t i) {
                const float big = fb(u, v, 5, 5, 6, 91), chip = smoothstep(0.640f, 0.655f, big), near_ = smoothstep(0.56f, 0.64f, big), rust = fb(u, v, 40, 40, 4, 92), orange = fb(u, v, 90, 90, 2, 93);
                const float line = smoothstep(0.93f, 0.97f, nz(u * 14.0f + v * 150.0f, v * 6.0f, 14, 6, 94)) + smoothstep(0.94f, 0.98f, nz(u * 5.0f, v * 180.0f + u * 20.0f, 5, 180, 95));
                q.h[i] = 0.00012f * orange - chip * (0.00055f - 0.0006f * rust) - 0.00016f * clampf(line, 0.0f, 1.0f);
                q.c[i] = Vec3{1, 1, 1} * (0.92f + 0.16f * fb(u, v, 6, 6, 3, 96) + 0.30f * clampf(line, 0.0f, 1.0f));
                q.worn[i] = std::max(chip * (0.55f + 0.45f * rust), 0.20f * near_), q.rough[i] = clampf(0.30f + 0.34f * big, 0.0f, 1.0f);
            });
            break;
        case SBrick:
            q.each([&](float u, float v, std::size_t i) {
                const float wu = u + 0.004f * (fb(u, v, 20, 20, 2, 101) - 0.5f), wv = v + 0.004f * (fb(u, v, 20, 20, 2, 102) - 0.5f), y = wv * 12.0f, row = std::floor(y), x = wu * 4.0f + (wrap(static_cast<int>(row), 2) ? 0.5f : 0.0f), col = std::floor(x);
                const float ex = std::min(x - col, 1.0f - (x - col)) * 0.25f, ey = std::min(y - row, 1.0f - (y - row)) / 12.0f, e = std::min(ex, ey), body = smoothstep(0.004f, 0.010f, e), g = fb(u, v, 40, 40, 4, 103), id = dice(wrap(static_cast<int>(col), 4), wrap(static_cast<int>(row), 12), 104);
                q.h[i] = 0.007f * body + 0.0028f * g;
                q.c[i] = mc::lerp(Vec3{1.15f, 1.35f, 1.45f} * (0.75f + 0.3f * g), Vec3{1.0f, 0.95f + 0.12f * id, 0.92f + 0.12f * id} * ((0.66f + 0.55f * id) * (0.70f + 0.55f * g)), body), q.rough[i] = 0.88f;
            });
            break;
        case SShingle:      // split boards, a row over a row
            q.each([&](float u, float v, std::size_t i) {
                const float y = v * 4.0f, row = std::floor(y), f = y - row, x = u * 10.0f + (wrap(static_cast<int>(row), 2) ? 0.5f : 0.0f), col = std::floor(x), id = dice(wrap(static_cast<int>(col), 10), wrap(static_cast<int>(row), 4), 111), e = std::min(x - col, 1.0f - (x - col)), gap = 1.0f - smoothstep(0.02f, 0.06f, e);
                const float end = 0.03f + 0.09f * id, under = 1.0f - smoothstep(end, end + 0.05f, f), grain = nz(u * 150.0f, v * 4.0f + id * 4.0f, 150, 4, 112), mid = nz(u * 48.0f, v * 2.0f, 48, 2, 113);
                q.h[i] = (0.014f + 0.004f * id) * (1.0f - f) * (1.0f - under) + 0.0014f * grain - 0.010f * gap;
                q.c[i] = Vec3{1.0f, 0.97f, 0.93f} * ((0.62f + 0.55f * id) * (0.66f + 0.28f * grain + 0.28f * mid) * (1.0f - 0.62f * gap) * (1.0f - 0.60f * under)), q.worn[i] = std::max(gap, under), q.rough[i] = 0.85f;
            });
            break;
        case SStraw:
            for (auto& c : q.c) c = Vec3{0.34f, 0.28f, 0.18f};
            for (int k = 0; k < 4600; ++k) q.stalk({r(0, 1), r(0, 1)}, r(-0.38f, 0.38f) * (k % 5 ? 1.0f : 3.0f), r(-0.3f, 0.3f), r(0.10f, 0.36f), r(0.0030f, 0.0060f), r(0.0f, 0.012f), 0.003f, Vec3{1.12f, 1.0f, 0.76f} * r(0.62f, 1.28f));
            q.each([&](float, float, std::size_t i) { q.c[i] = q.c[i] * (0.60f + 0.55f * smoothstep(0.0f, 0.013f, q.h[i])), q.rough[i] = 0.75f; });
            break;
        case SFleece:
            for (auto& c : q.c) c = Vec3{0.5f, 0.48f, 0.45f};
            for (int k = 0; k < 6000; ++k) q.stalk({r(0, 1), r(0, 1)}, r(-0.7f, 0.7f), r(-2.2f, 2.2f), r(0.06f, 0.16f), r(0.0022f, 0.0050f), r(0.0f, 0.006f), 0.0014f, Vec3{1, 1, 1} * r(0.72f, 1.25f), 0.2f);
            q.each([&](float, float, std::size_t i) { q.c[i] = q.c[i] * (0.62f + 0.5f * smoothstep(0.0f, 0.006f, q.h[i])), q.rough[i] = 0.95f; });
            break;
        case SSkin:         // pores, fine creases, a little blood near the surface
            q.each([&](float u, float v, std::size_t i) {
                const Cell k = cells(u, v, 58, 58, 121);
                const float crease = 1.0f - smoothstep(0.0f, 0.16f, k.second - k.first), blood = fb(u, v, 5, 5, 4, 123), spot = smoothstep(0.76f, 0.84f, fb(u, v, 14, 14, 3, 124));
                q.h[i] = 0.00012f * nz(u * 90.0f, v * 90.0f, 90, 90, 125) - 0.00010f * crease;
                q.c[i] = mc::lerp(Vec3{1.03f, 1.02f, 0.98f}, Vec3{1.05f, 0.86f, 0.82f}, blood) * ((1.0f - 0.05f * crease) * (1.0f - 0.18f * spot)), q.rough[i] = 0.60f;
            });
            break;
        case STurf:         // what lies between the tufts: old blades, moss, a leaf
            q.each([&](float u, float v, std::size_t i) { const float a = fb(u, v, 7, 7, 5, 131); q.h[i] = 0.006f * a, q.c[i] = Vec3{0.80f, 0.74f, 0.66f} * (0.45f + 0.45f * a), q.rough[i] = 0.92f; });
            for (int k = 0; k < 9000; ++k) { const float dry = r(0.0f, 1.0f); q.stalk({r(0, 1), r(0, 1)}, r(0.0f, kPi2), r(-0.9f, 0.9f), r(0.018f, 0.060f), r(0.0011f, 0.0026f), r(0.002f, 0.016f), 0.003f, (dry > 0.72f ? Vec3{1.45f, 1.18f, 0.95f} : Vec3{0.92f, 1.08f, 0.80f}) * r(0.62f, 1.25f)); }
            q.each([&](float, float, std::size_t i) { q.c[i] = q.c[i] * (0.60f + 0.5f * smoothstep(0.002f, 0.017f, q.h[i])); });
            break;
        case SSand:
            q.each([&](float u, float v, std::size_t i) {
                const float w = 1.3f * fb(u, v, 3, 3, 4, 161), wave = 0.5f + 0.5f * std::sin(kPi2 * (v * 14.0f + u * 2.0f + w * 2.0f)), grain = nz(u * 256.0f, v * 256.0f, 256, 256, 162), broad = fb(u, v, 5, 5, 4, 163);
                const Cell k = cells(u, v, 34, 34, 164);
                const float shell = k.id > 0.93f ? smoothstep(0.24f, 0.14f, k.first) : 0.0f;
                q.h[i] = 0.007f * wave * (0.4f + broad) + 0.0011f * grain + 0.004f * shell, q.c[i] = mc::lerp(Vec3{1, 1, 1} * (0.80f + 0.10f * wave + 0.16f * grain + 0.12f * broad), Vec3{1.35f, 1.35f, 1.35f}, shell), q.rough[i] = 0.9f;
            });
            break;
        default: break;
    }
}
}  // namespace

StuffPictures paintStuff() {
    constexpr std::size_t kOne = static_cast<std::size_t>(kS) * kS;
    StuffPictures p;
    p.colour.resize(kOne * 4 * kStuffLayers), p.relief.resize(kOne * 4 * kStuffLayers);
    std::atomic<int> next{0};
    const auto work = [&] {
        for (int l; (l = next++) < kStuffLayers;) {
            Square q;
            paintOne(l, q);
            double light = 0.0;
            for (const Vec3& c : q.c) light += static_cast<double>(c.x * 0.3f + c.y * 0.59f + c.z * 0.11f);
            const float even = static_cast<float>(static_cast<double>(kOne) / std::max(light, 1.0)), step = kWide[l] / kS;      // (from afar it is the colour it was given, no more and no less)
            const auto byte = [](float v) { return static_cast<std::uint8_t>(std::lround(255.0f * mc::saturate(v))); };
            for (int y = 0; y < kS; ++y) for (int x = 0; x < kS; ++x) {
                const auto at = [&](int a, int b) { return q.h[static_cast<std::size_t>(wrap(b, kS) * kS + wrap(a, kS))]; };
                const std::size_t i = static_cast<std::size_t>(y * kS + x), o = (kOne * static_cast<std::size_t>(l) + i) * 4;
                const Vec3 n = mc::normalize(Vec3{(at(x - 1, y) - at(x + 1, y)) / (2.0f * step), (at(x, y - 1) - at(x, y + 1)) / (2.0f * step), 1.0f}), c = q.c[i] * (even * 0.5f);
                p.colour[o] = byte(c.x), p.colour[o + 1] = byte(c.y), p.colour[o + 2] = byte(c.z), p.colour[o + 3] = 255;
                p.relief[o] = byte(n.x * 0.5f + 0.5f), p.relief[o + 1] = byte(n.y * 0.5f + 0.5f), p.relief[o + 2] = byte(q.rough[i]), p.relief[o + 3] = byte(q.worn[i]);
            }
        }
    };
    std::vector<std::thread> t;
    for (unsigned k = 1; k < std::clamp(std::thread::hardware_concurrency(), 2u, 12u); ++k) t.emplace_back(work);
    work();
    for (auto& x : t) x.join();
    return p;
}

}  // namespace lany
