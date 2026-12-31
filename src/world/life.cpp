// People, their machines on legs, and animals: in parts, each about the joint it turns on. All look along -z; right is +x.
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

const Vec3 kSkin{0.420f, 0.255f, 0.170f}, kLinen{0.600f, 0.560f, 0.475f}, kRed{0.330f, 0.035f, 0.030f}, kBoot{0.055f, 0.040f, 0.030f};
const Vec3 kIvory{0.44f, 0.395f, 0.310f}, kBrass{0.290f, 0.190f, 0.080f}, kDark{0.060f, 0.057f, 0.055f}, kRust{0.235f, 0.115f, 0.055f};

int part(Library& l, float see, const std::function<void(Mesh&, int)>& make) {
    Model o;
    for (int f = 0; f < 2; ++f) make(o.lod[f], f);
    o.see = see, o.reach[0] = 26.0f, o.reach[1] = 1e9f;
    return keep(l, std::move(o));
}

struct Ring { float y, x, z, at = 0.0f; };
// Those who carry and dig: worn plates of ivory over dark joints, a lamp for a face. A head taller than a man.
Folk handOf(Library& l, int n) {
    Folk p;
    const Vec3 skin = n == 0 ? kIvory : n == 1 ? Vec3{0.235f, 0.225f, 0.200f} : Vec3{0.30f, 0.20f, 0.11f}, trim = n == 1 ? kRust : kBrass;
    p.body = part(l, 900.0f, [=](Mesh& m, int f) {
        const int s = f ? 10 : 26;
        m.of(Metal, kDark), m.tube({{0, -0.08f, 0}, {0, 0.16f, 0}}, {0.10f, 0.085f}, f ? 7 : 14), m.of(Metal, trim), m.blob({0, -0.05f, 0}, {0.19f, 0.10f, 0.13f}, f ? 5 : 9, s);
        std::vector<std::vector<Vec3>> rows;
        for (const Ring& q : std::vector<Ring>{{0.10f, 0.02f, 0.02f}, {0.105f, 0.15f, 0.12f}, {0.16f, 0.205f, 0.165f}, {0.34f, 0.265f, 0.195f, 0.02f}, {0.48f, 0.27f, 0.185f, 0.01f}, {0.56f, 0.215f, 0.14f}, {0.585f, 0.12f, 0.09f}, {0.59f, 0.02f, 0.02f}}) { std::vector<Vec3> r; for (int k = 0; k < s; ++k) { const float a = kTau * static_cast<float>(k) / static_cast<float>(s), c = std::cos(a), sn = std::sin(a); r.push_back({q.x * sign(c) * std::pow(std::abs(c), 0.55f), q.y, q.z * sign(sn) * std::pow(std::abs(sn), 0.55f) - q.at}); } rows.push_back(r); }
        m.of(Metal, skin), m.sheet(rows, true, true);
        m.of(Metal, trim), m.box({-0.13f, 0.24f, -0.235f}, {0.13f, 0.44f, -0.17f}, true), m.of(Metal, kDark), m.box({-0.10f, 0.27f, -0.242f}, {0.10f, 0.36f, -0.23f}, true), m.of(Glow, {0.95f, 0.60f, 0.24f}), m.box({-0.085f, 0.395f, -0.241f}, {-0.02f, 0.415f, -0.232f}, true);
        m.of(Metal, skin * 0.8f), m.box({-0.17f, 0.20f, 0.16f}, {0.17f, 0.50f, 0.27f}, true); if (!f) { m.of(Metal, kDark); for (int k = 0; k < 5; ++k) m.box({-0.13f, 0.24f + 0.05f * static_cast<float>(k), 0.268f}, {0.13f, 0.262f + 0.05f * static_cast<float>(k), 0.276f}, true); m.rod({0.13f, 0.5f, 0.2f}, {0.13f, 0.86f, 0.22f}, 0.006f, 4); }
    });
    p.head = part(l, 900.0f, [=](Mesh& m, int f) {
        m.of(Metal, kDark), m.tube({{0, -0.06f, 0}, {0, 0.08f, 0}}, {0.05f, 0.05f}, f ? 6 : 10), m.of(Metal, skin);
        if (n == 1) m.blob({0, 0.18f, 0}, {0.12f, 0.13f, 0.135f}, f ? 5 : 11, f ? 9 : 20); else m.box({-0.115f, 0.06f, -0.12f}, {0.115f, 0.27f, 0.12f}, true), m.of(Metal, skin * 1.1f), m.box({-0.09f, 0.27f, -0.09f}, {0.09f, 0.295f, 0.09f}), m.of(Metal, trim), m.box({-0.13f, 0.10f, -0.05f}, {0.13f, 0.21f, 0.05f}, true);
        m.of(Metal, kDark), m.box({-0.092f, 0.135f, -0.137f}, {0.092f, 0.215f, -0.115f}, true), m.of(Glow, {1.0f, 0.66f, 0.28f}); for (const float x : {-0.045f, 0.045f}) m.blob({x, 0.175f, -0.138f}, {0.017f, 0.017f, 0.008f}, 4, 9);
    });
    const auto bone = [&](float len, float w, Vec3 c, bool hand, bool foot) {
        return part(l, 700.0f, [=](Mesh& m, int f) {
            const int s = f ? 7 : 14;
            m.of(Metal, trim), m.blob({0, 0, 0}, {w * 1.05f, w * 1.05f, w * 1.05f}, f ? 4 : 8, s), m.of(Metal, kDark), m.rod({0, 0, 0}, {0, -len, 0}, w * 0.5f, s);
            m.of(Metal, c), m.tube({{0, -0.12f * len, 0}, {0, -0.2f * len, 0}, {0, -0.55f * len, 0}, {0, -0.86f * len, 0}}, {w * 0.72f, w * 1.06f, w * 0.98f, w * 0.70f}, s);
            if (hand) for (int k = 0; k < 3; ++k) m.of(Metal, kDark), m.tube({{0, -len, -0.03f + 0.03f * static_cast<float>(k)}, {-0.012f, -len - 0.07f, -0.036f + 0.036f * static_cast<float>(k)}, {-0.035f, -len - 0.12f, -0.03f + 0.03f * static_cast<float>(k)}}, {0.017f, 0.014f, 0.011f}, 5);
            if (foot) m.of(Metal, c * 0.8f), m.box({-0.075f, -len - 0.05f, -0.19f}, {0.075f, -len + 0.025f, 0.10f}, true);
        });
    };
    p.arm = bone(0.31f, 0.060f, skin, false, false), p.fore = bone(0.30f, 0.052f, skin * 0.92f, true, false), p.thigh = bone(0.44f, 0.078f, skin, false, false), p.shin = bone(0.43f, 0.066f, skin * 0.92f, false, true);
    p.shoulder = 0.50f, p.wide = 0.33f, p.neck = 0.60f, p.hip = 0.92f, p.hipWide = 0.13f;
    return p;
}

int wing(Library& l, float see, float len, float w0, float w1, Vec3 c, Vec3 tip, bool fingers) {   // along +x from its joint, flat
    return part(l, see, [=](Mesh& m, int f) {
        const int n = f ? 5 : 12;
        std::vector<std::vector<Vec3>> up, under;
        for (int k = 0; k < 4; ++k) { std::vector<Vec3> a; const float v = static_cast<float>(k) / 3.0f; for (int q = 0; q <= n; ++q) { const float t = static_cast<float>(q) / static_cast<float>(n), w = lerp(w0, w1, t) * (fingers ? 1.0f - 0.75f * smoothstep(0.75f, 1.0f, t) : 1.0f); a.push_back({len * t, 0.03f * (1.0f - v) * (1.0f - t) + 0.02f * std::sin(kPi * v), -0.28f * w0 + w * v + 0.35f * w0 * t * (fingers ? t : 0.0f) + (f || k < 3 ? 0.0f : 0.02f * std::sin(static_cast<float>(q) * 2.6f))}); } up.push_back(a); }
        m.of(Cloth, c), m.sheet(up, false, true);
        for (Vertex& v : m.v) if (v.at.x > len * (fingers ? 0.55f : 1.1f)) { const float k = 255.0f; v.tint[0] = static_cast<std::uint8_t>(k * std::sqrt(tip.x)), v.tint[1] = static_cast<std::uint8_t>(k * std::sqrt(tip.y)), v.tint[2] = static_cast<std::uint8_t>(k * std::sqrt(tip.z)); }
    });
}

}  // namespace

void makeLife(Library& l) {
    makePeople(l), makeProps(l);
    for (int k = 0; k < 3; ++k) l.hands.push_back(handOf(l, k));
    const Vec3 ash{0.225f, 0.160f, 0.095f};
    // What is held: the hand is at 0, and the thing goes down (-y) from it.
    l.walkerCane = part(l, 400.0f, [=](Mesh& m, int f) { m.of(Wood, ash * 0.8f), m.tube({{0, 0.05f, 0}, {0.004f, -0.4f, 0}, {0, -0.93f, 0}}, {0.016f, 0.014f, 0.011f}, f ? 5 : 9), m.blob({0, 0.055f, 0}, {0.024f, 0.020f, 0.024f}, 5, 8); });
    l.hoe = part(l, 260.0f, [=](Mesh& m, int) { m.of(Wood, ash), m.rod({0, 0.55f, 0}, {0, -0.95f, 0}, 0.015f, 6), m.of(Metal, kDark * 2.0f), m.box({-0.09f, -0.97f, -0.16f}, {0.09f, -0.955f, 0.0f}, true); });
    l.rake = part(l, 260.0f, [=](Mesh& m, int) { m.of(Wood, ash), m.rod({0, 0.6f, 0}, {0, -1.0f, 0}, 0.015f, 6), m.beam({-0.32f, -1.0f, 0}, {0.32f, -1.0f, 0}, 0.03f, 0.03f); for (int k = 0; k < 9; ++k) m.rod({-0.3f + 0.075f * static_cast<float>(k), -1.0f, 0}, {-0.3f + 0.075f * static_cast<float>(k), -1.09f, -0.02f}, 0.007f, 4); });
    l.rod = part(l, 260.0f, [=](Mesh& m, int) { m.of(Wood, ash), m.tube({{0, 0.3f, 0}, {0, -1.4f, 0}, {0, -2.9f, 0.05f}}, {0.014f, 0.010f, 0.004f}, 5), m.of(Cloth, {0.5f, 0.5f, 0.48f}), m.rod({0, -2.9f, 0.05f}, {0, -3.0f, 1.8f}, 0.0025f, 3, false); });
    l.hammer = part(l, 200.0f, [=](Mesh& m, int) { m.of(Wood, ash), m.rod({0, 0.08f, 0}, {0, -0.28f, 0}, 0.014f, 6), m.of(Metal, kDark * 1.8f), m.crate({0, -0.29f, 0}, {0.055f, 0.055f, 0.15f}); });
    l.sheaf = part(l, 420.0f, [=](Mesh& m, int f) { m.of(Straw, {0.405f, 0.295f, 0.120f}), m.lathe({{0.24f, 0.0f}, {0.13f, 0.42f}, {0.12f, 0.52f}, {0.22f, 0.9f}, {0.27f, 1.08f}, {0.0f, 1.0f}}, f ? 8 : 18), m.of(Cloth, {0.30f, 0.21f, 0.09f}), m.lathe({{0.138f, 0.40f}, {0.142f, 0.46f}, {0.134f, 0.50f}}, f ? 8 : 18); });
    l.bucket = part(l, 260.0f, [=](Mesh& m, int f) { m.of(Wood, {0.29f, 0.19f, 0.105f}), m.at = move(0, -0.42f, 0), m.lathe({{0.0f, 0.0f}, {0.105f, 0.0f}, {0.14f, 0.25f}, {0.125f, 0.25f}, {0.12f, 0.20f}, {0.0f, 0.20f}}, f ? 7 : 14), m.of(Metal, kDark), m.lathe({{0.112f, 0.04f}, {0.116f, 0.07f}}, 14), m.at = Xf{}; for (const float x : {-1.0f, 1.0f}) m.rod({x * 0.135f, -0.18f, 0}, {0, 0.0f, 0}, 0.006f, 4); });
    l.basketHeld = part(l, 260.0f, [=](Mesh& m, int f) { m.at = move(0, -0.36f, 0), m.of(Straw, {0.30f, 0.195f, 0.095f}), m.lathe({{0.0f, 0.0f}, {0.15f, 0.0f}, {0.20f, 0.19f}, {0.18f, 0.19f}, {0.0f, 0.14f}}, f ? 8 : 16), m.of(Plain, {0.42f, 0.055f, 0.025f}); for (int k = 0; k < 7; ++k) m.blob({0.11f * std::cos(static_cast<float>(k) * 2.4f) * (k ? 1.0f : 0.0f), 0.17f, 0.11f * std::sin(static_cast<float>(k) * 2.4f) * (k ? 1.0f : 0.0f)}, {0.045f, 0.042f, 0.045f}, 4, 7); m.at = Xf{}, m.of(Straw, {0.30f, 0.195f, 0.095f}); std::vector<Vec3> h; std::vector<float> w; for (int k = 0; k <= 8; ++k) { const float a = kPi * static_cast<float>(k) / 8.0f; h.push_back({0.185f * std::cos(a), -0.19f + 0.19f * std::sin(a), 0}), w.push_back(0.011f); } m.tube(h, w, 5, false); });

    // The walker's companion: a drum on four legs, a box of instruments, an aerial.
    l.dogBody = part(l, 900.0f, [=](Mesh& m, int f) {
        const int s = f ? 12 : 28;
        const Vec3 paint{0.215f, 0.120f, 0.060f}, steel{0.100f, 0.098f, 0.095f};
        const Xf was = m.at;
        for (const float z : {-1.0f, 1.0f}) {      // the great glass before and behind
            m.at = move(0, 0.10f, z * 0.02f) * turnX(z * kPi * 0.5f);
            m.of(Metal, steel), m.lathe({{0.215f, 0.0f}, {0.222f, 0.15f}, {0.205f, 0.185f}, {0.165f, 0.20f}, {0.160f, 0.18f}}, s), m.of(Metal, paint), m.lathe({{0.2235f, 0.045f}, {0.2255f, 0.11f}}, s), m.of(Metal, kBrass), m.lathe({{0.168f, 0.198f}, {0.158f, 0.212f}, {0.148f, 0.198f}}, s), m.of(Drink, {0.5f, 0.5f, 0.5f}), m.lathe({{0.152f, 0.185f}, {0.135f, 0.197f}, {0.09f, 0.209f}, {0.045f, 0.215f}, {0.0f, 0.217f}}, s);
            if (!f) { m.of(Metal, steel * 1.7f); for (int k = 0; k < 10; ++k) { const float a = kTau * static_cast<float>(k) / 10.0f; m.blob({0.187f * std::cos(a), 0.193f, 0.187f * std::sin(a)}, {0.010f, 0.008f, 0.010f}, 3, 6); } }
            m.at = was;
        }
        for (const float x : {-1.0f, 1.0f}) {      // and a great round glass on either side: one sees what it carries
            m.at = move(x * 0.17f, 0.115f, 0) * turnZ(-x * kPi * 0.5f);
            m.of(Metal, steel * 0.9f), m.lathe({{0.178f, 0.0f}, {0.180f, 0.062f}, {0.172f, 0.070f}, {0.160f, 0.066f}}, s), m.of(Metal, kBrass), m.lathe({{0.166f, 0.066f}, {0.161f, 0.076f}, {0.154f, 0.066f}}, s);
            m.of(Drink, {0.5f, 0.5f, 0.5f}), m.lathe({{0.157f, 0.060f}, {0.150f, 0.084f}, {0.130f, 0.106f}, {0.098f, 0.124f}, {0.055f, 0.136f}, {0.0f, 0.140f}}, s);
            if (!f) { m.of(Metal, steel * 1.7f); for (int k = 0; k < 10; ++k) { const float a = kTau * (static_cast<float>(k) + 0.5f) / 10.0f; m.blob({0.171f * std::cos(a), 0.069f, 0.171f * std::sin(a)}, {0.008f, 0.006f, 0.008f}, 3, 6); } }
            m.at = was;
        }
        m.of(Metal, paint), m.box({-0.19f, 0.30f, -0.16f}, {0.19f, 0.485f, 0.16f}, true), m.of(Metal, steel), m.box({-0.205f, 0.48f, -0.175f}, {0.205f, 0.515f, 0.175f}, true), m.box({-0.165f, 0.515f, -0.13f}, {0.165f, 0.535f, 0.13f});
        for (const float z : {-1.0f, 1.0f}) { m.of(Metal, kDark * 0.6f), m.box({-0.10f, 0.345f, std::min(z * 0.160f, z * 0.168f)}, {0.10f, 0.445f, std::max(z * 0.160f, z * 0.168f)}, true); if (!f) { m.of(Glow, {0.80f, 0.74f, 0.60f}); for (const float x : {-0.065f, -0.035f, 0.015f}) m.box({x, 0.375f, std::min(z * 0.168f, z * 0.171f)}, {x + 0.018f, 0.42f, std::max(z * 0.168f, z * 0.171f)}, true); } }
        m.of(Metal, kDark), m.tube({{0.14f, 0.53f, 0.10f}, {0.14f, 0.60f, 0.10f}, {0.14f, 1.02f, 0.10f}}, {0.017f, 0.007f, 0.005f}, 6), m.blob({0.14f, 1.03f, 0.10f}, {0.011f, 0.03f, 0.011f}, 5, 7);
        // a rolled blanket on the lid, strapped: the glass is left free
        m.of(Cloth, {0.20f, 0.165f, 0.115f}), m.tube({{-0.175f, 0.587f, -0.03f}, {-0.165f, 0.587f, -0.03f}, {0.085f, 0.587f, -0.03f}, {0.095f, 0.587f, -0.03f}}, {0.044f, 0.054f, 0.054f, 0.044f}, f ? 8 : 16);
        m.of(Metal, {0.085f, 0.050f, 0.028f}); for (const float x : {-0.115f, 0.035f}) m.tube({{x - 0.011f, 0.587f, -0.03f}, {x + 0.011f, 0.587f, -0.03f}}, {0.0565f, 0.0565f}, f ? 8 : 16, false);
        m.of(Metal, kDark), m.box({-0.15f, -0.17f, -0.19f}, {0.15f, -0.07f, 0.19f}, true);
        m.of(Metal, steel * 0.8f), m.rod({-0.235f, -0.13f, -0.23f}, {0.235f, -0.13f, -0.23f}, 0.030f, f ? 6 : 12), m.rod({-0.12f, -0.13f, 0.23f}, {0.12f, -0.13f, 0.23f}, 0.030f, f ? 6 : 12), m.box({-0.05f, -0.155f, -0.23f}, {0.05f, -0.10f, 0.23f}, true), m.of(Metal, kDark);
        for (const float x : {-1.0f, 1.0f}) for (const float z : {-0.23f, 0.23f}) m.blob({x * (z < 0.0f ? 0.235f : 0.115f), -0.13f, z}, {0.052f, 0.058f, 0.058f}, f ? 5 : 8, f ? 8 : 12);
    });
    l.dogThigh = part(l, 500.0f, [=](Mesh& m, int f) { const Vec3 steel{0.100f, 0.098f, 0.095f}; m.of(Metal, steel), m.tube({{0, 0, 0}, {0, -0.10f, 0}, {0, -0.235f, 0}}, {0.040f, 0.036f, 0.028f}, f ? 6 : 11), m.of(Metal, {0.215f, 0.120f, 0.060f}), m.box({-0.026f, -0.19f, -0.048f}, {0.026f, -0.05f, -0.022f}, true), m.of(Metal, kDark), m.blob({0, -0.24f, 0}, {0.045f, 0.045f, 0.045f}, f ? 4 : 8, f ? 7 : 12), m.of(Metal, kBrass), m.rod({-0.05f, -0.24f, 0}, {0.05f, -0.24f, 0}, 0.018f, 8); });
    l.dogShin = part(l, 500.0f, [=](Mesh& m, int f) { const Vec3 steel{0.100f, 0.098f, 0.095f}; m.of(Metal, steel * 0.8f), m.tube({{0, 0, 0}, {0, -0.10f, 0}, {0, -0.255f, 0}}, {0.026f, 0.030f, 0.020f}, f ? 6 : 10), m.rod({0, -0.03f, 0.028f}, {0, -0.20f, 0.022f}, 0.009f, 5), m.of(Metal, kDark), m.blob({0, -0.275f, -0.012f}, {0.050f, 0.032f, 0.066f}, f ? 4 : 7, f ? 7 : 12), m.box({-0.045f, -0.305f, -0.075f}, {0.045f, -0.285f, 0.045f}, true); });
    l.carrierBody = part(l, 400.0f, [=](Mesh& m, int f) {      // it carries a basket through the village
        const int s = f ? 10 : 22;
        m.of(Metal, kIvory), m.lathe({{0.0f, -0.10f}, {0.17f, -0.09f}, {0.23f, 0.03f}, {0.21f, 0.15f}, {0.0f, 0.17f}}, s), m.of(Metal, kRust), m.lathe({{0.231f, 0.01f}, {0.236f, 0.04f}, {0.229f, 0.06f}}, s), m.of(Metal, kIvory), m.blob({0, 0.17f, -0.23f}, {0.085f, 0.08f, 0.085f}, f ? 5 : 9, s), m.of(Glow, {0.95f, 0.62f, 0.26f}), m.blob({0, 0.18f, -0.312f}, {0.022f, 0.022f, 0.010f}, 4, 8);
        m.at = move(0, 0.30f, 0.05f), m.of(Straw, {0.30f, 0.195f, 0.095f}), m.lathe({{0.0f, -0.13f}, {0.17f, -0.14f}, {0.235f, 0.0f}, {0.245f, 0.13f}, {0.225f, 0.13f}, {0.0f, 0.06f}}, s);
        Rng r(4); for (int k = 0; k < (f ? 5 : 14); ++k) { const float a = r.range(0.0f, kTau), d = 0.17f * std::sqrt(r.unit()); m.of(Plain, k % 3 ? Vec3{0.34f, 0.30f, 0.07f} : Vec3{0.42f, 0.055f, 0.025f}), m.blob({d * std::cos(a), 0.11f + 0.05f * r.unit(), d * std::sin(a)}, {0.05f, 0.047f, 0.05f}, 4, 7); } m.at = Xf{};
        m.of(Metal, kDark), m.rod({-0.21f, -0.08f, -0.20f}, {0.21f, -0.08f, -0.20f}, 0.024f, 6), m.rod({-0.10f, -0.08f, 0.20f}, {0.10f, -0.08f, 0.20f}, 0.024f, 6);
        for (const float x : {-1.0f, 1.0f}) for (const float z : {-0.20f, 0.20f}) m.blob({x * (z < 0.0f ? 0.21f : 0.095f), -0.08f, z}, {0.045f, 0.045f, 0.045f}, 5, 8);
    });
    // Beasts.
    const auto beast = [&](float see, float a, const std::function<void(Mesh&, int)>& make, int many = 1) { return several(l, many, [&](int) { Model o; for (int f = 0; f < 2; ++f) make(o.lod[f], f); o.see = see, o.reach[0] = a, o.reach[1] = 1e9f; return o; }); };
    l.sheep = beast(900.0f, 40.0f, [&](Mesh& m, int f) {
        const Vec3 wool{0.440f, 0.400f, 0.320f}, face{0.110f, 0.085f, 0.065f};
        m.of(Fleece, wool), m.blob({0, 0.60f, 0.04f}, {0.25f, 0.255f, 0.46f}, f ? 6 : 16, f ? 9 : 26, [](Vec3 d) { return 1.0f + 0.035f * std::sin(d.x * 19.0f) * std::sin(d.y * 21.0f) * std::sin(d.z * 17.0f); });
        m.blob({0, 0.80f, -0.42f}, {0.12f, 0.13f, 0.12f}, 6, 10), m.of(Skin, face), m.blob({0, 0.77f, -0.58f}, {0.062f, 0.075f, 0.13f}, f ? 5 : 9, f ? 7 : 12); for (const float x : {-1.0f, 1.0f}) { m.blob({x * 0.115f, 0.82f, -0.48f}, {0.065f, 0.018f, 0.028f}, 4, 7); for (const float z : {-0.24f, 0.30f}) m.tube({{x * 0.12f, 0.45f, z}, {x * 0.12f, 0.22f, z + 0.01f}, {x * 0.12f, -0.02f, z}}, {0.050f, 0.030f, 0.026f}, 6); }
    }, 1);
    l.wader = beast(900.0f, 45.0f, [&](Mesh& m, int f) {   // as tall as a child, white and grey, a crown of gold quills
        const int s = f ? 7 : 16;
        m.of(Fleece, {0.54f, 0.52f, 0.46f}), m.tube({{0, 0.86f, -0.24f}, {0, 0.84f, -0.08f}, {0, 0.82f, 0.14f}, {0, 0.76f, 0.42f}}, {0.08f, 0.155f, 0.140f, 0.02f}, s), m.tube({{0, 0.90f, -0.18f}, {0, 1.08f, -0.29f}, {0, 1.27f, -0.25f}, {0, 1.38f, -0.28f}}, {0.085f, 0.046f, 0.036f, 0.032f}, s), m.blob({0, 1.40f, -0.30f}, {0.042f, 0.044f, 0.062f}, 6, s);
        m.of(Fleece, {0.115f, 0.115f, 0.125f}); for (const float x : {-1.0f, 1.0f}) m.tube({{x * 0.11f, 0.92f, -0.12f}, {x * 0.135f, 0.86f, 0.10f}, {x * 0.05f, 0.72f, 0.50f}}, {0.05f, 0.085f, 0.008f}, 7, true, 0.45f);
        m.of(Plain, {0.40f, 0.115f, 0.045f}), m.tube({{0, 1.395f, -0.35f}, {0, 1.36f, -0.50f}, {0, 1.29f, -0.61f}}, {0.018f, 0.011f, 0.003f}, 6); for (const float x : {-0.05f, 0.05f}) m.rod({x, 0.74f, 0.0f}, {x, 0.37f, 0.03f}, 0.012f, 5), m.rod({x, 0.37f, 0.03f}, {x, 0.0f, 0.0f}, 0.011f, 5), m.rod({x, 0.01f, 0.0f}, {x, 0.01f, -0.10f}, 0.008f, 4);
        m.of(Plain, {0.52f, 0.34f, 0.08f}); for (int k = 0; k < (f ? 5 : 13); ++k) { const float a = -0.9f + 1.8f * static_cast<float>(k) / (f ? 4.0f : 12.0f); m.rod({0, 1.43f, -0.28f}, {0.10f * std::sin(a), 1.43f + 0.15f * std::cos(a * 0.6f), -0.24f + 0.07f * std::cos(a)}, 0.0032f, 3); }
    }, 1);
    const Vec3 white{0.58f, 0.56f, 0.51f}, grey{0.24f, 0.235f, 0.235f};
    l.gullBody = part(l, 2600.0f, [=](Mesh& m, int f) {    // of the sea: two long quills behind it, a throat of rust
        const int s = f ? 6 : 14;
        m.of(Fleece, white), m.tube({{0, 0.0f, -0.62f}, {0, 0.02f, -0.50f}, {0, 0.0f, -0.32f}, {0, 0.0f, 0.0f}, {0, 0.01f, 0.36f}, {0, 0.02f, 0.62f}}, {0.045f, 0.062f, 0.075f, 0.135f, 0.085f, 0.012f}, s);
        m.of(Fleece, {0.33f, 0.13f, 0.065f}), m.blob({0, -0.045f, -0.40f}, {0.055f, 0.05f, 0.11f}, 5, s), m.of(Plain, {0.40f, 0.27f, 0.10f}), m.tube({{0, -0.005f, -0.65f}, {0, -0.02f, -0.78f}, {0, -0.06f, -0.86f}}, {0.022f, 0.013f, 0.003f}, 6), m.of(Cloth, white * 0.9f);
        for (const float x : {-1.0f, 1.0f}) m.tube({{x * 0.03f, 0.02f, 0.50f}, {x * 0.08f, 0.03f, 1.0f}, {x * 0.17f, 0.0f, 1.55f}}, {0.030f, 0.014f, 0.004f}, 4, true, 0.3f);
        m.quad({-0.02f, 0.02f, 0.35f}, {0.02f, 0.02f, 0.35f}, {0.17f, 0.015f, 0.82f}, {-0.17f, 0.015f, 0.82f});
    });
    l.gullArm = wing(l, 2600.0f, 0.78f, 0.36f, 0.27f, white, white, false), l.gullHand = wing(l, 2600.0f, 1.18f, 0.27f, 0.10f, white * 0.92f, grey * 0.45f, true);
    l.songBody = part(l, 320.0f, [=](Mesh& m, int) { m.of(Fleece, {0.5f, 0.5f, 0.5f}), m.dye = true, m.tube({{0, 0.0f, -0.085f}, {0, 0.01f, -0.055f}, {0, 0.0f, 0.0f}, {0, 0.0f, 0.06f}, {0, 0.01f, 0.17f}}, {0.012f, 0.029f, 0.036f, 0.022f, 0.012f}, 7, true, 0.9f), m.dye = false, m.of(Plain, kDark), m.tube({{0, 0.005f, -0.085f}, {0, 0.0f, -0.11f}}, {0.007f, 0.001f}, 4); });
    l.songWing = part(l, 320.0f, [=](Mesh& m, int) { m.of(Cloth, {0.42f, 0.42f, 0.42f}), m.dye = true, m.quad({0, 0, -0.035f}, {0.16f, 0.0f, -0.015f}, {0.13f, 0, 0.035f}, {0, 0, 0.05f}), m.dye = false; });
    // The tall grazer: calm, dun, its horns like a tree in winter.
    const Vec3 dun{0.235f, 0.165f, 0.105f};
    l.grazerBody = part(l, 1600.0f, [=](Mesh& m, int f) { const int s = f ? 9 : 22; m.of(Fleece, dun), m.tube({{0, 0.12f, -0.95f}, {0, 0.10f, -0.72f}, {0, 0.02f, -0.35f}, {0, 0.0f, 0.15f}, {0, 0.06f, 0.62f}, {0, 0.05f, 0.88f}}, {0.13f, 0.27f, 0.36f, 0.345f, 0.30f, 0.12f}, s), m.of(Fleece, {0.40f, 0.35f, 0.27f}), m.blob({0, -0.18f, -0.1f}, {0.22f, 0.20f, 0.62f}, 7, s), m.of(Fleece, dun * 0.6f), m.tube({{0, 0.12f, 0.88f}, {0, -0.10f, 1.02f}, {0, -0.42f, 1.0f}}, {0.045f, 0.04f, 0.07f}, 6), m.tube({{0, 0.36f, -0.6f}, {0, 0.33f, 0.0f}, {0, 0.34f, 0.6f}}, {0.05f, 0.06f, 0.03f}, 6); });
    l.grazerNeck = part(l, 1600.0f, [=](Mesh& m, int f) {      // from the shoulders, up and forward
        const int s = f ? 7 : 15;
        m.of(Fleece, dun), m.tube({{0, -0.06f, 0.10f}, {0, 0.25f, -0.13f}, {0, 0.62f, -0.30f}, {0, 0.86f, -0.36f}}, {0.23f, 0.165f, 0.110f, 0.095f}, s), m.tube({{0, 0.92f, -0.28f}, {0, 0.90f, -0.46f}, {0, 0.83f, -0.66f}, {0, 0.79f, -0.76f}}, {0.09f, 0.108f, 0.072f, 0.055f}, s), m.of(Fleece, {0.42f, 0.37f, 0.29f}), m.blob({0, 0.785f, -0.73f}, {0.058f, 0.05f, 0.065f}, 5, 8);
        for (const float x : {-1.0f, 1.0f}) { m.of(Fleece, dun * 0.85f), m.tube({{x * 0.08f, 0.98f, -0.32f}, {x * 0.22f, 1.03f, -0.28f}, {x * 0.27f, 1.02f, -0.25f}}, {0.025f, 0.045f, 0.005f}, 6, true, 0.4f), m.of(Plain, {0.015f, 0.012f, 0.01f}), m.blob({x * 0.083f, 0.93f, -0.50f}, {0.018f, 0.021f, 0.021f}, 5, 7);
            m.of(Bark, {0.36f, 0.30f, 0.215f}), m.tube({{x * 0.05f, 1.0f, -0.36f}, {x * 0.18f, 1.28f, -0.25f}, {x * 0.42f, 1.52f, -0.20f}, {x * 0.50f, 1.84f, -0.32f}}, {0.034f, 0.028f, 0.021f, 0.006f}, 6);
            for (int k = 0; k < (f ? 3 : 6); ++k) { const float t = 0.25f + 0.13f * static_cast<float>(k); const Vec3 b = lerp(Vec3{x * 0.10f, 1.12f, -0.30f}, Vec3{x * 0.46f, 1.66f, -0.24f}, t); m.tube({b, b + Vec3{x * (k % 2 ? -0.05f : 0.13f), 0.17f, k % 2 ? 0.10f : -0.13f}, b + Vec3{x * (k % 2 ? -0.04f : 0.17f), 0.36f, k % 2 ? 0.10f : -0.16f}}, {0.017f, 0.012f, 0.004f}, 5); } }
    });
    l.grazerThigh = part(l, 1200.0f, [=](Mesh& m, int f) { m.of(Fleece, dun), m.tube({{0, 0.16f, 0}, {0, 0.0f, 0}, {0, -0.28f, 0.03f}, {0, -0.50f, 0.0f}}, {0.09f, 0.145f, 0.090f, 0.052f}, f ? 6 : 12); });
    l.grazerShin = part(l, 1200.0f, [=](Mesh& m, int f) { m.of(Fleece, dun * 0.8f), m.tube({{0, 0.03f, 0}, {0, -0.10f, 0}, {0, -0.48f, 0.01f}, {0, -0.56f, -0.01f}}, {0.045f, 0.050f, 0.032f, 0.040f}, f ? 6 : 10), m.of(Plain, kDark), m.tube({{0, -0.55f, -0.01f}, {0, -0.64f, -0.03f}}, {0.042f, 0.056f}, f ? 6 : 10); });
}

}  // namespace lany
