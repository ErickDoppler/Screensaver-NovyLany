// The plants' pictures: twigs with leaves, tufts of grass, ears, flowers. Painted at the start, at twice their size, and brought down.
#include <algorithm>
#include <array>

#include "core/jobs.hpp"
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

struct Canvas {
    static constexpr int kN = kLeafSize * 2;
    std::vector<Vec4> px = std::vector<Vec4>(static_cast<std::size_t>(kN) * kN, Vec4{0, 0, 0, 0});
    void dot_(int x, int y, Vec3 c, float a) {
        if (x < 0 || y < 0 || x >= kN || y >= kN || a <= 0.0f) return;
        Vec4& p = px[static_cast<std::size_t>(y) * kN + static_cast<std::size_t>(x)];
        a = std::min(a, 1.0f);
        const float all = a + p.w * (1.0f - a);
        const Vec3 was{p.x, p.y, p.z}, now = (c * a + was * (p.w * (1.0f - a))) * (1.0f / std::max(all, 1e-5f));
        p = {now.x, now.y, now.z, all};
    }
    // All in parts of the picture's side. A leaf from its stalk, along `way` (0: up, turning right).
    void leaf(Vec2 at, float way, float len, float wide, Vec3 c, float belly = 0.42f, float vein = 0.25f) {
        const float s = std::sin(way), k = std::cos(way), n = static_cast<float>(kN), edge = 1.2f / n, r = len + 0.01f;
        const Vec2 mid{at.x + s * len * 0.5f, at.y - k * len * 0.5f};
        for (int y = static_cast<int>((mid.y - r) * n); y <= static_cast<int>((mid.y + r) * n); ++y) for (int x = static_cast<int>((mid.x - r) * n); x <= static_cast<int>((mid.x + r) * n); ++x) {
            const float dx = (static_cast<float>(x) + 0.5f) / n - at.x, dy = (static_cast<float>(y) + 0.5f) / n - at.y, t = (dx * s - dy * k) / len, o = dx * k + dy * s;
            if (t < 0.0f || t > 1.0f) continue;
            const float w = wide * std::sin(kPi * std::pow(t, std::log(0.5f) / std::log(belly))) + 0.001f, in = (w - std::abs(o)) / edge;
            if (in <= 0.0f) continue;
            const float rib = std::exp(-o * o / (wide * wide * 0.006f)), veins = 0.5f + 0.5f * std::sin((t * 9.0f - std::abs(o) / wide * 2.2f) * kTau);
            dot_(x, y, c * ((o > 0.0f ? 1.06f : 0.90f) + vein * rib + 0.10f * vein * veins - 0.12f * t), in);
        }
    }
    void stroke(Vec2 a, Vec2 b, Vec2 c, float w0, float w1, Vec3 low, Vec3 high) {   // a bent blade
        const float n = static_cast<float>(kN);
        const int steps = static_cast<int>((length(b - a) + length(c - b)) * n * 0.8f) + 2;
        for (int k = 0; k <= steps; ++k) {
            const float t = static_cast<float>(k) / static_cast<float>(steps), w = std::max(lerp(w0, w1, t), 0.6f / n);
            const Vec2 p = lerp(lerp(a, b, t), lerp(b, c, t), t);
            const int r = static_cast<int>(w * n) + 1;
            for (int y = -r; y <= r; ++y) for (int x = -r; x <= r; ++x) {
                const float px_ = std::floor(p.x * n) + static_cast<float>(x), py = std::floor(p.y * n) + static_cast<float>(y), d = std::hypot(px_ + 0.5f - p.x * n, py + 0.5f - p.y * n);
                dot_(static_cast<int>(px_), static_cast<int>(py), lerp(low, high, t) * (0.92f + 0.16f * static_cast<float>(x) / static_cast<float>(r + 1)), w * n - d + 0.5f);
            }
        }
    }
    void disc(Vec2 at, float r, Vec3 mid, Vec3 rim, float squash = 1.0f) {
        const float n = static_cast<float>(kN);
        for (int y = static_cast<int>((at.y - r) * n) - 1; y <= static_cast<int>((at.y + r) * n) + 1; ++y) for (int x = static_cast<int>((at.x - r) * n) - 1; x <= static_cast<int>((at.x + r) * n) + 1; ++x) {
            const float d = std::hypot((static_cast<float>(x) + 0.5f) / n - at.x, ((static_cast<float>(y) + 0.5f) / n - at.y) / squash) / r;
            dot_(x, y, lerp(mid, rim, saturate(d * d)), (1.0f - d) * r * n);
        }
    }
};

// A spray as it grows: from its foot, below in the middle, a bent stem with side twigs, and leaves along them all; those behind are darker.
void spray(Canvas& c, Rng& r, float len, float wide, float belly, float gap, float open_, Vec3 wood) {
    struct Leaf_ { Vec2 at; float way, len, light; };
    std::vector<Leaf_> all;
    const auto along = [&](Vec2 a, Vec2 b, Vec2 d, float w, float from) {
        c.stroke(a, b, d, w, w * 0.4f, wood, wood * 1.15f);
        const float l = length(b - a) + length(d - b);
        const int n = std::max(static_cast<int>(l / gap), 3);
        for (int k = 0; k <= n; ++k) {
            const float t = from + (1.0f - from) * static_cast<float>(k) / static_cast<float>(n), e = std::min(t + 0.02f, 1.0f);
            const Vec2 p = lerp(lerp(a, b, t), lerp(b, d, t), t), q = k == n ? p + (d - b) : lerp(lerp(a, b, e), lerp(b, d, e), e);
            const float way = std::atan2(q.x - p.x, p.y - q.y), side = k % 2 ? 1.0f : -1.0f;
            all.push_back({p, k == n ? way + r.range(-0.2f, 0.2f) : way + side * r.range(0.45f, 1.25f), len * r.range(0.72f, 1.18f) * (0.82f + 0.18f * (1.0f - t)), r.range(0.0f, 1.0f)});
        }
    };
    const Vec2 foot{0.5f, 1.0f}, mid{0.5f + r.range(-0.05f, 0.05f), 0.55f}, tip{0.5f + r.range(-0.07f, 0.07f), 0.10f};
    along(foot, mid, tip, 0.0055f, 0.16f);
    for (int k = 0; k < 9; ++k) {
        const float t = 0.10f + 0.80f * (static_cast<float>(k) + r.range(0.1f, 0.9f)) / 9.0f, side = k % 2 ? 1.0f : -1.0f, a = side * r.range(0.62f, 1.12f) * open_, l = (0.42f - 0.24f * t) * r.range(0.50f, 1.18f);
        const Vec2 p = lerp(lerp(foot, mid, t), lerp(mid, tip, t), t), e{p.x + std::sin(a) * l, p.y - std::cos(a) * l - 0.02f};
        along(p, lerp(p, e, 0.5f) + Vec2{side * 0.015f, 0.018f}, {clampf(e.x, 0.05f, 0.95f), std::max(e.y, 0.05f)}, 0.0032f, 0.14f);
    }
    std::sort(all.begin(), all.end(), [](const Leaf_& a, const Leaf_& b) { return a.light < b.light; });
    for (const Leaf_& q : all) { const float l = 0.58f + 0.62f * q.light; c.leaf(q.at, q.way, q.len, wide * r.range(0.8f, 1.12f), Vec3{l * r.range(0.94f, 1.14f), l, l * r.range(0.8f, 1.05f)}, belly, 0.20f); }
}
void blades(Canvas& c, Rng& r, int many, float low, float high, float w, float spread, float bend, Vec3 foot, Vec3 tip) {
    for (int k = 0; k < many; ++k) {
        const float x = 0.5f + r.range(-spread, spread), tall = r.range(low, high), b = r.range(-bend, bend) + (x - 0.5f) * 0.5f, l = r.range(0.75f, 1.25f);
        c.stroke({x, 1.0f}, {x + b * 0.25f, 1.0f - tall * 0.62f}, {clampf(x + b, 0.02f, 0.98f), 1.0f - tall}, w * r.range(0.7f, 1.2f), w * 0.12f, foot * l, tip * l);
    }
}
void petals(Canvas& c, Rng& r, Vec2 at, float size, int many, float wide, Vec3 colour, Vec3 heart, float core) {
    const float turn = r.range(0.0f, kTau);
    for (int k = 0; k < many; ++k) c.leaf(at, turn + kTau * static_cast<float>(k) / static_cast<float>(many) + r.range(-0.1f, 0.1f), size * r.range(0.85f, 1.1f), size * wide, colour * r.range(0.85f, 1.12f), 0.62f, 0.12f);
    if (core > 0.0f) c.disc(at, size * core, heart * 1.2f, heart * 0.7f);
}

void paint(Canvas& c, int layer) {
    Rng r(4000u + static_cast<unsigned>(layer));
    const Vec3 green{0.82f, 1.05f, 0.55f}, straw{1.25f, 0.95f, 0.45f}, stem{0.22f, 0.30f, 0.09f};
    switch (layer) {
        case LOak: spray(c, r, 0.078f, 0.0200f, 0.60f, 0.036f, 1.05f, {0.62f, 0.50f, 0.36f}); break;
        case LBirch: spray(c, r, 0.056f, 0.0180f, 0.36f, 0.037f, 1.1f, {0.55f, 0.42f, 0.34f}); break;
        case LApple: spray(c, r, 0.086f, 0.0225f, 0.48f, 0.038f, 1.0f, {0.60f, 0.46f, 0.36f}); break;
        case LWillow:
            for (int b = 0; b < 17; ++b) {
                const float x = 0.05f + 0.056f * static_cast<float>(b) + r.range(-0.02f, 0.02f), end = r.range(0.62f, 0.98f), dx = r.range(-0.04f, 0.04f), deep = b % 3 == 0 ? 1.15f : b % 3 == 1 ? 0.92f : 0.70f;
                c.stroke({x, 0.0f}, {x + dx, end * 0.5f}, {x + dx * 0.5f, end}, 0.0022f, 0.0011f, {0.80f, 0.70f, 0.38f}, {0.8f, 0.85f, 0.45f});
                const int n = static_cast<int>(end * 38.0f);
                for (int k = 0; k < n; ++k) { const float t = static_cast<float>(k) / static_cast<float>(n), l = deep * r.range(0.78f, 1.20f); c.leaf({x + dx * t * (2.0f - 1.5f * t), end * t}, kPi + (k % 2 ? 1.0f : -1.0f) * r.range(0.16f, 0.62f), r.range(0.052f, 0.082f), 0.0062f, Vec3{l, l * 1.02f, l * r.range(0.85f, 1.1f)}, 0.40f, 0.12f); }
            }
            break;
        case LPine: {
            const auto shoot = [&](Vec2 a, Vec2 b, float w, float deep) {
                c.stroke(a, lerp(a, b, 0.5f) + Vec2{r.range(-0.01f, 0.01f), 0.01f}, b, w, w * 0.6f, {0.75f, 0.50f, 0.34f}, {0.80f, 0.60f, 0.36f});
                const float l = length(b - a), way = std::atan2(b.x - a.x, a.y - b.y);
                const int n = static_cast<int>(l * 620.0f);
                for (int k = 0; k < n; ++k) { const float t = 0.12f + 0.88f * static_cast<float>(k) / static_cast<float>(n), q = way + (k % 2 ? 1.0f : -1.0f) * r.range(0.12f, 0.95f) * (1.15f - 0.55f * t), z = r.range(0.060f, 0.098f), light = deep * r.range(0.62f, 1.30f); const Vec2 s = lerp(a, b, t), e = s + Vec2{std::sin(q), -std::cos(q)} * z; c.stroke(s, lerp(s, e, 0.5f), {e.x, e.y + 0.006f}, 0.0016f, 0.0007f, Vec3{0.75f, 0.80f, 0.70f} * light, Vec3{1.0f, 1.08f, 0.86f} * light); }
            };
            for (int pass = 0; pass < 2; ++pass) for (int k = 0; k < 6; ++k) { const float t = 0.16f + 0.13f * static_cast<float>(k), side = (k + pass) % 2 ? 1.0f : -1.0f, a = side * r.range(0.55f, 0.95f), l = 0.40f - 0.26f * t; const Vec2 p{0.5f, 1.0f - 0.86f * t}; shoot(p, {p.x + std::sin(a) * l, p.y - std::cos(a) * l}, 0.0042f, pass ? 1.12f : 0.66f); }
            shoot({0.5f, 1.0f}, {0.5f, 0.12f}, 0.0062f, 1.1f);
            break;
        }
        case LGrass: blades(c, r, 46, 0.35f, 0.97f, 0.0100f, 0.44f, 0.24f, {0.55f, 0.60f, 0.45f}, {1.15f, 1.12f, 0.95f}); break;
        case LTall:
            blades(c, r, 26, 0.3f, 0.7f, 0.0085f, 0.42f, 0.22f, {0.5f, 0.55f, 0.4f}, {1.05f, 1.05f, 0.85f});
            for (int k = 0; k < 11; ++k) {
                const float x = r.range(0.10f, 0.90f), tall = r.range(0.7f, 0.97f), b = r.range(-0.08f, 0.08f);
                c.stroke({x, 1.0f}, {x, 1.0f - tall * 0.6f}, {x + b, 1.0f - tall}, 0.0036f, 0.0024f, {0.7f, 0.7f, 0.45f}, {1.35f, 1.15f, 0.75f});
                for (int q = 0; q < 16; ++q) { const float t = static_cast<float>(q) / 16.0f; c.leaf({x + b * (1.0f - t * 0.3f), 1.0f - tall + t * 0.17f}, (q % 2 ? 0.5f : -0.5f) * (0.5f + t), 0.036f, 0.0055f, Vec3{1.45f, 1.20f, 0.80f} * r.range(0.8f, 1.1f)); }
            }
            break;
        case LWheat: case LRye:
            blades(c, r, 24, 0.45f, 0.80f, 0.0060f, 0.46f, 0.12f, Vec3{0.42f, 0.33f, 0.13f}, Vec3{0.55f, 0.41f, 0.16f});
            for (int k = 0; k < 24; ++k) {
                const float x = r.range(0.04f, 0.96f), tall = r.range(0.74f, 0.96f), b = r.range(-0.05f, 0.05f), l = r.range(0.8f, 1.2f), ear = layer == LRye ? 0.19f : 0.145f;
                const Vec3 gold = (layer == LRye ? Vec3{0.50f, 0.40f, 0.20f} : Vec3{0.66f, 0.46f, 0.17f}) * l;
                c.stroke({x, 1.0f}, {x, 1.0f - tall * 0.6f}, {x + b, 1.0f - tall + ear}, 0.0042f, 0.0030f, gold * 0.62f, gold * 0.9f);
                const Vec2 top{x + b, 1.0f - tall + ear};
                for (int q = 0; q < 9; ++q) {
                    const float t = static_cast<float>(q) / 9.0f, s = q % 2 ? 1.0f : -1.0f;
                    const Vec2 at{top.x + b * 0.6f * t, top.y - ear * t};
                    c.leaf(at, s * 0.34f, 0.044f, 0.0105f, gold * r.range(0.85f, 1.2f), 0.45f, 0.1f);
                    if (layer == LRye || q % 3 == 0) c.stroke(at, at + Vec2{s * 0.012f, -0.03f}, at + Vec2{s * 0.022f, -0.075f}, 0.0014f, 0.0008f, gold, gold * 1.2f);
                }
            }
            break;
        case LPoppy: case LCornflower: case LDaisy: case LYellow: case LFlax: case LBuckwheat: {
            blades(c, r, layer == LFlax || layer == LBuckwheat ? 26 : 15, 0.25f, 0.6f, 0.0070f, 0.40f, 0.2f, {0.14f, 0.19f, 0.06f}, {0.24f, 0.32f, 0.11f});
            const int heads = layer == LPoppy ? 7 : layer == LCornflower ? 9 : layer == LDaisy ? 12 : layer == LYellow ? 17 : 20;
            for (int k = 0; k < heads; ++k) {
                const float x = 0.09f + 0.82f * (static_cast<float>(k) + r.unit()) / static_cast<float>(heads), tall = r.range(0.55f, 0.92f);
                const Vec2 h{clampf(x + r.range(-0.06f, 0.06f), 0.09f, 0.91f), 1.0f - tall};
                c.stroke({x, 1.0f}, {x, 1.0f - tall * 0.5f}, h, 0.0040f, 0.0030f, stem, stem * 1.3f);
                if (layer == LPoppy) { petals(c, r, h, 0.074f, 5, 0.52f, {0.68f, 0.052f, 0.020f}, {0.03f, 0.02f, 0.02f}, 0.26f); }
                else if (layer == LCornflower) petals(c, r, h, 0.052f, 10, 0.17f, {0.085f, 0.145f, 0.60f}, {0.12f, 0.06f, 0.35f}, 0.3f);
                else if (layer == LDaisy) petals(c, r, h, 0.046f, 13, 0.15f, {0.60f, 0.58f, 0.52f}, {0.62f, 0.38f, 0.04f}, 0.36f);
                else if (layer == LYellow) petals(c, r, h, 0.030f, 6, 0.42f, {0.80f, 0.55f, 0.045f}, {0.60f, 0.34f, 0.03f}, 0.3f);
                else if (layer == LFlax) petals(c, r, h, 0.034f, 5, 0.46f, {0.22f, 0.32f, 0.72f}, {0.75f, 0.75f, 0.45f}, 0.2f);
                else for (int q = 0; q < 6; ++q) petals(c, r, h + Vec2{r.range(-0.035f, 0.035f), r.range(-0.03f, 0.03f)}, 0.017f, 5, 0.5f, {0.52f, 0.42f, 0.40f}, {0.4f, 0.16f, 0.16f}, 0.3f);
            }
            break;
        }
        case LSunflower: c.leaf({0.5f, 0.985f}, 0.0f, 0.96f, 0.40f, {1.0f, 1.05f, 0.8f}, 0.36f, 0.30f); break;
        case LSunHead: {
            for (int ring = 0; ring < 2; ++ring) for (int k = 0; k < 21; ++k) { const float a = kTau * (static_cast<float>(k) + 0.5f * static_cast<float>(ring)) / 21.0f + r.range(-0.06f, 0.06f), l = r.range(0.85f, 1.15f); c.leaf({0.5f + 0.20f * std::sin(a), 0.5f - 0.20f * std::cos(a)}, a, 0.275f, 0.040f, Vec3{0.84f, 0.50f, 0.026f} * (l * (ring ? 1.08f : 0.8f)), 0.42f, 0.10f); }
            c.disc({0.5f, 0.5f}, 0.262f, {0.105f, 0.062f, 0.022f}, {0.165f, 0.088f, 0.024f});
            for (int k = 0; k < 420; ++k) { const float d = 0.25f * std::sqrt(static_cast<float>(k) / 420.0f), a = static_cast<float>(k) * 2.39996f; c.disc({0.5f + d * std::cos(a), 0.5f + d * std::sin(a)}, 0.0052f, d > 0.17f ? Vec3{0.42f, 0.24f, 0.05f} : Vec3{0.17f, 0.11f, 0.04f}, {0.07f, 0.04f, 0.02f}); }
            break;
        }
        case LSunPlant:
            for (int b = 0; b < 3; ++b) {
                const float x = 0.2f + 0.3f * static_cast<float>(b) + r.range(-0.05f, 0.05f), tall = r.range(0.80f, 0.90f), e = clampf(x + r.range(-0.05f, 0.05f), 0.15f, 0.85f);
                c.stroke({x, 1.0f}, {x, 1.0f - tall * 0.5f}, {e, 1.0f - tall}, 0.0085f, 0.0060f, {0.13f, 0.18f, 0.05f}, {0.17f, 0.24f, 0.07f});
                for (int k = 0; k < 9; ++k) { const float t = 0.15f + 0.72f * static_cast<float>(k) / 9.0f, l = r.range(0.75f, 1.2f); c.leaf({lerp(x, e, t * t), 1.0f - tall * t}, (k % 2 ? 1.0f : -1.0f) * r.range(1.1f, 1.9f), 0.155f, 0.050f, Vec3{0.115f, 0.175f, 0.045f} * l, 0.4f, 0.2f); }
                petals(c, r, {e, 1.0f - tall}, 0.092f, 17, 0.20f, {0.80f, 0.48f, 0.026f}, {0.10f, 0.055f, 0.02f}, 0.50f);
            }
            break;
        case LHolly: petals(c, r, {0.5f, 0.5f}, 0.46f, 5, 0.50f, {1.0f, 1.0f, 1.0f}, {0.9f, 0.75f, 0.3f}, 0.20f); break;
        case LNettle:
            for (int b = 0; b < 7; ++b) {
                const float x = 0.12f + 0.76f * (static_cast<float>(b) + r.unit()) / 7.0f, tall = r.range(0.6f, 0.96f), e = x + r.range(-0.07f, 0.07f);
                c.stroke({x, 1.0f}, {x, 1.0f - tall * 0.5f}, {e, 1.0f - tall}, 0.0045f, 0.0025f, {0.6f, 0.62f, 0.45f}, {0.9f, 0.95f, 0.6f});
                for (int k = 0; k < 9; ++k) { const float t = 0.12f + 0.88f * static_cast<float>(k) / 9.0f, l = r.range(0.75f, 1.2f), size = lerp(0.125f, 0.05f, t); for (const float side : {-1.0f, 1.0f}) c.leaf({lerp(x, e, t * t), 1.0f - tall * t}, side * r.range(1.0f, 1.5f), size, size * 0.24f, Vec3{0.9f, 1.05f, 0.75f} * l, 0.36f, 0.2f); }
            }
            break;
        case LReed:
            blades(c, r, 26, 0.5f, 0.95f, 0.0085f, 0.44f, 0.16f, {0.75f, 0.75f, 0.5f}, {1.15f, 1.1f, 0.75f});
            for (int k = 0; k < 6; ++k) { const float x = r.range(0.12f, 0.88f), t = r.range(0.76f, 0.97f); c.stroke({x, 1.0f}, {x, 0.5f}, {x, 1.0f - t}, 0.0035f, 0.0025f, straw, straw), c.stroke({x, 1.06f - t}, {x, 1.10f - t}, {x, 1.15f - t}, 0.013f, 0.013f, {0.62f, 0.32f, 0.16f}, {0.5f, 0.25f, 0.12f}); }
            break;
        default: break;
    }
}

}  // namespace

std::vector<std::vector<std::uint8_t>> paintLeaves() {
    std::vector<std::vector<std::uint8_t>> mips(kLeafMips);
    for (int m = 0; m < kLeafMips; ++m) mips[static_cast<std::size_t>(m)].resize(static_cast<std::size_t>(kLeafSize >> m) * static_cast<std::size_t>(kLeafSize >> m) * 4u * kLeafLayers);
    parallelFor(kLeafLayers, [&](int layer) {
        Canvas c;
        paint(c, layer);
        // Where nothing is painted, the colour of what is near: or else edges go dark in the distance.
        Vec3 mean{0, 0, 0};
        float all = 1e-4f;
        for (const Vec4& p : c.px) mean += Vec3{p.x, p.y, p.z} * p.w, all += p.w;
        mean = mean * (1.0f / all);
        int n = kLeafSize;
        std::vector<Vec4> now(static_cast<std::size_t>(n) * static_cast<std::size_t>(n));
        const auto down = [&](const std::vector<Vec4>& from, int half, std::vector<Vec4>& to) {
            for (int y = 0; y < half; ++y) for (int x = 0; x < half; ++x) {
                Vec3 s{0, 0, 0};
                float a = 0.0f;
                for (int q = 0; q < 4; ++q) { const Vec4& p = from[static_cast<std::size_t>(y * 2 + q / 2) * static_cast<std::size_t>(half * 2) + static_cast<std::size_t>(x * 2 + q % 2)]; s += Vec3{p.x, p.y, p.z} * p.w, a += p.w; }
                s = a > 1e-3f ? s * (1.0f / a) : mean;
                to[static_cast<std::size_t>(y) * static_cast<std::size_t>(half) + static_cast<std::size_t>(x)] = {s.x, s.y, s.z, a * 0.25f};
            }
        };
        down(c.px, n, now);
        const auto cover = [](const std::vector<Vec4>& p, float k) { std::size_t in = 0; for (const Vec4& q : p) in += q.w * k > 0.5f; return static_cast<float>(in) / static_cast<float>(p.size()); };
        const float want = cover(now, 1.0f);
        for (int m = 0; m < kLeafMips; ++m) {
            float k = 1.0f;
            if (m) { float lo = 0.5f, hi = 5.0f; for (int q = 0; q < 12; ++q) k = 0.5f * (lo + hi), (cover(now, k) < want ? lo : hi) = k; }   // (as much of it is to be seen from far as from near)
            std::uint8_t* to = mips[static_cast<std::size_t>(m)].data() + static_cast<std::size_t>(layer) * static_cast<std::size_t>(n) * static_cast<std::size_t>(n) * 4u;
            for (const Vec4& p : now) {
                const auto root = [](float v) { return static_cast<std::uint8_t>(std::lround(255.0f * std::sqrt(saturate(v * 0.5f)))); };
                *to++ = root(p.x), *to++ = root(p.y), *to++ = root(p.z), *to++ = static_cast<std::uint8_t>(255.0f * saturate(p.w * k));
            }
            if (n == 1) break;
            std::vector<Vec4> less(static_cast<std::size_t>(n / 2) * static_cast<std::size_t>(n / 2));
            down(now, n / 2, less), now.swap(less), n /= 2;
        }
    });
    return mips;
}

}  // namespace lany
