// What the second atlas shows: the wayside shrine, the church with onion domes and its roofed gate, oxen made of metal before a covered wagon, the summer oven in the
// yard, the well with arms of its own, the market, the pond's ducks and lilies, the wooden bridge, the rail fence round the wheat.
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

const Vec3 kLime{0.70f, 0.665f, 0.585f}, kOld{0.200f, 0.150f, 0.100f}, kGrey{0.235f, 0.205f, 0.165f}, kNew{0.330f, 0.215f, 0.115f}, kIron{0.085f, 0.080f, 0.078f}, kSteel{0.150f, 0.145f, 0.140f}, kStone{0.255f, 0.235f, 0.200f}, kGold{0.55f, 0.36f, 0.09f}, kCanvas{0.50f, 0.41f, 0.285f};

Set of(Library& l, int many, float see, float a, float b, int lods, const std::function<void(Mesh&, int, int)>& make, std::vector<Solid> s = {}) {
    return several(l, many, [&](int n) { Model o; for (int f = 0; f < lods; ++f) make(o.lod[f], f, n); o.see = see, o.reach[0] = a, o.reach[1] = b, o.solids = s; return o; });
}
void gable(Mesh& m, float x, float y, float z, float rise, Vec3 c) {      // two slopes, the ridge along x, thick at the edge
    m.of(Shingle, c);
    for (const float s : {-1.0f, 1.0f}) { m.quad({-x, y, s * z}, {x, y, s * z}, {x, y + rise, 0}, {-x, y + rise, 0}); m.quad({-x, y - 0.05f, s * z}, {x, y - 0.05f, s * z}, {x, y, s * z}, {-x, y, s * z}); }
}
void bucket(Mesh& m, Vec3 at, float s, int f) {
    const Xf was = m.at;
    m.at = was * move(at) * grow(s);
    m.of(Wood, kNew * 0.85f), m.lathe({{0.0f, 0.0f}, {0.15f, 0.0f}, {0.19f, 0.32f}, {0.17f, 0.32f}, {0.16f, 0.24f}, {0.0f, 0.24f}}, f ? 8 : 16), m.of(Metal, kIron), m.lathe({{0.158f, 0.05f}, {0.163f, 0.09f}}, f ? 8 : 16), m.lathe({{0.180f, 0.23f}, {0.185f, 0.27f}}, f ? 8 : 16);
    m.at = was;
}
void onion(Mesh& m, float w, float y, int n, Vec3 dome, float cross_) {    // neck, dome, cross
    m.of(Whitewash, kLime), m.lathe({{w * 0.62f, y}, {w * 0.62f, y + w * 1.1f}}, 8, 1, 1, true, kPi / 8);
    m.of(Wood, kLime * 0.9f), m.lathe({{w * 0.62f, y + w * 0.95f}, {w * 0.80f, y + w * 1.08f}, {w * 0.70f, y + w * 1.2f}}, 8, 1, 1, true, kPi / 8);
    y += w * 1.15f;
    m.of(Metal, dome), m.lathe({{w * 0.60f, y}, {w * 0.92f, y + w * 0.32f}, {w * 1.02f, y + w * 0.70f}, {w * 0.93f, y + w * 1.08f}, {w * 0.62f, y + w * 1.50f}, {w * 0.30f, y + w * 1.82f}, {w * 0.12f, y + w * 2.15f}, {0.03f, y + w * 2.55f}}, n);
    y += w * 2.5f;
    m.of(Metal, kGold), m.blob({0, y + 0.05f, 0}, {0.13f * cross_, 0.13f * cross_, 0.13f * cross_}, 5, 8);
    m.box({-0.04f, y, -0.03f}, {0.04f, y + 1.7f * cross_, 0.03f}), m.box({-0.45f * cross_, y + 1.05f * cross_, -0.028f}, {0.45f * cross_, y + 1.14f * cross_, 0.028f}), m.box({-0.22f * cross_, y + 1.36f * cross_, -0.028f}, {0.22f * cross_, y + 1.43f * cross_, 0.028f}), m.beam({-0.25f * cross_, y + 0.66f * cross_, 0}, {0.25f * cross_, y + 0.48f * cross_, 0}, 0.055f, 0.07f);
}
void archWindow(Mesh& m, float x, float y, float z, float w, float h, int f) {   // in a wall that looks along -z
    m.of(Window, {0.03f, 0.038f, 0.045f});
    m.quad({x + w, y, z - 0.02f}, {x - w, y, z - 0.02f}, {x - w, y + h, z - 0.02f}, {x + w, y + h, z - 0.02f});
    for (int e = 0; e < 6; ++e) { const float a = kPi * static_cast<float>(e) / 6.0f, b = kPi * static_cast<float>(e + 1) / 6.0f; m.face({x, y + h, z - 0.02f}, {x + w * std::cos(b), y + h + w * std::sin(b), z - 0.02f}, {x + w * std::cos(a), y + h + w * std::sin(a), z - 0.02f}); if (!f) m.of(Whitewash, kLime * 1.05f), m.beam({x + (w + 0.1f) * std::cos(a), y + h + (w + 0.1f) * std::sin(a), z - 0.05f}, {x + (w + 0.1f) * std::cos(b), y + h + (w + 0.1f) * std::sin(b), z - 0.05f}, 0.20f, 0.12f, {0, 0, 1}), m.of(Window, {0.03f, 0.038f, 0.045f}); }
    if (!f) { m.of(Whitewash, kLime * 1.05f); for (const float s : {-1.0f, 1.0f}) m.box({x + s * (w + 0.1f) - 0.1f, y - 0.1f, z - 0.11f}, {x + s * (w + 0.1f) + 0.1f, y + h, z}); m.box({x - w - 0.28f, y - 0.24f, z - 0.16f}, {x + w + 0.28f, y - 0.1f, z}); }
}

// White, square and tall, its bell tower to the west (-z); black domes on one, gold on the other.
Model whiteChurch(int k) {
    Model o;
    const Vec3 dome = k ? Vec3{0.42f, 0.27f, 0.07f} : Vec3{0.055f, 0.062f, 0.070f}, roof{0.095f, 0.110f, 0.105f};
    for (int f = 0; f < 3; ++f) {
        Mesh& m = o.lod[f];
        const int n = f == 0 ? 26 : f == 1 ? 14 : 8;
        const auto block = [&](float x, float z0, float z1, float y0, float y1) {
            m.of(Masonry, kStone), m.box({-x - 0.15f, -1.6f, z0 - 0.15f}, {x + 0.15f, y0, z1 + 0.15f});
            m.of(Whitewash, kLime * 1.06f), m.box({-x, y0, z0}, {x, y1, z1});
            if (f < 2) { m.of(Whitewash, kLime * 1.12f); for (const float a : {-x, x}) for (const float b : {z0, z1}) m.box({a - 0.22f, y0, b - 0.22f}, {a + 0.22f, y1, b + 0.22f}); m.box({-x - 0.35f, y1 - 0.22f, z0 - 0.35f}, {x + 0.35f, y1 + 0.05f, z1 + 0.35f}, true), m.box({-x - 0.2f, y1 - 0.75f, z0 - 0.2f}, {x + 0.2f, y1 - 0.62f, z1 + 0.2f}, true); }
        };
        const auto hip = [&](float x, float z0, float z1, float y, float rise, float in) { const float zm = 0.5f * (z0 + z1), zh = 0.5f * (z1 - z0) + 0.4f, t = in; x += 0.4f; m.of(Metal, roof); const Vec3 a{-x, y, zm - zh}, b{x, y, zm - zh}, c{x, y, zm + zh}, d{-x, y, zm + zh}, e{-x * t, y + rise, zm - zh * t}, g{x * t, y + rise, zm - zh * t}, h{x * t, y + rise, zm + zh * t}, i{-x * t, y + rise, zm + zh * t}; m.quad(b, a, e, g), m.quad(c, b, g, h), m.quad(d, c, h, i), m.quad(a, d, i, e), m.quad(e, i, h, g); };
        block(4.6f, -3.0f, 6.2f, 0.7f, 7.2f), hip(4.6f, -3.0f, 6.2f, 7.2f, 2.0f, 0.42f);
        block(3.0f, 6.2f, 9.8f, 0.7f, 4.6f), hip(3.0f, 6.0f, 9.8f, 4.6f, 1.4f, 0.25f);
        block(2.3f, -8.6f, -4.0f, 0.7f, 9.4f), hip(2.3f, -8.6f, -4.0f, 9.4f, 0.8f, 0.78f);
        block(1.9f, -4.0f, -3.0f, 0.7f, 5.2f);
        { const Xf w = m.at; m.at = w * move(0, 0, 1.6f); m.of(Whitewash, kLime * 1.06f), m.lathe({{2.35f, 8.4f}, {2.35f, 11.6f}, {2.65f, 11.75f}, {2.6f, 11.95f}, {1.4f, 12.6f}}, 8, 1, 1, true, kPi / 8); if (f < 2) for (int q = 0; q < 8; q += 1) { const Xf u = m.at; m.at = u * turnY(kTau * static_cast<float>(q) / 8.0f); archWindow(m, 0, 9.4f, -2.35f * std::cos(kPi / 8), 0.32f, 1.1f, f); m.at = u; } onion(m, 1.75f, 12.4f, n, dome, 1.0f); m.at = w; }
        { const Xf w = m.at; m.at = w * move(0, 0, -6.3f); m.of(Whitewash, kLime * 1.06f); if (f < 2) for (const float x : {-1.35f, 1.35f}) for (const float z : {-1.35f, 1.35f}) m.box({x - 0.38f, 10.0f, z - 0.38f}, {x + 0.38f, 13.0f, z + 0.38f}); else m.box({-1.7f, 10.0f, -1.7f}, {1.7f, 13.0f, 1.7f}); m.box({-1.95f, 13.0f, -1.95f}, {1.95f, 13.5f, 1.95f}, true), m.of(Copper, {0.24f, 0.15f, 0.06f}), m.lathe({{0.68f, 11.2f}, {0.55f, 11.4f}, {0.38f, 12.0f}, {0.28f, 12.4f}, {0.0f, 12.55f}}, 12); m.of(Metal, roof), m.lathe({{2.7f, 13.45f}, {1.3f, 14.4f}, {0.9f, 14.9f}}, 4, 1, 1, true, kPi / 4); onion(m, 1.15f, 14.5f, n, dome, 0.8f); m.at = w; }
        if (f < 2) for (const float x : {-3.3f, 3.3f}) for (const float z : {-1.8f, 5.0f}) { const Xf w = m.at; m.at = w * move(x, 0, z); onion(m, 0.62f, 7.6f, n / 2 + 3, dome, 0.45f); m.at = w; }
        if (f < 2) {
            for (const float s : {-1.0f, 1.0f}) { const Xf w = m.at; m.at = w * turnY(s * kPi * 0.5f); for (const float z : {-1.2f, 1.6f, 4.4f}) archWindow(m, s * z, 2.3f, -4.6f, 0.48f, 1.9f, f); m.at = w * turnY(s * kPi * 0.5f); archWindow(m, s * -6.3f, 5.6f, -2.3f, 0.36f, 1.4f, f); m.at = w; }
            archWindow(m, 0, 5.6f, -8.6f, 0.42f, 1.5f, f);
            m.of(Wood, {0.17f, 0.095f, 0.05f}), m.box({-0.85f, 0.7f, -8.70f}, {0.85f, 3.3f, -8.55f}); m.of(Metal, {0.09f, 0.10f, 0.10f}); for (const float s : {-1.0f, 1.0f}) m.quad({s * 1.5f, 3.5f, -9.9f}, {s * 1.5f, 3.5f, -8.5f}, {0, 4.4f, -8.5f}, {0, 4.4f, -9.9f});
            m.of(Wood, kLime); for (const float x : {-1.25f, 1.25f}) m.rod({x, 0, -9.7f}, {x, 3.55f, -9.7f}, 0.10f, 8);
            m.of(Masonry, kStone); for (int q = 0; q < 4; ++q) m.box({-1.7f - 0.15f * static_cast<float>(q), -1.6f, -10.0f - 0.32f * static_cast<float>(q)}, {1.7f + 0.15f * static_cast<float>(q), 0.68f - 0.17f * static_cast<float>(q), -8.6f});
        }
    }
    o.solids = {{{0, 3, 1.6f}, {4.8f, 6, 4.8f}}, {{0, 3, 8.0f}, {3.1f, 5, 2.0f}}, {{0, 3, -6.0f}, {2.5f, 7, 2.8f}}};
    o.see = 10000.0f, o.reach[0] = 90.0f, o.reach[1] = 560.0f;
    return o;
}

void stoneCourses(Mesh& m, Vec3 lo, Vec3 hi, int f, Rng& r) {
    if (f) { m.of(Masonry, kStone), m.box(lo, hi, true); return; }
    m.of(Masonry, kStone * 0.45f), m.box(lo + Vec3(0.05f), hi - Vec3(0.05f), true);
    const float h = 0.24f;
    for (float y = lo.y; y < hi.y - 0.02f; y += h) for (int s = 0; s < 4; ++s) {
        const bool along = s < 2;
        const float a0 = along ? lo.x : lo.z, a1 = along ? hi.x : hi.z;
        for (float a = a0; a < a1 - 0.02f;) { const float w = std::min(r.range(0.26f, 0.5f), a1 - a), z = along ? (s ? hi.z : lo.z) : (s == 2 ? lo.x : hi.x), q = r.range(0.06f, 0.10f), t = std::min(y + h - 0.02f, hi.y); m.of(Rock, kStone * r.range(0.75f, 1.2f)); if (along) m.box({a + 0.01f, y, z - q}, {a + w - 0.01f, t, z + q}, true); else m.box({z - q, y, a + 0.01f}, {z + q, t, a + w - 0.01f}, true); a += w; }
    }
}

}  // namespace

void makeAtlas(Library& l) {
    l.whiteChurch = several(l, 2, whiteChurch);
    l.shrine = of(l, 2, 900.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f, int n) {      // a saint under a small roof, on a post by the road
        m.of(Wood, kOld), m.beam({0, -0.6f, 0}, {0, 3.1f, 0}, 0.24f, 0.24f);
        for (const float s : {-1.0f, 1.0f}) m.beam({0, 1.75f, 0}, {s * 0.42f, 2.15f, 0}, 0.09f, 0.10f), m.beam({s * 0.40f, 2.05f, 0}, {s * 0.40f, 3.05f, 0}, 0.08f, 0.10f), m.beam({s * 0.40f, 2.7f, 0}, {s * 0.78f, 3.0f, 0}, 0.07f, 0.08f);
        m.box({-0.46f, 2.06f, -0.17f}, {0.46f, 2.15f, 0.17f}, true), m.box({-0.38f, 2.15f, 0.06f}, {0.38f, 3.05f, 0.12f});
        const Xf w = m.at;
        m.at = w * turnY(kPi * 0.5f), gable(m, 0.42f, 2.98f, 0.95f, 0.55f, kGrey * 0.85f), m.at = w;
        m.of(Metal, kIron), m.box({-0.025f, 3.5f, -0.02f}, {0.025f, 4.05f, 0.02f}), m.box({-0.15f, 3.82f, -0.018f}, {0.15f, 3.87f, 0.018f});
        if (!f) { m.of(Embroidery, {0.62f, 0.58f, 0.48f}), m.box({-0.30f, 2.20f, 0.035f}, {0.30f, 2.98f, 0.06f}); m.of(Plain, n ? Vec3{0.10f, 0.15f, 0.30f} : Vec3{0.33f, 0.06f, 0.05f}), m.blob({0, 2.42f, 0.0f}, {0.15f, 0.24f, 0.07f}, 7, 12), m.of(Metal, kGold), m.blob({0, 2.76f, 0.03f}, {0.125f, 0.125f, 0.02f}, 5, 14), m.of(Skin, {0.40f, 0.25f, 0.17f}), m.blob({0, 2.75f, -0.02f}, {0.065f, 0.085f, 0.05f}, 6, 10); m.of(Glow, {1.0f, 0.55f, 0.2f}), m.blob({0.22f, 2.21f, -0.08f}, {0.025f, 0.045f, 0.025f}, 4, 6); for (int k = 0; k < 9; ++k) m.of(Plain, k % 2 ? Vec3{0.55f, 0.12f, 0.10f} : Vec3{0.6f, 0.45f, 0.1f}), m.blob({-0.32f + 0.08f * static_cast<float>(k), 2.17f, -0.13f}, {0.035f, 0.03f, 0.03f}, 3, 6); }
    }, {{{0, 1.5f, 0}, {0.18f, 2, 0.18f}, 0, true}});
    l.stoneGate = of(l, 1, 1500.0f, 50.0f, 1e9f, 2, [](Mesh& m, int f, int) {     // of a churchyard: two piers of field stone and a roof over them
        Rng r(8); for (const float s : {-1.0f, 1.0f}) stoneCourses(m, {s * 1.55f - 0.42f, -0.4f, -0.42f}, {s * 1.55f + 0.42f, 2.35f, 0.42f}, f, r);
        m.of(Wood, kOld), m.beam({-2.4f, 2.45f, -0.3f}, {2.4f, 2.45f, -0.3f}, 0.16f, 0.2f), m.beam({-2.4f, 2.45f, 0.3f}, {2.4f, 2.45f, 0.3f}, 0.16f, 0.2f); for (const float x : {-1.9f, 0.0f, 1.9f}) m.beam({x, 2.5f, 0}, {x, 3.25f, 0}, 0.12f, 0.12f);
        gable(m, 2.7f, 2.45f, 1.1f, 0.85f, kGrey * 0.8f);
        for (const float s : {-1.0f, 1.0f}) { const Xf w = m.at; m.at = w * move(s * 1.1f, 0, 0) * turnY(s * 1.15f); for (int k = 0; k < 5; ++k) m.of(Wood, kOld * 1.1f), m.box({-s * 0.22f * static_cast<float>(k) - 0.09f, 0.1f, -0.03f}, {-s * 0.22f * static_cast<float>(k) + 0.09f, 1.7f, 0.03f}, true); m.at = w; }
    }, {{{-1.55f, 1, 0}, {0.45f, 1.5f, 0.45f}}, {{1.55f, 1, 0}, {0.45f, 1.5f, 0.45f}}});

    // The chumak's wagon (docs/people/10): four wheels, a deep box that leans outward, sacks and barrels in it, no cover. The oxen draw it by the pole.
    l.wagon = of(l, 1, 2200.0f, 45.0f, 1e9f, 2, [](Mesh& m, int f, int) {
        for (const float z : {-1.35f, 1.30f}) {
            const float r = z < 0.0f ? 0.53f : 0.66f;
            m.of(Wood, kOld * 0.8f), m.beam({-1.02f, r, z}, {1.02f, r, z}, 0.12f, 0.13f), m.beam({-0.62f, 0.90f, z}, {0.62f, 0.90f, z}, 0.13f, 0.14f), m.beam({-0.42f, r, z}, {-0.42f, 0.9f, z}, 0.10f, 0.12f), m.beam({0.42f, r, z}, {0.42f, 0.9f, z}, 0.10f, 0.12f);
            for (const float x : {-1.02f, 1.02f}) {
                m.at = move(x, r, z) * turnZ(kPi * 0.5f);
                m.of(Wood, kOld), m.lathe({{r - 0.085f, -0.040f}, {r - 0.012f, -0.040f}, {r - 0.012f, 0.040f}, {r - 0.085f, 0.040f}, {r - 0.085f, -0.040f}}, f ? 14 : 32), m.of(Metal, kIron), m.lathe({{r - 0.010f, -0.042f}, {r, -0.036f}, {r, 0.036f}, {r - 0.010f, 0.042f}}, f ? 14 : 32);
                m.of(Wood, kOld * 0.9f), m.lathe({{0.0f, -0.16f}, {0.055f, -0.15f}, {0.085f, -0.06f}, {0.095f, 0.0f}, {0.085f, 0.06f}, {0.055f, 0.15f}, {0.0f, 0.16f}}, f ? 8 : 16);
                if (!f) m.of(Metal, kIron), m.lathe({{0.089f, -0.055f}, {0.094f, -0.055f}, {0.094f, -0.030f}, {0.089f, -0.030f}}, 16), m.lathe({{0.089f, 0.030f}, {0.094f, 0.030f}, {0.094f, 0.055f}, {0.089f, 0.055f}}, 16);
                m.of(Wood, kOld); for (int k = 0; k < (f ? 8 : 12); ++k) { const float a = kTau * (static_cast<float>(k) + 0.5f) / (f ? 8.0f : 12.0f); m.tube({{0.07f * std::cos(a), 0, 0.07f * std::sin(a)}, {(r - 0.07f) * std::cos(a), 0, (r - 0.07f) * std::sin(a)}}, {0.026f, 0.020f}, f ? 3 : 6, false); }
                m.at = Xf{};
            }
        }
        Rng r(6);
        m.of(Wood, kOld * 0.7f), m.beam({0, 0.78f, -1.6f}, {0, 0.80f, 1.75f}, 0.13f, 0.13f);
        for (int k = 0; k < 6; ++k) m.of(Wood, kOld * r.range(0.65f, 0.9f)), m.box({-0.66f + 0.22f * static_cast<float>(k), 0.97f, -1.85f}, {-0.445f + 0.22f * static_cast<float>(k), 1.01f, 1.85f}, true);
        const auto side = [&](float t) { return 0.68f + 0.26f * t; };      // how far out the box is, from its floor (0) to its rail (1)
        for (const float s : {-1.0f, 1.0f}) {
            for (int k = 0; k < 4; ++k) { const float a = static_cast<float>(k) * 0.25f, b = a + 0.238f, l0 = 1.85f + 0.12f * a; m.of(Wood, kOld * r.range(0.70f, 1.05f)); m.beam({s * side((a + b) * 0.5f), 1.0f + 0.62f * (a + b) * 0.5f, -l0}, {s * side((a + b) * 0.5f), 1.0f + 0.62f * (a + b) * 0.5f, l0}, 0.035f, 0.150f, normalize(Vec3{s * 0.26f, 0.62f, 0})); }
            m.of(Wood, kOld * 0.8f); for (const float z : {-1.72f, -0.62f, 0.52f, 1.72f}) m.beam({s * 0.715f, 0.93f, z}, {s * 1.005f, 1.76f, z}, 0.075f, 0.055f, {0, 0, 1});
            m.of(Wood, kOld * 1.05f), m.beam({s * 0.965f, 1.655f, -2.05f}, {s * 0.965f, 1.655f, 2.05f}, 0.075f, 0.065f);
            if (!f) for (int k = 0; k < 3; ++k) { const float z0 = -1.72f + 1.147f * static_cast<float>(k); std::vector<Vec3> p; for (int q = 0; q <= 8; ++q) { const float t = static_cast<float>(q) / 8.0f; const float h = 1.60f - 0.52f * 4.0f * t * (1.0f - t) * 0.5f; p.push_back({s * (0.76f + 0.27f * (h - 1.0f) / 0.62f + 0.035f), h, z0 + 1.147f * t}); } m.of(Cloth, {0.22f, 0.155f, 0.085f}), m.tube(p, std::vector<float>(9, 0.013f), 6); }
        }
        for (const float s : {-1.0f, 1.0f}) for (int k = 0; k < 4; ++k) { const float a = static_cast<float>(k) * 0.25f + 0.119f; m.of(Wood, kOld * r.range(0.70f, 1.0f)), m.beam({-side(a), 1.0f + 0.62f * a, s * (1.85f + 0.12f * a)}, {side(a), 1.0f + 0.62f * a, s * (1.85f + 0.12f * a)}, 0.035f, 0.150f, {0, 1, 0}); }
        m.of(Wood, kOld * 0.85f), m.tube({{0, 0.66f, -1.2f}, {0, 0.80f, -2.6f}, {0, 1.28f, -5.80f}}, {0.060f, 0.055f, 0.040f}, f ? 6 : 10), m.beam({-0.26f, 0.62f, -1.35f}, {0, 0.72f, -2.1f}, 0.07f, 0.07f), m.beam({0.26f, 0.62f, -1.35f}, {0, 0.72f, -2.1f}, 0.07f, 0.07f);
        // the load
        const auto sack = [&](Vec3 p, float wide, float high, float turn, int seed) {
            m.at = move(p) * turnY(turn), m.of(Cloth, Vec3{0.30f, 0.235f, 0.150f} * r.range(0.8f, 1.1f));
            const float n = static_cast<float>(seed);
            m.blob({0, high * 0.42f, 0}, {wide, high * 0.46f, wide * 0.72f}, f ? 6 : 14, f ? 9 : 24, [n](Vec3 d) { return 1.0f + 0.07f * std::sin(d.x * 5.0f + n) * std::cos(d.z * 6.0f - n) + 0.045f * std::sin(std::atan2(d.x, d.z) * 9.0f + n) * smoothstep(0.1f, 0.9f, d.y); });
            m.tube({{0, high * 0.80f, 0}, {0.01f, high * 0.95f, 0}, {0.02f, high * 1.12f, 0.01f}}, {0.085f, 0.036f, 0.080f}, f ? 6 : 12), m.of(Cloth, {0.16f, 0.105f, 0.055f}), m.tube({{0, high * 0.925f, 0}, {0.01f, high * 0.965f, 0}}, {0.044f, 0.044f}, f ? 6 : 12), m.at = Xf{};
        };
        const auto keg = [&](const Xf& x, float h, float w) {
            m.at = x, m.of(Wood, kNew * 0.62f), m.lathe({{0.0f, 0.03f}, {w * 0.80f, 0.03f}, {w * 0.84f, 0.0f}, {w * 0.95f, h * 0.25f}, {w, h * 0.5f}, {w * 0.95f, h * 0.75f}, {w * 0.84f, h}, {w * 0.80f, h - 0.03f}, {0.0f, h - 0.03f}}, f ? 10 : 24), m.of(Metal, kIron);
            for (const float t : {0.10f, 0.30f, 0.70f, 0.90f}) { const float q = w * (1.0f - 0.16f * 4.0f * (t - 0.5f) * (t - 0.5f)) + 0.005f; m.lathe({{q, h * t - 0.018f}, {q + 0.005f, h * t}, {q, h * t + 0.018f}}, f ? 10 : 24); }
            m.at = Xf{};
        };
        sack({-0.38f, 1.01f, -1.45f}, 0.34f, 0.80f, 0.3f, 1), sack({0.36f, 1.01f, -1.40f}, 0.33f, 0.86f, -0.4f, 2), sack({-0.36f, 1.01f, -0.78f}, 0.35f, 0.92f, 0.1f, 3), sack({0.38f, 1.01f, -0.72f}, 0.33f, 0.78f, 0.7f, 4), sack({0.02f, 1.52f, -1.08f}, 0.36f, 0.62f, 1.2f, 5), sack({-0.05f, 1.01f, -0.15f}, 0.40f, 0.86f, 1.5f, 6);
        keg(move(-0.38f, 1.01f, 0.62f), 0.95f, 0.33f), keg(move(0.40f, 1.01f, 0.55f), 0.90f, 0.31f), keg(move(-0.45f, 1.32f, 1.40f) * turnZ(-kPi * 0.5f), 0.90f, 0.31f);
    }, {{{0, 1.0f, 0}, {1.05f, 0.95f, 1.95f}}});

    l.oven = of(l, 1, 420.0f, 35.0f, 1e9f, 2, [](Mesh& m, int f, int) {      // the summer kitchen: whitewashed clay, its mouth toward -z
        m.of(Masonry, kStone), m.box({-0.85f, -0.4f, -0.95f}, {0.85f, 0.30f, 0.95f}), m.of(Whitewash, kLime), m.box({-0.78f, 0.30f, -0.85f}, {0.78f, 0.98f, 0.88f}), m.blob({0, 0.98f, 0.10f}, {0.78f, 0.72f, 0.80f}, f ? 6 : 12, f ? 10 : 22), m.lathe({{0.27f, 1.45f}, {0.22f, 2.25f}, {0.29f, 2.30f}, {0.29f, 2.42f}, {0.17f, 2.44f}}, 8, 1, 1, true);
        m.of(Brick, {0.28f, 0.125f, 0.075f}); for (int k = 0; k < 7; ++k) { const float a = kPi * static_cast<float>(k) / 7.0f, b = kPi * static_cast<float>(k + 1) / 7.0f; m.beam({0.33f * std::cos(a), 1.02f + 0.36f * std::sin(a), -0.74f}, {0.33f * std::cos(b), 1.02f + 0.36f * std::sin(b), -0.74f}, 0.13f, 0.12f, {0, 0, 1}); }
        m.of(Plain, {0.010f, 0.008f, 0.007f}); for (int k = 0; k < 7; ++k) { const float a = kPi * static_cast<float>(k) / 7.0f, b = kPi * static_cast<float>(k + 1) / 7.0f; m.face({0, 1.02f, -0.77f}, {0.28f * std::cos(b), 1.02f + 0.31f * std::sin(b), -0.77f}, {0.28f * std::cos(a), 1.02f + 0.31f * std::sin(a), -0.77f}); }
        m.of(Glow, {1.0f, 0.38f, 0.08f}), m.blob({0.02f, 1.05f, -0.775f}, {0.17f, 0.035f, 0.012f}, 4, 8), m.of(Plain, {0.27f, 0.12f, 0.06f}); if (!f) { m.at = move(0.55f, 0.98f, -0.7f), m.lathe({{0.07f, 0.0f}, {0.12f, 0.10f}, {0.10f, 0.19f}, {0.075f, 0.22f}, {0.095f, 0.26f}}, 10), m.at = Xf{}; }
    }, {{{0, 0.8f, 0}, {0.85f, 1.2f, 0.95f}}});
    l.outhouse = of(l, 1, 420.0f, 35.0f, 1e9f, 2, [](Mesh& m, int f, int) {
        Rng r(4); m.of(Wood, kGrey); if (f) m.box({-0.6f, -0.2f, -0.6f}, {0.6f, 2.15f, 0.6f});
        else for (int s = 0; s < 4; ++s) { m.at = turnY(kPi * 0.5f * static_cast<float>(s)); for (int k = 0; k < 7; ++k) { const float x = -0.6f + 0.171f * static_cast<float>(k); m.tint = kGrey * r.range(0.7f, 1.15f), m.box({x, -0.2f, -0.61f - r.range(0.0f, 0.02f)}, {x + 0.163f, 2.15f, -0.57f}); } m.at = Xf{}; }
        if (!f) { m.of(Wood, kGrey * 0.8f); for (const float y : {0.45f, 1.75f}) m.box({-0.45f, y, -0.67f}, {0.45f, y + 0.12f, -0.62f}, true); m.of(Plain, {0.008f, 0.007f, 0.006f}); for (const float x : {-0.045f, 0.045f}) m.blob({x, 1.50f, -0.635f}, {0.055f, 0.05f, 0.012f}, 5, 10); m.face({0.095f, 1.485f, -0.648f}, {-0.095f, 1.485f, -0.648f}, {0, 1.36f, -0.648f}); m.of(Metal, kIron), m.rod({0.38f, 1.0f, -0.68f}, {0.38f, 1.14f, -0.68f}, 0.012f, 5); }
        m.at = turnY(kPi * 0.5f), gable(m, 0.85f, 2.1f, 0.85f, 0.42f, kGrey * 0.75f), m.of(Wood, kGrey * 0.9f); for (const float s : {-1.0f, 1.0f}) m.face({s * 0.6f, 2.12f, -0.6f}, {s * 0.6f, 2.12f, 0.6f}, {s * 0.6f, 2.45f, 0}); m.at = Xf{};
    }, {{{0, 1, 0}, {0.62f, 1.3f, 0.62f}}});
    l.table = of(l, 1, 260.0f, 25.0f, 1e9f, 2, [](Mesh& m, int f, int) {
        Rng r(5); for (int k = 0; k < 4; ++k) m.of(Wood, kNew * r.range(0.65f, 0.95f)), m.box({-0.95f, 0.72f, -0.38f + 0.19f * static_cast<float>(k)}, {0.95f, 0.77f, -0.20f + 0.19f * static_cast<float>(k)}, true); for (const float x : {-0.78f, 0.78f}) m.beam({x, -0.1f, -0.3f}, {x, 0.72f, 0.25f}, 0.07f, 0.06f), m.beam({x, -0.1f, 0.3f}, {x, 0.72f, -0.25f}, 0.07f, 0.06f); for (const float z : {-0.72f, 0.72f}) { m.box({-0.9f, 0.40f, z - 0.13f}, {0.9f, 0.45f, z + 0.13f}, true); for (const float x : {-0.7f, 0.7f}) m.box({x - 0.04f, -0.1f, z - 0.1f}, {x + 0.04f, 0.4f, z + 0.1f}); }
        if (!f) { m.of(Plain, {0.31f, 0.14f, 0.07f}), m.at = move(0.3f, 0.77f, 0.05f), m.lathe({{0.06f, 0.0f}, {0.10f, 0.08f}, {0.08f, 0.17f}, {0.06f, 0.20f}, {0.075f, 0.23f}}, 10), m.at = Xf{}, m.of(Plain, {0.36f, 0.20f, 0.08f}), m.blob({-0.25f, 0.82f, 0.0f}, {0.14f, 0.065f, 0.12f}, 6, 12), m.of(Embroidery, {0.60f, 0.56f, 0.47f}), m.box({-0.45f, 0.771f, -0.36f}, {0.05f, 0.776f, 0.34f}); }
    }, {{{0, 0.4f, 0}, {0.95f, 0.4f, 0.8f}}});

    l.armWell = of(l, 1, 620.0f, 35.0f, 1e9f, 2, [](Mesh& m, int f, int) {      // it draws the water itself, with two thin arms
        Rng r(3); const int n = f ? 10 : 15;
        if (f) m.of(Masonry, kStone), m.lathe({{1.12f, -0.4f}, {1.10f, 0.85f}, {0.80f, 0.86f}, {0.80f, 0.1f}}, 14);
        else { m.of(Masonry, kStone * 0.5f), m.lathe({{1.05f, -0.4f}, {1.05f, 0.80f}, {0.82f, 0.81f}, {0.82f, 0.1f}}, 24); for (int y = 0; y < 5; ++y) for (int k = 0; k < n; ++k) { const float a = kTau * (static_cast<float>(k) + (y % 2 ? 0.5f : 0.0f)) / static_cast<float>(n); m.at = turnY(a) * move(0, 0.02f + 0.185f * static_cast<float>(y), -0.97f); m.of(Rock, kStone * r.range(0.75f, 1.2f)), m.crate({0, 0, 0}, {r.range(0.36f, 0.42f), 0.17f, r.range(0.27f, 0.34f)}); m.at = Xf{}; } }
        m.of(Plain, {0.01f, 0.015f, 0.02f}), m.lathe({{0.81f, 0.18f}, {0.0f, 0.18f}}, 12);
        m.of(Wood, kOld); for (const float x : {-1.2f, 1.2f}) m.beam({x, -0.4f, 0}, {x, 2.35f, 0}, 0.17f, 0.17f), m.beam({x, 1.75f, 0}, {x, 2.25f, 0.65f}, 0.08f, 0.08f), m.beam({x, 1.75f, 0}, {x, 2.25f, -0.65f}, 0.08f, 0.08f); m.beam({-1.5f, 2.3f, 0}, {1.5f, 2.3f, 0}, 0.13f, 0.15f), m.rod({-1.45f, 1.45f, 0}, {1.2f, 1.45f, 0}, 0.075f, 8);
        gable(m, 1.65f, 2.12f, 1.15f, 0.95f, kGrey * 0.85f);
        m.at = move(-1.45f, 1.45f, 0) * turnZ(kPi * 0.5f), m.of(Wood, kNew * 0.7f), m.lathe({{0.44f, -0.035f}, {0.51f, -0.035f}, {0.51f, 0.035f}, {0.44f, 0.035f}, {0.44f, -0.035f}}, f ? 10 : 20); for (int k = 0; k < 4; ++k) { const float a = kPi * static_cast<float>(k) / 4.0f; m.rod({-0.46f * std::cos(a), 0, -0.46f * std::sin(a)}, {0.46f * std::cos(a), 0, 0.46f * std::sin(a)}, 0.024f, 5, false); } m.at = Xf{};
        for (const float s : {-1.0f, 1.0f}) { const Vec3 a{s * 1.12f, 1.95f, -0.12f}, b{s * 0.55f, 2.02f, -0.45f}, c{s * 0.16f, 1.52f, -0.10f}; m.of(Metal, kSteel), m.tube({a, b}, {0.05f, 0.04f}, 8), m.tube({b, c}, {0.038f, 0.026f}, 8), m.of(Metal, {0.27f, 0.18f, 0.08f}); for (const Vec3 q : {a, b, c}) m.blob(q, {0.065f, 0.065f, 0.065f}, 6, 10); m.of(Metal, kIron), m.rod(a + Vec3{0, 0.06f, 0}, b + Vec3{0, 0.06f, 0}, 0.012f, 4); }
        bucket(m, {0, 1.02f, -0.05f}, 0.95f, f), m.of(Metal, kIron); for (const float s : {-1.0f, 1.0f}) m.rod({s * 0.17f, 1.32f, -0.05f}, {s * 0.12f, 1.5f, -0.08f}, 0.009f, 4);
        bucket(m, {-1.0f, 0.0f, -1.45f}, 1.15f, f), bucket(m, {0.95f, 0.0f, -1.5f}, 1.1f, f);
    }, {{{0, 0.4f, 0}, {1.15f, 0.8f, 1.15f}, 0, true}, {{0, 2.4f, 0}, {1.4f, 0.2f, 0.7f}}});

    l.stall = of(l, 5, 900.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f, int n) {      // a counter, and canvas over it; the buyers come from -z
        Rng r(90u + static_cast<unsigned>(n));
        m.of(Wood, kOld); for (const float x : {-1.55f, 1.55f}) for (const float z : {-0.95f, 0.95f}) m.beam({x, -0.3f, z}, {x, z < 0 ? 2.15f : 2.45f, z}, 0.09f, 0.09f);
        const Vec3 cloths[5] = {kCanvas, {0.46f, 0.37f, 0.25f}, {0.52f, 0.46f, 0.36f}, {0.40f, 0.22f, 0.13f}, {0.33f, 0.36f, 0.33f}};
        std::vector<std::vector<Vec3>> top;
        const int nx = f ? 5 : 15;
        for (int k = 0; k <= 6; ++k) { const float t = static_cast<float>(k) / 6.0f, z = k == 0 ? -1.42f : lerp(-1.40f, 1.25f, (t - 1.0f / 6.0f) / (5.0f / 6.0f)); std::vector<Vec3> p; for (int q = 0; q < nx; ++q) { const float u = static_cast<float>(q) / static_cast<float>(nx - 1), x = lerp(-1.8f, 1.8f, u); p.push_back({x, (k == 0 ? 1.76f + 0.04f * std::cos(x * 14.0f) : n % 2 ? 2.02f + 0.75f * (1.0f - std::abs(t * 2.0f - 1.1f)) : lerp(2.05f, 2.62f, t)) - 0.10f * std::sin(kPi * u) * std::sin(kPi * t), z}); } top.push_back(p); }
        m.of(Cloth, cloths[n]), m.sheet(top, false); m.ao = 0.6f, m.sheet(top, false, true), m.ao = 1.0f; for (Vertex& v : m.v) if (v.mat == Cloth) v.sway = 18;
        m.of(Wood, kNew * 0.75f), m.box({-1.5f, 0.78f, -0.95f}, {1.5f, 0.84f, -0.15f}, true), m.of(Embroidery, {0.58f, 0.53f, 0.43f}), m.box({-1.52f, 0.36f, -0.975f}, {1.52f, 0.85f, -0.955f});
        const Vec3 goods[6] = {{0.44f, 0.05f, 0.03f}, {0.40f, 0.36f, 0.07f}, {0.36f, 0.20f, 0.08f}, {0.48f, 0.19f, 0.03f}, {0.12f, 0.20f, 0.05f}, {0.55f, 0.47f, 0.31f}};
        for (int k = 0; k < 5; ++k) { const float x = -1.2f + 0.6f * static_cast<float>(k); m.at = move(x, 0.84f, -0.55f); m.of(Straw, {0.30f, 0.195f, 0.095f}), m.lathe({{0.18f, 0.0f}, {0.25f, 0.13f}, {0.23f, 0.13f}, {0.0f, 0.08f}}, f ? 7 : 14); m.of(Plain, goods[(k + n) % 6]); if (f) m.blob({0, 0.12f, 0}, {0.2f, 0.09f, 0.2f}, 4, 7); else for (int q = 0; q < 13; ++q) { const float a = r.range(0.0f, kTau), d = 0.17f * std::sqrt(r.unit()), s = (k + n) % 6 == 2 ? 0.085f : 0.055f; m.tint = goods[(k + n) % 6] * r.range(0.8f, 1.2f), m.blob({d * std::cos(a), 0.12f + 0.06f * r.unit(), d * std::sin(a)}, {s, s * 0.85f, s}, 4, 7); } m.at = Xf{}; }
        if (n == 3 && !f) { m.of(Plain, {0.33f, 0.15f, 0.07f}); for (int k = 0; k < 6; ++k) { m.at = move(-1.2f + 0.45f * static_cast<float>(k), 0.0f, -1.35f); m.lathe({{0.10f, 0.0f}, {0.17f, 0.15f}, {0.14f, 0.29f}, {0.10f, 0.33f}, {0.13f, 0.38f}}, 10); m.at = Xf{}; } }
        if (n == 4 && !f) for (int k = 0; k < 5; ++k) m.of(Embroidery, k % 2 ? Vec3{0.60f, 0.56f, 0.47f} : Vec3{0.38f, 0.07f, 0.055f}), m.box({-1.35f + 0.56f * static_cast<float>(k), 1.15f, 0.93f}, {-0.93f + 0.56f * static_cast<float>(k), 2.2f, 0.95f}, true);
    }, {{{0, 0.45f, -0.55f}, {1.5f, 0.45f, 0.42f}}});

    l.duck = of(l, 2, 240.0f, 22.0f, 1e9f, 2, [](Mesh& m, int f, int n) {      // as it swims: the water is at 0
        const int s = f ? 6 : 12; const Vec3 c = n ? Vec3{0.17f, 0.115f, 0.070f} : Vec3{0.29f, 0.27f, 0.245f};
        m.of(Fleece, c), m.tube({{0, 0.05f, -0.17f}, {0, 0.045f, -0.08f}, {0, 0.05f, 0.08f}, {0, 0.12f, 0.24f}}, {0.045f, 0.095f, 0.10f, 0.01f}, s), m.of(Fleece, n ? c : Vec3{0.025f, 0.085f, 0.045f}), m.tube({{0, 0.09f, -0.13f}, {0, 0.18f, -0.17f}, {0, 0.215f, -0.18f}}, {0.045f, 0.030f, 0.036f}, s), m.blob({0, 0.23f, -0.195f}, {0.038f, 0.038f, 0.050f}, 5, s), m.of(Plain, {0.46f, 0.31f, 0.06f}), m.tube({{0, 0.225f, -0.235f}, {0, 0.212f, -0.295f}}, {0.018f, 0.014f}, 6, true, 0.5f);
    });
    l.lilies = of(l, 2, 260.0f, 30.0f, 1e9f, 2, [](Mesh& m, int f, int n) {
        Rng r(70u + static_cast<unsigned>(n));
        for (int k = 0; k < 14; ++k) { const float a = r.range(0.0f, kTau), d = 1.5f * std::sqrt(r.unit()), w = r.range(0.12f, 0.21f), t = r.range(0.0f, kTau); const Vec3 c{d * std::cos(a), 0.012f + 0.003f * static_cast<float>(k % 4), d * std::sin(a)}; m.of(Cloth, Vec3{0.075f, 0.125f, 0.038f} * r.range(0.8f, 1.3f)); const int q = f ? 6 : 14; for (int e = 0; e < q; ++e) { const float b0 = t + (kTau - 0.35f) * static_cast<float>(e) / static_cast<float>(q), b1 = t + (kTau - 0.35f) * static_cast<float>(e + 1) / static_cast<float>(q); m.face(c, c + Vec3{w * std::cos(b1), 0, w * std::sin(b1)}, c + Vec3{w * std::cos(b0), 0, w * std::sin(b0)}); } if (k % 5 == 0 && !f) { for (int e = 0; e < 8; ++e) { const float b = kTau * static_cast<float>(e) / 8.0f; m.of(Cloth, {0.66f, 0.62f, 0.55f}), m.face(c + Vec3{0.02f * std::cos(b + 1.6f), 0.02f, 0.02f * std::sin(b + 1.6f)}, c + Vec3{0.02f * std::cos(b - 1.6f), 0.02f, 0.02f * std::sin(b - 1.6f)}, c + Vec3{0.085f * std::cos(b), 0.075f, 0.085f * std::sin(b)}); } m.of(Plain, {0.6f, 0.4f, 0.06f}), m.blob(c + Vec3{0, 0.045f, 0}, {0.02f, 0.02f, 0.02f}, 4, 6); } }
    });
    l.signpost = of(l, 1, 420.0f, 35.0f, 1e9f, 2, [](Mesh& m, int, int) {
        m.of(Wood, kOld), m.beam({0, -0.5f, 0}, {0, 2.9f, 0}, 0.15f, 0.15f), m.of(Shingle, kGrey), m.lathe({{0.24f, 2.86f}, {0.0f, 3.12f}}, 4, 1, 1, true, kPi / 4);
        for (int k = 0; k < 4; ++k) { m.at = move(0, 2.55f - 0.25f * static_cast<float>(k), 0) * turnY(kPi * 0.5f * static_cast<float>(k)); m.of(Wood, k % 2 ? kNew : kGrey * 1.3f), m.box({-0.022f, -0.09f, -0.95f}, {0.022f, 0.09f, -0.06f}, true), m.quad({0.022f, -0.09f, -0.95f}, {-0.022f, -0.09f, -0.95f}, {-0.022f, 0.0f, -1.12f}, {0.022f, 0.0f, -1.12f}), m.quad({-0.022f, 0.09f, -0.95f}, {0.022f, 0.09f, -0.95f}, {0.022f, 0.0f, -1.12f}, {-0.022f, 0.0f, -1.12f}); m.of(Plain, {0.03f, 0.025f, 0.02f}); for (int q = 0; q < 6; ++q) for (const float x : {-1.0f, 1.0f}) m.box({x * 0.024f - 0.002f, -0.03f - 0.012f * static_cast<float>(q % 3), -0.86f + 0.115f * static_cast<float>(q)}, {x * 0.024f + 0.002f, 0.04f, -0.79f + 0.115f * static_cast<float>(q)}, true); m.at = Xf{}; }
    }, {{{0, 1, 0}, {0.1f, 1.8f, 0.1f}, 0, true}});
    l.rail = of(l, 3, 700.0f, 30.0f, 1e9f, 2, [](Mesh& m, int f, int n) {      // 3 m of poles laid through split posts: round the wheat
        Rng r(140u + static_cast<unsigned>(n)); m.of(Wood, kGrey * 0.9f);
        for (const float z : {-0.075f, 0.075f}) m.tube({{-1.5f, -0.3f, z}, {-1.5f + r.range(-0.03f, 0.03f), r.range(1.15f, 1.32f), z}}, {0.062f, 0.050f}, f ? 4 : 7);
        for (int k = 0; k < 3; ++k) { m.tint = kGrey * r.range(0.7f, 1.1f); const float y = 0.36f + 0.33f * static_cast<float>(k); m.tube({{-1.66f, y + r.range(-0.05f, 0.05f), 0}, {0, y + r.range(-0.05f, 0.03f), r.range(-0.03f, 0.03f)}, {1.66f, y + r.range(-0.05f, 0.05f), 0}}, {0.047f, 0.041f, 0.034f}, f ? 3 : 7); }
    }, {{{0, 0.5f, 0}, {1.5f, 0.75f, 0.09f}}});
    l.solar = of(l, 2, 1100.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f, int n) {      // where the machines stand to fill up: dark panes on a timber frame, two places under them, a bench for whoever waits
        m.of(Masonry, kStone), m.box({-2.7f, -0.5f, -1.5f}, {2.7f, 0.10f, 1.5f}, true);
        m.of(Wood, kOld); for (const float x : {-2.45f, 0.0f, 2.45f}) { m.beam({x, 0, -1.25f}, {x, 2.35f, -1.25f}, 0.15f, 0.15f), m.beam({x, 0, 1.25f}, {x, 3.45f, 1.25f}, 0.15f, 0.15f), m.beam({x, 2.28f, -1.65f}, {x, 3.60f, 1.65f}, 0.11f, 0.14f), m.beam({x, 1.7f, 1.2f}, {x, 2.95f, 0.1f}, 0.08f, 0.08f); }
        m.beam({-2.75f, 2.30f, -1.25f}, {2.75f, 2.30f, -1.25f}, 0.13f, 0.13f), m.beam({-2.75f, 3.42f, 1.25f}, {2.75f, 3.42f, 1.25f}, 0.13f, 0.13f);
        for (int a = 0; a < 4; ++a) for (int b = 0; b < 2; ++b) { const float x0 = -2.72f + 1.37f * static_cast<float>(a), x1 = x0 + 1.32f, t0 = 0.5f * static_cast<float>(b), t1 = t0 + 0.485f; const auto at = [](float x, float t, float up) { return Vec3{x, lerp(2.36f, 3.69f, t) + up, lerp(-1.75f, 1.72f, t)}; };
            m.of(Metal, {0.24f, 0.17f, 0.09f}), m.quad(at(x0, t0, 0.0f), at(x1, t0, 0.0f), at(x1, t1, 0.0f), at(x0, t1, 0.0f)); m.of(Glass, {0.012f, 0.020f, 0.042f}), m.quad(at(x0 + 0.04f, t0 + 0.012f, 0.03f), at(x1 - 0.04f, t0 + 0.012f, 0.03f), at(x1 - 0.04f, t1 - 0.012f, 0.03f), at(x0 + 0.04f, t1 - 0.012f, 0.03f));
            if (!f) { m.of(Metal, {0.10f, 0.11f, 0.13f}); for (int k = 1; k < 5; ++k) { const float x = lerp(x0 + 0.04f, x1 - 0.04f, static_cast<float>(k) / 5.0f); m.quad(at(x - 0.005f, t0 + 0.012f, 0.034f), at(x + 0.005f, t0 + 0.012f, 0.034f), at(x + 0.005f, t1 - 0.012f, 0.034f), at(x - 0.005f, t1 - 0.012f, 0.034f)); } } }
        for (const float x : {-1.25f, 1.25f}) { m.of(Metal, kSteel), m.box({x - 0.28f, 0.1f, 0.95f}, {x + 0.28f, 1.35f, 1.22f}), m.of(Copper, {0.40f, 0.20f, 0.09f}), m.box({x - 0.17f, 0.62f, 0.90f}, {x + 0.17f, 0.80f, 0.955f}), m.box({x - 0.17f, 0.95f, 0.90f}, {x + 0.17f, 1.02f, 0.955f}), m.of(Glow, {0.55f, 0.95f, 0.45f}), m.blob({x, 1.20f, 0.94f}, {0.035f, 0.035f, 0.02f}, 5, 8), m.of(Copper, {0.34f, 0.17f, 0.08f}), m.box({x - 0.6f, 0.10f, -0.9f}, {x + 0.6f, 0.125f, 0.6f}); if (!f) m.of(Cloth, {0.03f, 0.03f, 0.03f}), m.tube({{x + 0.26f, 1.1f, 1.0f}, {x + 0.42f, 0.55f, 0.92f}, {x + 0.33f, 0.16f, 0.7f}}, {0.018f, 0.018f, 0.018f}, 6); }
        m.of(Wood, kNew), m.box({-0.32f, 0.46f, -1.0f}, {0.32f, 0.52f, 0.9f}, true), m.box({-0.25f, 0.1f, -0.85f}, {0.25f, 0.46f, -0.75f}), m.box({-0.25f, 0.1f, 0.65f}, {0.25f, 0.46f, 0.75f});
        if (n) m.of(Metal, kSteel), m.rod({2.45f, 3.4f, 1.25f}, {2.45f, 5.6f, 1.25f}, 0.03f, 6), m.of(Copper, {0.40f, 0.20f, 0.09f}), m.blob({2.45f, 5.6f, 1.25f}, {0.09f, 0.09f, 0.09f}, 6, 10);
    }, {{{0, 0.6f, 1.1f}, {1.6f, 0.9f, 0.2f}}, {{-2.45f, 1, -1.25f}, {0.12f, 1.5f, 0.12f}}, {{2.45f, 1, -1.25f}, {0.12f, 1.5f, 0.12f}}, {{0, -0.2f, 0}, {2.7f, 0.30f, 1.5f}}});
    l.halt = of(l, 2, 900.0f, 40.0f, 1e9f, 2, [](Mesh& m, int f, int n) {      // a roof on six posts by the road, benches round a table, water in a barrel: for whoever is on the way
        m.of(Wood, kOld); for (const float x : {-1.9f, 0.0f, 1.9f}) for (const float z : {-1.25f, 1.25f}) { if (x == 0.0f && z < 0.0f) continue; m.beam({x, -0.4f, z}, {x, 2.25f, z}, 0.14f, 0.14f), m.beam({x, 1.75f, z}, {x + (x > 0 ? -0.5f : 0.5f), 2.22f, z}, 0.07f, 0.08f); }
        for (const float z : {-1.25f, 1.25f}) m.beam({-2.15f, 2.28f, z}, {2.15f, 2.28f, z}, 0.13f, 0.15f);
        for (const float x : {-1.9f, 0.0f, 1.9f}) m.beam({x, 2.3f, 0}, {x, 3.15f, 0}, 0.10f, 0.10f);
        if (n) { m.of(Thatch, {0.30f, 0.235f, 0.135f}); for (const float s : {-1.0f, 1.0f}) { m.quad({-2.45f, 2.13f, s * 1.75f}, {2.45f, 2.13f, s * 1.75f}, {2.45f, 3.45f, 0}, {-2.45f, 3.45f, 0}), m.quad({-2.45f, 1.93f, s * 1.72f}, {2.45f, 1.93f, s * 1.72f}, {2.45f, 2.13f, s * 1.75f}, {-2.45f, 2.13f, s * 1.75f}), m.ao = 0.5f, m.quad({-2.45f, 1.93f, s * 1.72f}, {2.45f, 1.93f, s * 1.72f}, {2.45f, 3.22f, 0}, {-2.45f, 3.22f, 0}), m.ao = 1.0f; } }
        else gable(m, 2.4f, 2.18f, 1.75f, 1.05f, kGrey * 0.9f);
        Rng r(9); for (int k = 0; k < 7; ++k) m.of(Wood, kGrey * r.range(0.8f, 1.2f)), m.box({-1.85f + 0.53f * static_cast<float>(k), 0.15f, 1.27f}, {-1.36f + 0.53f * static_cast<float>(k), 1.25f, 1.31f}, true);
        m.of(Wood, kNew), m.box({-1.7f, 0.42f, 0.80f}, {1.7f, 0.47f, 1.2f}, true); for (const float x : {-1.4f, 0.0f, 1.4f}) m.box({x - 0.05f, -0.2f, 0.86f}, {x + 0.05f, 0.42f, 1.14f});
        m.box({-0.95f, 0.70f, -0.25f}, {0.95f, 0.76f, 0.45f}, true); for (const float x : {-0.75f, 0.75f}) m.box({x - 0.05f, -0.2f, -0.15f}, {x + 0.05f, 0.70f, 0.35f});
        m.box({-0.95f, 0.42f, -0.85f}, {0.95f, 0.47f, -0.52f}, true); for (const float x : {-0.75f, 0.75f}) m.box({x - 0.05f, -0.2f, -0.80f}, {x + 0.05f, 0.42f, -0.57f});
        if (!f) { bucket(m, {1.55f, 0.0f, -0.6f}, 1.35f, 0), m.of(Plain, {0.31f, 0.14f, 0.07f}), m.at = move(0.35f, 0.76f, 0.1f), m.lathe({{0.06f, 0.0f}, {0.11f, 0.09f}, {0.08f, 0.18f}, {0.06f, 0.21f}, {0.08f, 0.24f}}, 10), m.at = Xf{}, m.of(Embroidery, {0.60f, 0.56f, 0.47f}), m.box({-0.55f, 0.762f, -0.2f}, {-0.05f, 0.767f, 0.4f}); }
    }, {{{0, 0.6f, 1.2f}, {1.9f, 0.8f, 0.15f}}, {{0, 0.38f, 0.1f}, {0.95f, 0.38f, 0.35f}}, {{-1.9f, 1, -1.25f}, {0.12f, 1.4f, 0.12f}}, {{1.9f, 1, -1.25f}, {0.12f, 1.4f, 0.12f}}});
    l.storehouse = of(l, 1, 1500.0f, 50.0f, 1e9f, 2, [](Mesh& m, int f, int) {      // a small komora on four stones, with a porch
        Rng r(12); m.of(Rock, kStone); for (const float x : {-1.5f, 1.5f}) for (const float z : {-1.1f, 1.6f}) m.blob({x, 0.05f, z}, {0.36f, 0.42f, 0.36f}, 6, 9);
        for (int k = 0; k < 9; ++k) { const float y = 0.42f + 0.23f * static_cast<float>(k); m.of(Wood, kGrey * r.range(0.8f, 1.15f)); for (const float z : {-1.2f, 1.75f}) m.beam({-1.95f, y, z}, {1.95f, y, z}, 0.2f, 0.225f); for (const float x : {-1.7f, 1.7f}) m.beam({x, y + 0.02f, -1.45f}, {x, y + 0.02f, 2.0f}, 0.2f, 0.225f); }
        m.of(Wood, kOld), m.box({-1.9f, 0.32f, -2.2f}, {1.9f, 0.42f, 1.9f}, true); for (const float x : {-1.75f, 1.75f}) m.beam({x, 0.4f, -2.1f}, {x, 2.4f, -2.1f}, 0.13f, 0.13f); m.of(Wood, {0.12f, 0.17f, 0.17f}), m.box({-0.5f, 0.45f, -1.36f}, {0.5f, 2.15f, -1.29f}), m.of(Metal, kIron), m.box({0.25f, 1.2f, -1.40f}, {0.38f, 1.35f, -1.35f});
        m.of(Thatch, {0.30f, 0.235f, 0.135f}); const float z0 = -2.65f, z1 = 2.4f, zm = 0.0f; m.quad({-2.4f, 2.25f, z0}, {2.4f, 2.25f, z0}, {2.0f, 4.0f, zm}, {-2.0f, 4.0f, zm}), m.quad({2.4f, 2.25f, z1}, {-2.4f, 2.25f, z1}, {-2.0f, 4.0f, zm}, {2.0f, 4.0f, zm}), m.face({2.4f, 2.25f, z0}, {2.4f, 2.25f, z1}, {2.0f, 4.0f, zm}), m.face({-2.4f, 2.25f, z1}, {-2.4f, 2.25f, z0}, {-2.0f, 4.0f, zm});
        m.ao = 0.45f, m.quad({-2.4f, 2.05f, z0}, {2.4f, 2.05f, z0}, {2.4f, 2.05f, z1}, {-2.4f, 2.05f, z1}), m.ao = 1.0f; for (const float s : {-1.0f, 1.0f}) m.quad({s * 2.4f, 2.05f, z0}, {s * 2.4f, 2.05f, z1}, {s * 2.4f, 2.25f, z1}, {s * 2.4f, 2.25f, z0}); for (const float z : {z0, z1}) m.quad({-2.4f, 2.05f, z}, {2.4f, 2.05f, z}, {2.4f, 2.25f, z}, {-2.4f, 2.25f, z}); (void)f;
    }, {{{0, 1.3f, 0.3f}, {1.9f, 1.2f, 1.6f}}, {{0, 0.2f, -1.8f}, {1.9f, 0.22f, 0.5f}}});
    l.woodBridge = several(l, 1, [](int) {      // as the stone one: from z = -1 to 1, stretched; of beams on piles, with a hand rail
        Model o;
        for (int f = 0; f < 2; ++f) {
            Mesh& m = o.lod[f]; Rng r(17);
            const auto deck = [](float z) { return 1.25f * (1.0f - z * z) + 0.04f; };
            const int n = f ? 12 : 72;
            for (int k = 0; k < n; ++k) { const float a = -1.0f + 2.0f * static_cast<float>(k) / static_cast<float>(n), b = a + 2.0f / static_cast<float>(n) * (f ? 1.0f : 0.94f), h = f ? 0.0f : r.range(-0.012f, 0.012f), w = r.range(1.98f, 2.12f); m.of(Wood, kGrey * r.range(0.75f, 1.2f)); m.quad({-w, deck(a) + h, a}, {w, deck(a) + h, a}, {w, deck(b) + h, b}, {-w, deck(b) + h, b}), m.quad({-w, deck(a) + h - 0.08f, a}, {-w, deck(a) + h, a}, {-w, deck(b) + h, b}, {-w, deck(b) + h - 0.08f, b}), m.quad({w, deck(a) + h, a}, {w, deck(a) + h - 0.08f, a}, {w, deck(b) + h - 0.08f, b}, {w, deck(b) + h, b}); }
            for (const float x : {-1.6f, 1.6f}) for (int k = 0; k < 8; ++k) { const float a = -1.0f + 0.25f * static_cast<float>(k); m.of(Wood, kOld), m.quad({x - 0.12f, deck(a) - 0.40f, a}, {x - 0.12f, deck(a) - 0.06f, a}, {x - 0.12f, deck(a + 0.25f) - 0.06f, a + 0.25f}, {x - 0.12f, deck(a + 0.25f) - 0.40f, a + 0.25f}), m.quad({x + 0.12f, deck(a) - 0.06f, a}, {x + 0.12f, deck(a) - 0.40f, a}, {x + 0.12f, deck(a + 0.25f) - 0.40f, a + 0.25f}, {x + 0.12f, deck(a + 0.25f) - 0.06f, a + 0.25f}); }
            const float wide = 0.010f;                                       // (z is stretched some thirteen times)
            for (const float s : {-1.0f, 1.0f}) {
                for (int k = 0; k <= 10; ++k) { const float z = -0.96f + 0.192f * static_cast<float>(k); m.of(Wood, kOld * 1.1f), m.box({s * 2.0f - 0.07f, deck(z) - 0.2f, z - wide * 0.6f}, {s * 2.0f + 0.07f, deck(z) + 1.05f, z + wide * 0.6f}); if (k < 10) for (const float h : {0.55f, 1.0f}) { const float e = z + 0.192f; for (const float q : {-1.0f, 1.0f}) m.quad({s * 2.0f + q * 0.045f, deck(z) + h - 0.05f, z}, {s * 2.0f + q * 0.045f, deck(e) + h - 0.05f, e}, {s * 2.0f + q * 0.045f, deck(e) + h + 0.05f, e}, {s * 2.0f + q * 0.045f, deck(z) + h + 0.05f, z}); m.quad({s * 2.0f - 0.045f, deck(z) + h + 0.05f, z}, {s * 2.0f + 0.045f, deck(z) + h + 0.05f, z}, {s * 2.0f + 0.045f, deck(e) + h + 0.05f, e}, {s * 2.0f - 0.045f, deck(e) + h + 0.05f, e}); } }
                for (const float z : {-0.62f, -0.22f, 0.22f, 0.62f}) m.of(Wood, kOld * 0.8f), m.box({s * 1.55f - 0.15f, -4.2f, z - wide}, {s * 1.55f + 0.15f, deck(z) - 0.1f, z + wide});
            }
            for (const float z : {-0.62f, -0.22f, 0.22f, 0.62f}) m.box({-1.9f, deck(z) - 0.62f, z - wide}, {1.9f, deck(z) - 0.38f, z + wide}, true);
        }
        o.see = 2600.0f, o.reach[0] = 60.0f, o.reach[1] = 1e9f;
        return o;
    });
}

}  // namespace lany
