// The shore, the ruins, and the machines.
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

const Vec3 kLime{0.66f, 0.62f, 0.545f}, kSalt{0.245f, 0.215f, 0.180f}, kOldWood{0.200f, 0.165f, 0.125f}, kIron{0.085f, 0.080f, 0.078f}, kStone{0.300f, 0.270f, 0.215f};
const Vec3 kIvory{0.46f, 0.415f, 0.330f}, kBrass{0.300f, 0.200f, 0.085f}, kDark{0.060f, 0.057f, 0.055f};

Model made(float see, float a, float b, int lods, const std::function<void(Mesh&, int)>& make, std::vector<Solid> s = {}) {
    Model o;
    for (int l = 0; l < lods; ++l) make(o.lod[l], l);
    o.see = see, o.reach[0] = a, o.reach[1] = b, o.solids = std::move(s);
    return o;
}

Model lighthouse(int) {
    return made(9000.0f, 90.0f, 600.0f, 3, [](Mesh& m, int f) {
        const int n = f == 0 ? 32 : f == 1 ? 16 : 9;
        m.of(Masonry, {0.27f, 0.25f, 0.215f}), m.lathe({{4.3f, -3.0f}, {4.1f, 1.1f}, {0.0f, 1.15f}}, 8, 1, 1, true, kPi / 8);
        m.of(Whitewash, kLime), m.lathe({{3.15f, 1.0f}, {2.95f, 4.0f}, {2.35f, 13.0f}, {2.05f, 20.0f}}, n);
        m.of(Whitewash, {0.36f, 0.12f, 0.085f}), m.lathe({{2.72f, 8.2f}, {2.52f, 11.2f}}, n);
        m.of(Masonry, {0.25f, 0.23f, 0.20f}), m.lathe({{2.05f, 19.6f}, {2.95f, 20.2f}, {3.0f, 20.45f}, {0.0f, 20.5f}}, n);
        m.of(Metal, kIron);
        for (int k = 0; k < (f ? 8 : 20); ++k) { const float a = kTau * static_cast<float>(k) / (f ? 8.0f : 20.0f), b = a + kTau / (f ? 8.0f : 20.0f); m.rod({2.85f * std::cos(a), 20.4f, 2.85f * std::sin(a)}, {2.85f * std::cos(a), 21.4f, 2.85f * std::sin(a)}, 0.035f, 4); for (const float y : {20.9f, 21.4f}) m.rod({2.85f * std::cos(a), y, 2.85f * std::sin(a)}, {2.85f * std::cos(b), y, 2.85f * std::sin(b)}, 0.03f, 4); }
        m.of(Glass, {0.10f, 0.12f, 0.12f}), m.lathe({{1.45f, 20.5f}, {1.45f, 23.1f}}, 10, 1, 1, true);
        m.of(Metal, kIron);
        for (int k = 0; k < 10; ++k) { const float a = kTau * static_cast<float>(k) / 10.0f; m.rod({1.47f * std::cos(a), 20.5f, 1.47f * std::sin(a)}, {1.47f * std::cos(a), 23.1f, 1.47f * std::sin(a)}, 0.05f, 4); }
        m.of(Glow, {1.0f, 0.78f, 0.45f}), m.blob({0, 21.8f, 0}, {0.55f, 0.75f, 0.55f}, 6, 10);
        m.of(Copper, {0.12f, 0.17f, 0.14f}), m.lathe({{1.85f, 23.05f}, {1.7f, 23.3f}, {1.1f, 24.3f}, {0.25f, 24.9f}, {0.22f, 25.2f}, {0.0f, 25.5f}}, n);
        m.of(Metal, kIron), m.rod({0, 25.4f, 0}, {0, 27.2f, 0}, 0.03f, 4);
        if (f < 2) {
            m.of(Wood, {0.13f, 0.085f, 0.055f}), m.box({-0.6f, 1.1f, -3.22f}, {0.6f, 3.2f, -2.9f});
            m.of(Window, {0.03f, 0.038f, 0.045f});
            for (int k = 0; k < 4; ++k) { const float a = 1.9f * static_cast<float>(k) + 0.4f, y = 5.6f + 3.7f * static_cast<float>(k); const Xf t = m.at; m.at = turnY(a); m.box({-0.28f, y, -(3.02f - y * 0.048f) - 0.03f}, {0.28f, y + 0.95f, -1.0f}); m.at = t; }
            m.of(Masonry, {0.27f, 0.25f, 0.215f}); for (int k = 0; k < 5; ++k) m.box({-1.2f, -1.5f, -4.3f - 0.35f * static_cast<float>(k + 1)}, {1.2f, 0.98f - 0.2f * static_cast<float>(k), -3.4f});
        }
    }, {{{0, 5, 0}, {3.2f, 9, 3.2f}, 0, true}, {{0, 0.0f, 0}, {3.9f, 1.12f, 3.9f}, 0, true}});
}

// A hull: from stem to stern, `half` its length; open above, or decked.
void hull(Mesh& m, float L, float W, float H, int fine, Vec3 paint, Vec3 inside, bool deck) {
    const int n = fine ? 9 : 19, q = 9;
    std::vector<std::vector<Vec3>> out, in;
    for (int k = 0; k < n; ++k) {
        const float t = static_cast<float>(k) / static_cast<float>(n - 1), z = lerp(-L, L, t), full = std::pow(std::max(1.0f - std::pow(std::abs(t * 2.0f - 1.05f), 2.6f), 0.0f), 0.62f);
        const float w = std::max(W * full, t > 0.5f ? W * 0.42f : 0.03f), top = H + 0.42f * H * std::pow(std::abs(2.0f * t - 1.0f), 2.2f) * (t < 0.5f ? 1.35f : 0.6f), keel = 0.18f * H * std::pow(std::abs(2.0f * t - 1.0f), 3.0f);
        std::vector<Vec3> a, b;
        for (int s = 0; s < q; ++s) {
            const float u = static_cast<float>(s) / static_cast<float>(q - 1) * 2.0f - 1.0f, c = std::pow(std::abs(u), 0.72f), y = lerp(keel, top, std::pow(std::abs(u), 1.9f));
            a.push_back({sign(u) * w * c, y, z - 0.18f * (t < 0.5f ? (1.0f - 2.0f * t) * std::abs(u) * H : 0.0f)}), b.push_back({sign(u) * std::max(w - 0.05f, 0.01f) * c, y + 0.06f * (1.0f - std::abs(u)), z * 0.985f});
        }
        out.push_back(a), in.push_back(b);
    }
    m.of(Wood, paint), m.sheet(out, false, true);
    m.of(Wood, inside), m.ao = 0.55f, m.sheet(in, false), m.ao = 1.0f;
    m.of(Wood, inside * 1.1f);
    for (int s = 0; s < 2; ++s) for (int k = 0; k + 1 < n; ++k) { const auto e = static_cast<std::size_t>(s ? q - 1 : 0); m.beam(out[static_cast<std::size_t>(k)][e], out[static_cast<std::size_t>(k) + 1][e], 0.09f, 0.07f); }
    m.beam({out.back()[0].x, out.back()[0].y - 0.05f, L}, {out.back().back().x, out.back().back().y - 0.05f, L}, 0.08f, 0.10f);
    m.quad(out.back()[0], out.back()[2], out.back()[6], out.back()[8]);
    if (deck) { const float y = H * 0.82f; std::vector<std::vector<Vec3>> d; for (int k = 0; k < n; ++k) { const Vec3 e = out[static_cast<std::size_t>(k)].back(); d.push_back({{-e.x * 0.95f, y, e.z}, {e.x * 0.95f, y, e.z}}); } m.of(Wood, inside), m.sheet(d, false); }
    if (!fine && !deck) { for (int k = 2; k < n - 2; k += 2) for (int s = 0; s + 1 < q; ++s) m.tint = inside * 0.8f, m.beam(in[static_cast<std::size_t>(k)][static_cast<std::size_t>(s)], in[static_cast<std::size_t>(k)][static_cast<std::size_t>(s) + 1], 0.06f, 0.05f); }
}

Model fisher(int n) {
    return made(4200.0f, 45.0f, 1e9f, 2, [n](Mesh& m, int f) {
        const Vec3 c = n == 0 ? Vec3{0.135f, 0.195f, 0.220f} : n == 1 ? Vec3{0.215f, 0.185f, 0.150f} : Vec3{0.150f, 0.185f, 0.125f};
        hull(m, 4.3f, 1.55f, 1.35f, f, c, kSalt, true);
        const float d = 1.1f;
        m.of(Wood, kLime * 0.72f);                     // the wheelhouse, open at the back
        for (const float x : {-0.72f, 0.72f}) for (const float z : {0.4f, 1.9f}) m.box({x - 0.05f, d, z - 0.05f}, {x + 0.05f, d + 1.9f, z + 0.05f});
        m.box({-0.75f, d, 0.36f}, {0.75f, d + 0.95f, 0.42f}), m.box({-0.77f, d, 0.4f}, {-0.70f, d + 0.95f, 1.9f}), m.box({0.70f, d, 0.4f}, {0.77f, d + 0.95f, 1.9f}), m.box({-0.77f, d + 1.55f, 0.36f}, {0.77f, d + 1.9f, 0.43f});
        m.of(Wood, c), m.box({-0.95f, d + 1.88f, 0.15f}, {0.95f, d + 1.97f, 2.1f}, true);
        m.of(Wood, kOldWood), m.rod({0, d - 0.4f, -1.0f}, {0, d + 3.9f, -0.9f}, 0.065f, 7), m.rod({0, d + 1.2f, -0.95f}, {0.1f, d + 2.6f, 0.0f}, 0.04f, 5);
        m.of(Metal, kIron); for (const float x : {-1.3f, 1.3f}) m.rod({x, d + 0.2f, -0.6f}, {0, d + 3.8f, -0.9f}, 0.011f, 3, false); m.rod({0, d + 0.8f, -4.3f}, {0, d + 3.8f, -0.9f}, 0.011f, 3, false);
        if (!f) { m.of(Straw, {0.21f, 0.16f, 0.10f}), m.blob({0.4f, d, 2.9f}, {0.6f, 0.32f, 0.5f}, 6, 10, [](Vec3 q) { return 1.0f + 0.15f * std::sin(q.x * 9.0f) * std::sin(q.z * 8.0f); }); m.of(Wood, {0.33f, 0.215f, 0.115f}), m.crate({-0.5f, d + 0.2f, 2.8f}, {0.6f, 0.35f, 0.4f}); }
        m.of(Glow, {1.0f, 0.62f, 0.25f}), m.blob({0, d + 1.75f, 0.28f}, {0.07f, 0.09f, 0.07f}, 4, 7);
    }, {{{0, 0.7f, 0}, {1.45f, 1.0f, 4.0f}}});
}

Model airship(int n) {
    // Grey-brown and old, a ship's hull that hangs in the air; at its stern a pale light, and that is all one hears of it.
    return made(16000.0f, 500.0f, 2200.0f, 3, [n](Mesh& m, int f) {
        const int s = f == 0 ? 26 : f == 1 ? 14 : 8;
        Rng r(2200u + static_cast<unsigned>(n));
        const Vec3 skin{0.245f, 0.235f, 0.215f};
        if (n == 0) {       // a long bag with ribs, and a keel under it
            std::vector<Vec3> p; std::vector<float> w;
            const int k_ = f == 2 ? 9 : 25;
            for (int k = 0; k < k_; ++k) { const float t = static_cast<float>(k) / static_cast<float>(k_ - 1); p.push_back({0, 0, lerp(-46.0f, 46.0f, t)}), w.push_back(9.5f * std::pow(std::max(std::sin(kPi * std::pow(clampf(t, 0.004f, 0.996f), 0.82f)), 0.02f), 0.55f)); }
            m.of(Cloth, skin * 1.25f), m.tube(p, w, s, true, 0.88f);
            if (f < 2) { m.of(Metal, skin * 0.7f); for (int k = 2; k < k_ - 2; k += 3) { std::vector<Vec3> ring; std::vector<float> rw; for (int q = 0; q <= s; ++q) { const float a = kTau * static_cast<float>(q) / static_cast<float>(s); ring.push_back({(w[static_cast<std::size_t>(k)] + 0.05f) * std::cos(a), (w[static_cast<std::size_t>(k)] + 0.05f) * 0.88f * std::sin(a), p[static_cast<std::size_t>(k)].z}), rw.push_back(0.16f); } m.tube(ring, rw, 4, false); } }
            m.of(Metal, skin * 0.8f), m.box({-1.6f, -11.4f, -20.0f}, {1.6f, -8.0f, 16.0f}, true), m.box({-0.5f, -9.0f, -26.0f}, {0.5f, -7.4f, 30.0f}, true);
            for (const float z : {-14.0f, 0.0f, 12.0f}) m.box({-2.6f, -10.6f, z}, {2.6f, -8.8f, z + 5.0f}, true);
            for (int k = 0; k < 4; ++k) { const Xf t = m.at; m.at = turnZ(kPi * 0.25f + kPi * 0.5f * static_cast<float>(k)); m.quad({-0.15f, 4.0f, 42.0f}, {0.15f, 4.0f, 32.0f}, {0.15f, 12.5f, 38.0f}, {-0.15f, 12.0f, 45.0f}); m.at = t; }
            for (const float x : {-1.0f, 1.0f}) { m.of(Metal, skin * 0.6f), m.tube({{x * 6.5f, -8.0f, 18.0f}, {x * 6.5f, -8.0f, 23.0f}}, {1.1f, 0.9f}, 10), m.beam({x * 1.0f, -9.0f, 20.0f}, {x * 6.5f, -8.0f, 20.0f}, 0.5f, 0.4f), m.of(Engine, {0.40f, 0.72f, 1.0f}), m.blob({x * 6.5f, -8.0f, 23.1f}, {0.75f, 0.75f, 0.3f}, 5, 9); }
        } else {            // built like a ship: plated sides, houses on its deck, masts
            const float L = n == 1 ? 34.0f : 21.0f, W = n == 1 ? 6.4f : 4.6f, H = n == 1 ? 8.0f : 5.2f;
            m.at = move(0, -H, 0), hull(m, L, W, H, f, skin * 0.92f, skin * 0.7f, true), m.at = Xf{};
            for (std::size_t k = 0; k < m.v.size(); ++k) if (m.v[k].mat == Wood) m.v[k].mat = Metal;
            m.of(Metal, skin);
            const float y0 = -0.4f;
            for (int k = 0; k < (f == 2 ? 5 : 26); ++k) {
                const float z = r.range(-0.55f, 0.85f) * L, w = W * r.range(0.2f, 0.62f), h = H * r.range(0.12f, 0.55f) * (1.15f - std::abs(z / L - 0.2f)), l_ = L * r.range(0.05f, 0.17f);
                m.tint = skin * r.range(0.72f, 1.2f);
                m.box({-w, y0 - 1.0f, z - l_}, {w, y0 + h, z + l_});
                if (f == 0 && k % 2) m.box({-w * 0.6f, y0 + h, z - l_ * 0.6f}, {w * 0.5f, y0 + h * 1.35f, z + l_ * 0.4f});
            }
            m.tint = skin * 0.65f, m.tube({{0, 0, L * 0.12f}, {0, H * 1.5f, L * 0.13f}, {0, H * 2.9f, L * 0.13f}}, {0.42f, 0.24f, 0.07f}, 6), m.tube({{0, 0, -L * 0.62f}, {0, H * 1.6f, -L * 0.62f}}, {0.25f, 0.05f}, 5);
            if (f < 2) for (int k = 0; k < 8; ++k) { const float x = r.range(-0.5f, 0.5f) * W, z = r.range(-0.6f, 0.8f) * L; m.rod({x, 0, z}, {x, H * r.range(0.5f, 1.1f), z}, 0.07f, 4); }
            for (const float x : {-1.0f, 1.0f}) for (const float y : {-0.28f, -0.62f}) { m.of(Metal, skin * 0.55f), m.tube({{x * W * 0.55f, H * y, L * 0.80f}, {x * W * 0.55f, H * y, L * 1.12f}}, {H * 0.17f, H * 0.145f}, f == 2 ? 6 : 12), m.of(Engine, {0.40f, 0.72f, 1.0f}), m.blob({x * W * 0.55f, H * y, L * 1.12f}, {H * 0.115f, H * 0.115f, H * 0.05f}, 5, 9); }
            m.of(Window, {0.03f, 0.038f, 0.045f});
            if (f < 2) for (int k = 0; k < 16; ++k) { const float z = lerp(-0.5f, 0.6f, static_cast<float>(k) / 15.0f) * L; for (const float x : {-1.0f, 1.0f}) m.box({x * W * 0.93f - 0.05f, -H * 0.36f, z - 0.22f}, {x * W * 0.93f + 0.05f, -H * 0.36f + 0.5f, z + 0.22f}); }
        }
    });
}

// Old walls: courses of blocks, whose upper edge has fallen in; with openings under round arches.
Model ruin(int kind, int n) {
    Rng r(2600u + static_cast<unsigned>(kind * 10 + n));
    const float half = kind == 0 ? 4.2f : kind == 1 ? 5.0f : 3.0f, tall = kind == 0 ? 7.8f : kind == 1 ? 3.6f : 10.5f, deep = 0.62f;
    const float s = r.range(0.0f, 20.0f);
    const auto top = [=](float x) { return tall * (0.70f + 0.17f * std::sin(x * 0.9f + s) + 0.09f * std::sin(x * 2.7f + s * 2.0f)) - (kind == 0 ? 0.0f : 0.10f * std::abs(x)) - tall * 0.34f * smoothstep(half * 0.55f, half, std::abs(x)); };
    const auto open = [=](float x, float y) {
        if (kind == 0) { const float q = x, a = 1.45f; if (std::abs(q) < a && y < 2.9f) return true; if (std::hypot(q, y - 2.9f) < a) return true; const float u = std::abs(x) - 2.95f; if (std::abs(u) < 0.42f && y > 3.4f && y < 4.9f) return true; return std::hypot(u, y - 4.9f) < 0.42f; }
        if (kind == 2) { const float u = x, a = 0.55f; return (std::abs(u) < a && y > 5.0f && y < 6.8f) || std::hypot(u, y - 6.8f) < a || (std::abs(u) < 0.75f && y < 2.0f) || std::hypot(u, y - 2.0f) < 0.75f; }
        return false;
    };
    Model o = made(3200.0f, 60.0f, 300.0f, 3, [=](Mesh& m, int f) {
        Rng d(77u + static_cast<unsigned>(n));
        const float h = f == 0 ? 0.36f : f == 1 ? 0.72f : 1.3f, w0 = f == 0 ? 0.62f : f == 1 ? 1.1f : 1.6f;
        for (int side = 0; side < (kind == 2 ? 4 : 1); ++side) {
            const Xf was = m.at;
            if (kind == 2) m.at = was * turnY(kPi * 0.5f * static_cast<float>(side)) * move(0, 0, -half + deep);
            int row = 0;
            for (float y = -0.7f; y < tall; y += h, ++row) for (float x = -half - (row % 2 ? w0 * 0.5f : 0.0f); x < half;) {
                const float w = w0 * d.range(0.75f, 1.3f), a = std::max(x, -half), b = std::min(x + w, half), mid = 0.5f * (a + b), my = y + h * 0.5f, t = kind == 2 ? top(mid + 6.0f * static_cast<float>(side)) * (side == 1 ? 0.62f : 1.0f) : top(mid);
                x += w;
                if (b - a < 0.1f || my > t || (open(mid, my) && open(a + 0.1f, my) && open(b - 0.1f, my)) || open(mid, my)) continue;
                m.of(Masonry, kStone * d.range(0.78f, 1.15f)), m.ao = lerp(0.72f, 1.0f, smoothstep(0.0f, 1.5f, y));
                const float j = f ? 0.0f : 0.012f, out = f ? 0.0f : d.range(-0.045f, 0.045f), sink = f ? 0.0f : d.range(0.0f, 0.03f);
                m.box({a + j, y, -deep - out}, {b - j, y + h - j - sink, deep + out});
            }
            m.at = was;
        }
        if (f < 2) for (int k = 0; k < 16; ++k) { const float q = d.range(0.2f, 0.5f), a = d.range(0.0f, 30.0f); m.of(Rock, kStone * d.range(0.7f, 1.0f)), m.blob({d.range(-half - 1.5f, half + 1.5f), 0.05f, d.range(-3.2f, 3.2f)}, {q * 1.2f, q * 0.7f, q}, 5, 8, [a](Vec3 v) { return 1.0f + 0.2f * std::sin(v.x * 3.0f + a) * std::sin(v.y * 3.0f + a) - 0.15f * std::abs(v.x * v.z); }); }
        if (f < 2) { m.of(Leaf, {0.082f, 0.112f, 0.034f}), m.layer = LBirch; for (int k = 0; k < (f ? 24 : 80); ++k) { const float x = d.range(-half, half), y = d.range(0.0f, std::max(top(x), 0.4f)); if (open(x, y) || std::sin(x * 1.7f + s) < 0.1f) continue; const float z = (d.unit() < 0.5f ? -1.0f : 1.0f) * (deep + 0.10f); const float q = d.range(0.25f, 0.5f) * (f ? 1.7f : 1.0f); m.card({x, y, kind == 2 ? -half + deep + z : z}, {q, d.range(-0.1f, 0.1f), 0.12f * d.signedUnit()}, {d.range(-0.1f, 0.1f), q, 0.0f}, {0, 0.4f, sign(z)}, 0.8f, 0.1f, 0.2f); } }
    });
    if (kind == 0) o.solids = {{{-2.85f, 2, 0}, {1.35f, 3, deep}}, {{2.85f, 2, 0}, {1.35f, 3, deep}}};
    else if (kind == 1) o.solids = {{{0, 1, 0}, {half, 2, deep}}};
    else o.solids = {{{-1.9f, 2, -half + deep}, {1.1f, 4, deep}}, {{1.9f, 2, -half + deep}, {1.1f, 4, deep}}, {{half - deep, 2, 0}, {deep, 4, half}}, {{deep - half, 2, 0}, {deep, 4, half}}, {{0, 2, half - deep}, {half, 4, deep}}};
    return o;
}

// The harvester: as long as a village street, quiet; ivory and rust, on eight wide wheels. It looks along -z; the reel (a piece of its own) turns about x at (0, 1.6, -9.6).
Model harvester(int) {
    return made(5200.0f, 90.0f, 420.0f, 3, [](Mesh& m, int f) {
        const int n = f == 0 ? 22 : f == 1 ? 12 : 7;
        for (const float x : {-2.7f, 2.7f}) for (int k = 0; k < 4; ++k) {
            const Xf was = m.at;
            const float z = -4.2f + 3.1f * static_cast<float>(k);
            m.at = move(x, 1.15f, z) * turnZ(kPi * 0.5f);
            m.of(Metal, kDark), m.lathe({{0.7f, -0.62f}, {1.08f, -0.55f}, {1.16f, -0.3f}, {1.16f, 0.3f}, {1.08f, 0.55f}, {0.7f, 0.62f}}, n);
            m.of(Metal, kBrass * 0.8f), m.lathe({{0.0f, -0.5f}, {0.68f, -0.45f}, {0.68f, 0.45f}, {0.0f, 0.5f}}, n);
            if (!f) { m.of(Metal, kDark * 0.7f); for (int q = 0; q < 26; ++q) { const float a = kTau * static_cast<float>(q) / 26.0f; m.beam({1.16f * std::cos(a), -0.5f, 1.16f * std::sin(a)}, {1.16f * std::cos(a + 0.12f), 0.5f, 1.16f * std::sin(a + 0.12f)}, 0.09f, 0.10f); } }
            m.at = was;
        }
        // The body: a rounded house of worn ivory plates with a waist of brass.
        const auto shell = [&](float z0, float z1, float w, float y0, float y1, Vec3 c, float round_) {
            std::vector<std::vector<Vec3>> rows;
            const int k_ = f == 2 ? 4 : 9;
            for (int k = 0; k <= k_; ++k) {
                const float t = static_cast<float>(k) / static_cast<float>(k_), e = std::pow(std::max(1.0f - std::pow(std::abs(2.0f * t - 1.0f), 6.0f), 0.0f), 0.32f), z = lerp(z0, z1, t);
                std::vector<Vec3> p;
                for (int q = 0; q < n * 2; ++q) { const float a = kTau * (static_cast<float>(q) + 0.5f) / static_cast<float>(n * 2), cs = std::cos(a), sn = std::sin(a); p.push_back({w * e * sign(cs) * std::pow(std::abs(cs), round_), 0.5f * (y0 + y1) + 0.5f * (y1 - y0) * lerp(0.72f, 1.0f, e) * sign(sn) * std::pow(std::abs(sn), round_), z}); }
                rows.push_back(p);
            }
            m.of(Metal, c), m.sheet(rows, true);
        };
        shell(-5.4f, 6.6f, 2.35f, 1.5f, 5.0f, kIvory, 0.34f);
        shell(-6.9f, -3.2f, 1.75f, 2.7f, 5.9f, kIvory * 1.08f, 0.40f);
        shell(1.0f, 6.0f, 2.05f, 4.4f, 6.5f, kBrass, 0.36f);
        m.of(Window, {0.030f, 0.038f, 0.045f}), m.box({-1.25f, 4.2f, -7.0f}, {1.25f, 5.1f, -6.3f}, true);
        m.of(Metal, kBrass * 0.8f), m.box({-2.45f, 2.55f, -5.0f}, {2.45f, 2.75f, 6.2f});
        if (f < 2) {
            m.of(Metal, kIvory * 0.72f);
            for (int k = 0; k < 9; ++k) for (const float x : {-1.0f, 1.0f}) m.box({x * 2.36f - 0.05f, 1.9f, -4.4f + 1.2f * static_cast<float>(k)}, {x * 2.36f + 0.05f, 4.6f, -4.28f + 1.2f * static_cast<float>(k)}, true);
            for (int k = 0; k < 6; ++k) m.rod({-2.3f, 1.7f + 0.5f * static_cast<float>(k), 6.7f}, {2.3f, 1.7f + 0.5f * static_cast<float>(k), 6.7f}, 0.05f, 5);
            m.of(Metal, kDark), m.rod({1.5f, 6.2f, 4.5f}, {1.5f, 8.6f, 4.5f}, 0.04f, 5), m.rod({-1.6f, 6.2f, 3.8f}, {-1.6f, 7.5f, 3.8f}, 0.03f, 4);
        }
        // The arm that carries the grain away, folded up over it, as the well-sweeps of these villages are.
        m.of(Metal, kBrass), m.tube({{0, 5.6f, 4.6f}, {0, 9.4f, 5.4f}}, {0.42f, 0.34f}, std::max(n / 2, 6)), m.blob({0, 9.5f, 5.4f}, {0.55f, 0.55f, 0.55f}, 7, 10);
        m.of(Metal, kIvory), m.tube({{0, 9.5f, 5.4f}, {4.2f, 8.4f, 3.6f}, {8.6f, 6.4f, 1.6f}}, {0.34f, 0.30f, 0.24f}, std::max(n / 2, 6)), m.of(Metal, kDark), m.tube({{8.6f, 6.5f, 1.6f}, {8.9f, 5.2f, 1.5f}}, {0.30f, 0.22f}, 8);
        // The table with the knives.
        m.of(Metal, kIvory * 0.85f), m.quad({-5.6f, 0.45f, -9.6f}, {5.6f, 0.45f, -9.6f}, {5.6f, 0.5f, -8.2f}, {-5.6f, 0.5f, -8.2f}), m.quad({-5.6f, 0.5f, -8.2f}, {5.6f, 0.5f, -8.2f}, {5.6f, 1.9f, -8.0f}, {-5.6f, 1.9f, -8.0f}), m.quad({5.6f, 1.9f, -7.95f}, {-5.6f, 1.9f, -7.95f}, {-5.6f, 0.4f, -8.1f}, {5.6f, 0.4f, -8.1f});
        for (const float x : {-5.65f, 5.65f}) m.quad({x, 0.35f, -10.4f}, {x, 0.35f, -8.0f}, {x, 2.0f, -8.0f}, {x, 1.0f, -10.0f});
        m.of(Metal, kBrass), m.tube({{0, 1.2f, -8.0f}, {0, 2.6f, -5.0f}}, {0.75f, 0.85f}, 8, true, 0.6f), m.beam({-5.2f, 1.9f, -8.1f}, {-5.2f, 1.6f, -9.6f}, 0.12f, 0.16f), m.beam({5.2f, 1.9f, -8.1f}, {5.2f, 1.6f, -9.6f}, 0.12f, 0.16f);
        m.of(Glow, {1.0f, 0.70f, 0.34f}); for (const float x : {-1.0f, 1.0f}) m.blob({x * 1.25f, 3.5f, -6.95f}, {0.17f, 0.17f, 0.07f}, 5, 9);
    }, {{{0, 3, 0.6f}, {3.4f, 3.5f, 6.4f}}, {{0, 1, -8.8f}, {5.6f, 1.2f, 1.2f}}});
}


}  // namespace

void makeShore(Library& l) {
    l.lighthouse = several(l, 1, lighthouse);
    l.pier = several(l, 1, [](int) {      // 6 m of it along z, its boards at 0
        return made(1500.0f, 60.0f, 1e9f, 2, [](Mesh& m, int f) {
            Rng r(31);
            for (const float x : {-0.95f, 0.95f}) for (const float z : {-2.8f, 0.0f, 2.8f}) { const float up = r.unit() < 0.45f ? r.range(0.4f, 0.8f) : -0.1f; m.of(Wood, kSalt * 0.72f), m.tube({{x, -4.6f, z}, {x + r.range(-0.05f, 0.05f), up, z}}, {0.15f, 0.13f}, f ? 5 : 9); }
            m.of(Wood, kSalt * 0.8f); for (const float x : {-0.75f, 0.75f}) m.beam({x, -0.16f, -3.0f}, {x, -0.16f, 3.0f}, 0.16f, 0.2f);
            for (const float z : {-2.8f, 0.0f, 2.8f}) m.beam({-1.1f, -0.30f, z}, {1.1f, -0.30f, z}, 0.14f, 0.14f);
            const int n = f ? 8 : 27;
            for (int k = 0; k < n; ++k) { const float z = -3.0f + 6.0f * (static_cast<float>(k) + 0.5f) / static_cast<float>(n), h = r.range(-0.014f, 0.014f), w = 3.0f / static_cast<float>(n) - (f ? 0.0f : 0.012f); m.tint = kSalt * r.range(0.75f, 1.25f); m.box({-1.1f + r.range(-0.07f, 0.05f), -0.055f + h, z - w}, {1.1f + r.range(-0.05f, 0.07f), h, z + w}); }
        });
    });
    l.rowboat = several(l, 3, [](int n) {
        return made(1300.0f, 35.0f, 1e9f, 2, [n](Mesh& m, int f) {
            hull(m, 2.45f, 0.82f, 0.62f, f, n == 0 ? Vec3{0.150f, 0.205f, 0.225f} : n == 1 ? kSalt * 0.8f : Vec3{0.215f, 0.165f, 0.105f}, kSalt, false);
            m.of(Wood, kSalt * 1.1f); for (const float z : {-1.1f, 0.15f, 1.35f}) m.box({-0.70f, 0.36f, z - 0.13f}, {0.70f, 0.41f, z + 0.13f}, true);
            if (!f) { m.of(Wood, {0.33f, 0.24f, 0.14f}); for (const float x : {-0.28f, 0.30f}) m.rod({x, 0.44f, -1.6f}, {x * 1.3f, 0.47f, 1.2f}, 0.022f, 5), m.box({x * 1.3f - 0.07f, 0.45f, 1.2f}, {x * 1.3f + 0.07f, 0.475f, 1.8f}, true); }
        }, {{{0, 0.3f, 0}, {0.75f, 0.42f, 2.2f}}});
    });
    l.fisher = several(l, 3, fisher);
    l.nets = several(l, 1, [](int) {      // hung up to dry
        return made(420.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f) {
            m.of(Wood, kSalt); for (const float x : {-2.4f, 0.0f, 2.4f}) m.beam({x, -0.4f, 0}, {x, 1.9f, 0}, 0.09f, 0.09f); m.rod({-2.6f, 1.88f, 0}, {2.6f, 1.88f, 0}, 0.04f, 5);
            m.of(Cloth, {0.155f, 0.135f, 0.100f});
            const auto on = [](float x, float y) { return Vec3{x, y - 0.12f * std::sin(x * 1.3f + 0.6f) * (1.9f - y), 0.12f * std::sin(x * 2.2f + y * 1.5f)}; };
            const float s = f ? 0.4f : 0.15f, w = f ? 0.012f : 0.005f;
            for (float x = -2.4f; x <= 2.4f; x += s) for (float y = 0.35f; y < 1.85f; y += s) m.rod(on(x, y), on(x + s * 0.5f, y + s * 0.5f), w, 3, false), m.rod(on(x + s, y), on(x + s * 0.5f, y + s * 0.5f), w, 3, false), m.rod(on(x, y + s), on(x + s * 0.5f, y + s * 0.5f), w, 3, false), m.rod(on(x + s, y + s), on(x + s * 0.5f, y + s * 0.5f), w, 3, false);
            m.of(Wood, {0.36f, 0.24f, 0.12f}); for (int k = 0; k < 12; ++k) m.blob({-2.3f + 0.42f * static_cast<float>(k), 1.8f, 0.05f}, {0.05f, 0.035f, 0.035f}, 4, 6);
        }, {{{0, 0.8f, 0}, {2.5f, 1.1f, 0.12f}}});
    });
    l.boathouse = several(l, 1, [](int) {
        return made(3200.0f, 60.0f, 400.0f, 3, [](Mesh& m, int f) {
            Rng r(12);
            const float L = 4.2f, W = 2.7f, H = 3.0f;
            m.of(Wood, kSalt * 0.7f); for (const float x : {-L, -L * 0.33f, L * 0.33f, L}) for (const float z : {-W, W}) m.box({x - 0.13f, -3.0f, z - 0.13f}, {x + 0.13f, H, z + 0.13f});
            m.box({-L - 0.15f, -0.1f, -W - 1.7f}, {L + 0.15f, 0.03f, W + 0.15f}, true);
            for (int s = 0; s < 4; ++s) { const float len = s % 2 ? W : L, off = s % 2 ? L : W; const Xf t = turnY(static_cast<float>(s) * kPi * 0.5f); const int n = f ? 1 : 13; for (int k = 0; k < n; ++k) { const float a = H * static_cast<float>(k) / static_cast<float>(n), b = H * static_cast<float>(k + 1) / static_cast<float>(n); m.tint = kSalt * (f ? 0.85f : r.range(0.68f, 1.05f)); m.quad(t.point({len, a, -off - 0.03f}), t.point({-len, a, -off - 0.03f}), t.point({-len, b, -off}), t.point({len, b, -off}), 0.9f, 0.9f, 0.7f, 0.7f); } }
            m.of(Shingle, kSalt * 0.72f);
            for (const float s : {-1.0f, 1.0f}) m.quad({-L - 0.5f, H - 0.35f, s * (W + 0.9f)}, {L + 0.5f, H - 0.35f, s * (W + 0.9f)}, {L + 0.5f, H + 1.75f, 0}, {-L - 0.5f, H + 1.75f, 0});
            m.of(Wood, kSalt * 0.8f); for (const float s : {-1.0f, 1.0f}) m.face({s * L, H, -W}, {s * L, H, W}, {s * L, H + 1.6f, 0});
            if (f < 2) { m.of(Wood, {0.10f, 0.13f, 0.14f}), m.box({0.4f, 0, -W - 0.10f}, {1.5f, 2.1f, -W - 0.02f}); m.of(Window, {0.03f, 0.038f, 0.045f}); for (const float x : {-2.9f, -1.3f, 2.8f}) m.box({x - 0.4f, 1.1f, -W - 0.05f}, {x + 0.4f, 1.95f, -W - 0.01f}); m.of(Metal, kIron), m.rod({0.0f, 2.35f, -W - 0.4f}, {0.0f, 2.35f, -W}, 0.015f, 4), m.of(Glow, {1.0f, 0.62f, 0.25f}), m.blob({0.0f, 2.18f, -W - 0.4f}, {0.09f, 0.14f, 0.09f}, 5, 8); }
        }, {{{0, 1.5f, 0}, {4.25f, 2.0f, 2.75f}}});
    });
    const auto column = [](Mesh& m, int f, float w, float h, unsigned seed, Vec3 tint, Mat mat, bool green) {
        Rng r(seed);
        const float s = r.range(0.0f, 40.0f);
        const int n = f == 0 ? 40 : f == 1 ? 18 : 9, k_ = f == 0 ? 26 : f == 1 ? 12 : 6;
        std::vector<std::vector<Vec3>> rows;
        for (int k = 0; k <= k_; ++k) {
            const float t = static_cast<float>(k) / static_cast<float>(k_), y = lerp(-0.18f * h, h, t);
            const float g = w * (1.05f - 0.22f * std::sin(kPi * std::pow(t, 0.8f)) + 0.16f * t + 0.07f * std::sin(t * 23.0f + s)) * (t > 0.93f ? std::sqrt(std::max(1.0f - (t - 0.93f) / 0.07f, 0.0f)) * 0.9f + 0.05f : 1.0f);
            std::vector<Vec3> p;
            for (int q = 0; q < n; ++q) { const float a = kTau * static_cast<float>(q) / static_cast<float>(n), e = g * (1.0f + 0.13f * std::sin(a * 3.0f + s + t * 2.0f) + 0.08f * std::sin(a * 7.0f - s + t * 3.0f) + 0.05f * std::sin(a * 13.0f + 9.0f * t)); p.push_back({e * std::cos(a) + 0.15f * w * std::sin(t * 3.0f + s), y, e * std::sin(a)}); }
            rows.push_back(p);
        }
        m.of(mat, tint), m.sheet(rows, true, true);
        if (green && f < 2) { m.of(Leaf, {0.082f, 0.108f, 0.036f}), m.layer = LOak; for (int k = 0; k < (f ? 30 : 110); ++k) { const float a = r.range(0.0f, kTau), d = w * std::sqrt(r.unit()), q = w * r.range(0.10f, 0.22f) * (f ? 1.8f : 1.0f); m.card({d * std::cos(a), h + q * 0.5f - 0.08f * h * (d / w) * (d / w), d * std::sin(a)}, {q, 0, 0.3f * q * r.signedUnit()}, {0, q, 0}, {0, 1, 0}, 0.85f, 0.1f, 0.2f); } }
    };
    l.stack = several(l, 4, [&](int n) { const float h = 13.0f + 6.0f * static_cast<float>(n), w = 4.2f + 1.0f * static_cast<float>(n % 3); return made(6500.0f, 160.0f, 900.0f, 3, [&, h, w](Mesh& m, int f) { column(m, f, w, h, 2900u + static_cast<unsigned>(n), {0.225f, 0.205f, 0.165f}, Rock, true); }, {{{0, h * 0.4f, 0}, {w, h * 0.6f, w}, 0, true}}); });
    l.pillar = several(l, 3, [&](int n) { const float h = 210.0f + 90.0f * static_cast<float>(n), w = 46.0f + 12.0f * static_cast<float>(n); return made(20000.0f, 900.0f, 4000.0f, 3, [&, h, w](Mesh& m, int f) { column(m, f, w, h, 2950u + static_cast<unsigned>(n), {0.195f, 0.185f, 0.160f}, Haze, false); }); });
    l.ruinArch = several(l, 2, [](int n) { return ruin(0, n); }), l.ruinWall = several(l, 3, [](int n) { return ruin(1, n); }), l.ruinTower = several(l, 1, [](int n) { return ruin(2, n); });
    l.airship = several(l, 3, airship);
    l.harvester = several(l, 1, harvester);
    l.reel = several(l, 1, [](int) {
        return made(2600.0f, 90.0f, 1e9f, 2, [](Mesh& m, int f) {
            m.of(Metal, kBrass), m.rod({-5.4f, 0, 0}, {5.4f, 0, 0}, 0.11f, 7);
            for (int k = 0; k < 6; ++k) { const float a = kTau * static_cast<float>(k) / 6.0f, y = 1.05f * std::cos(a), z = 1.05f * std::sin(a); m.of(Wood, {0.33f, 0.24f, 0.14f}), m.beam({-5.4f, y, z}, {5.4f, y, z}, 0.10f, 0.05f); m.of(Metal, kIron * 1.4f); for (const float x : {-5.3f, -1.8f, 1.8f, 5.3f}) m.beam({x, 0, 0}, {x, y, z}, 0.05f, 0.05f); if (!f) for (int q = 0; q < 36; ++q) m.rod({-5.3f + 0.303f * static_cast<float>(q), y, z}, {-5.3f + 0.303f * static_cast<float>(q), y - 0.26f, z + 0.03f}, 0.008f, 3, false); }
        });
    });
    l.drone = several(l, 1, [](int) {     // over the crops, no bigger than a goose
        return made(700.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f) {
            m.of(Metal, kIvory), m.blob({0, 0, 0}, {0.26f, 0.13f, 0.40f}, f ? 5 : 9, f ? 8 : 14), m.of(Metal, kBrass), m.blob({0, -0.10f, -0.18f}, {0.10f, 0.10f, 0.10f}, 6, 9);
            for (const float x : {-1.0f, 1.0f}) for (const float z : {-0.36f, 0.36f}) { m.of(Metal, kDark), m.beam({x * 0.15f, 0.03f, z * 0.6f}, {x * 0.55f, 0.08f, z}, 0.035f, 0.03f), m.of(Wood, {0.33f, 0.24f, 0.14f}), m.at = move(x * 0.62f, 0.08f, z), m.lathe({{0.24f, -0.035f}, {0.27f, 0.0f}, {0.24f, 0.035f}, {0.225f, 0.0f}, {0.24f, -0.035f}}, f ? 8 : 18), m.at = Xf{}; }
        });
    });
    l.spider = several(l, 1, [](int) {    // the body of the orchard's gardener; its legs are of the field hands' kind
        return made(900.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f) {
            m.of(Metal, kIvory), m.lathe({{0.0f, -0.26f}, {0.34f, -0.20f}, {0.52f, 0.0f}, {0.46f, 0.18f}, {0.18f, 0.32f}, {0.0f, 0.34f}}, f ? 10 : 22), m.of(Metal, kBrass), m.lathe({{0.51f, -0.06f}, {0.56f, -0.02f}, {0.56f, 0.03f}, {0.51f, 0.07f}}, f ? 10 : 22);
            m.of(Straw, {0.30f, 0.195f, 0.095f}), m.at = move(0, 0.42f, 0.1f), m.lathe({{0.22f, -0.15f}, {0.30f, 0.18f}, {0.27f, 0.18f}, {0.2f, 0.0f}, {0.0f, 0.0f}}, 12), m.at = Xf{};
            m.of(Glow, {0.95f, 0.62f, 0.26f}), m.blob({0, 0.06f, -0.52f}, {0.06f, 0.06f, 0.03f}, 5, 8);
        });
    });
}

}  // namespace lany
