// What people carry and wear at their side, after docs/people/20-accessories. The hand is at 0 and the thing goes down (-y) from it.
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {
const Vec3 kBrassy{0.34f, 0.23f, 0.090f}, kIron{0.070f, 0.066f, 0.062f}, kHidey{0.085f, 0.040f, 0.020f}, kOaken{0.150f, 0.095f, 0.052f}, kWicker{0.215f, 0.135f, 0.062f}, kFlax{0.330f, 0.275f, 0.195f};

template <class F> int made(Library& l, float see, const F& f) {
    Model m;
    for (int k = 0; k < 3; ++k) f(m.lod[k], k);
    m.see = see, m.reach[0] = 6.0f, m.reach[1] = 20.0f;
    return keep(l, std::move(m));
}
void hoop(Mesh& m, Vec3 mid, float wide, float high, float r, int n, float from = 0.0f, float to = kPi) {      // a handle: half round, over the hand
    std::vector<Vec3> p;
    for (int k = 0; k <= n; ++k) { const float a = lerp(from, to, static_cast<float>(k) / static_cast<float>(n)); p.push_back(mid + Vec3{wide * std::cos(a), high * std::sin(a), 0}); }
    m.tube(p, std::vector<float>(p.size(), r), 6);
}
void leather(Mesh& m, Vec3 c) { m.of(Dress, c), m.layer = 7; }
void cloth(Mesh& m, Vec3 c, int stuff) { m.of(Dress, c), m.layer = static_cast<std::uint8_t>(stuff); }
}  // namespace

void makeProps(Library& l) {
    // A herdsman's crook, and an old man's stick with its bent grip and brass ring.
    l.prop[PCrook] = made(l, 420.0f, [](Mesh& m, int f) {
        m.of(Wood, {0.135f, 0.080f, 0.042f});
        std::vector<Vec3> p{{0, -1.12f, 0}, {0.008f, -0.6f, 0.004f}, {-0.004f, 0.0f, 0}, {0.003f, 0.42f, 0}};
        for (int k = 0; k <= 8; ++k) { const float a = kPi * static_cast<float>(k) / 8.0f * 1.2f; p.push_back({0, 0.44f + 0.075f * std::sin(a), -0.075f + 0.075f * std::cos(a)}); }
        m.tube(p, std::vector<float>(p.size(), 0.0125f), f ? 5 : 9);
    });
    l.prop[PStick] = made(l, 420.0f, [](Mesh& m, int f) {
        m.of(Wood, {0.125f, 0.070f, 0.036f}), m.tube({{0, -0.93f, 0}, {0.007f, -0.6f, 0.004f}, {-0.005f, -0.3f, -0.003f}, {0, -0.03f, 0}, {0, 0.012f, -0.014f}, {0, 0.016f, -0.060f}, {0, -0.004f, -0.088f}}, {0.010f, 0.012f, 0.012f, 0.013f, 0.016f, 0.015f, 0.011f}, f ? 5 : 9);
        m.of(Metal, kBrassy), m.rod({0, -0.075f, 0}, {0, -0.050f, 0}, 0.0150f, f ? 6 : 12);
    });
    // A lantern: a tank below, the glass, the cage, the hood and a wire to hold it by.
    l.prop[PLantern] = made(l, 300.0f, [](Mesh& m, int f) {
        const int n = f ? 8 : 18;
        m.of(Metal, kIron * 1.4f), hoop(m, {0, -0.075f, 0}, 0.062f, 0.075f, 0.0022f, 10), m.at = move(0, -0.345f, 0);
        m.lathe({{0.0f, 0.0f}, {0.070f, 0.0f}, {0.073f, 0.010f}, {0.066f, 0.050f}, {0.036f, 0.062f}, {0.034f, 0.078f}, {0.0f, 0.078f}}, n), m.lathe({{0.038f, 0.186f}, {0.044f, 0.192f}, {0.036f, 0.206f}, {0.034f, 0.232f}, {0.046f, 0.238f}, {0.020f, 0.262f}, {0.0f, 0.264f}}, n);
        for (const float s : {-1.0f, 1.0f}) m.tube({{s * 0.056f, 0.045f, 0}, {s * 0.074f, 0.085f, 0}, {s * 0.074f, 0.195f, 0}, {s * 0.042f, 0.222f, 0}}, {0.0055f, 0.0055f, 0.0055f, 0.0055f}, 6);
        if (f < 2) for (int k = 0; k < 4; ++k) { const float a = kPi * 0.5f * static_cast<float>(k) + 0.4f; m.tube({{0.036f * std::cos(a), 0.085f, 0.036f * std::sin(a)}, {0.050f * std::cos(a + 0.5f), 0.130f, 0.050f * std::sin(a + 0.5f)}, {0.038f * std::cos(a + 1.0f), 0.185f, 0.038f * std::sin(a + 1.0f)}}, {0.0013f, 0.0013f, 0.0013f}, 4); }
        m.of(Glow, {1.0f, 0.52f, 0.17f}), m.blob({0, 0.118f, 0}, {0.0085f, 0.024f, 0.0085f}, 6, 8);
        m.of(Glass, {0.5f, 0.5f, 0.48f}), m.lathe({{0.033f, 0.078f}, {0.044f, 0.110f}, {0.046f, 0.135f}, {0.034f, 0.186f}}, n), m.at = Xf{};
    });
    l.prop[PBasket] = made(l, 320.0f, [](Mesh& m, int f) {
        const int n = f ? 12 : 30;
        m.of(Straw, kWicker), m.at = move(0, -0.355f, 0);
        if (f < 1) {
            for (int k = 0; k < 13; ++k) { const float t = static_cast<float>(k) / 12.0f, r = 0.112f + 0.052f * std::sin(1.9f * t); std::vector<Vec3> p; for (int q = 0; q <= 48; ++q) { const float a = kTau * static_cast<float>(q) / 48.0f, w = r + 0.0045f * std::cos(a * 12.0f + (k & 1 ? kPi : 0.0f)); p.push_back({w * std::cos(a), 0.008f + 0.170f * t, w * std::sin(a) * 0.86f}); } m.tube(p, std::vector<float>(p.size(), 0.0068f), 5, false); }
            for (int k = 0; k < 24; ++k) { const float a = kTau * static_cast<float>(k) / 24.0f; m.tube({{0.110f * std::cos(a), 0.0f, 0.095f * std::sin(a)}, {0.150f * std::cos(a), 0.085f, 0.129f * std::sin(a)}, {0.163f * std::cos(a), 0.180f, 0.140f * std::sin(a)}}, {0.0045f, 0.0045f, 0.0045f}, 5); }
        } else m.lathe({{0.0f, 0.0f}, {0.113f, 0.0f}, {0.152f, 0.085f}, {0.166f, 0.180f}, {0.155f, 0.180f}, {0.10f, 0.02f}}, n, 1.0f, 0.86f);
        m.lathe({{0.0f, 0.004f}, {0.116f, 0.004f}, {0.118f, 0.012f}, {0.0f, 0.014f}}, n, 1.0f, 0.86f), m.lathe({{0.158f, 0.176f}, {0.171f, 0.180f}, {0.170f, 0.194f}, {0.157f, 0.194f}}, n, 1.0f, 0.86f);
        hoop(m, {0, 0.17f, 0}, 0.160f, 0.180f, 0.0085f, f ? 8 : 18);
        for (int k = 0; k < (f ? 4 : 9); ++k) { const float a = 2.4f * static_cast<float>(k), r = 0.032f * std::sqrt(static_cast<float>(k)); m.of(Plain, k % 3 ? Vec3{0.300f, 0.050f, 0.025f} : Vec3{0.230f, 0.210f, 0.060f}), m.blob({r * std::cos(a), 0.145f + 0.010f * static_cast<float>(k % 2), r * std::sin(a)}, {0.034f, 0.032f, 0.034f}, 6, 9); }
        m.at = Xf{};
    });
    // A linen bag drawn shut with a cord, and worked round the foot.
    l.prop[PSack] = made(l, 260.0f, [](Mesh& m, int f) {
        const int n = f ? 10 : 26;
        cloth(m, kFlax, 4), m.at = move(0, -0.31f, 0);
        m.lathe({{0.0f, 0.0f}, {0.080f, 0.002f}, {0.100f, 0.030f}, {0.104f, 0.110f}, {0.088f, 0.180f}, {0.040f, 0.228f}, {0.030f, 0.242f}, {0.050f, 0.275f}, {0.044f, 0.276f}, {0.0f, 0.240f}}, n, 1.0f, 0.62f);
        for (Vertex& v : m.v) { const float a = std::atan2(v.at.z, v.at.x); v.u = a * 0.10f, v.v = v.at.y + 0.31f + 0.02f; const float k = 1.0f + 0.10f * smoothstep(0.17f, 0.23f, v.v) * std::cos(a * 11.0f); v.at.x *= k, v.at.z *= k; }
        m.layer = 0, m.of(Straw, {0.24f, 0.18f, 0.105f}), m.lathe({{0.031f, 0.236f}, {0.037f, 0.241f}, {0.031f, 0.247f}}, n, 1.0f, 0.7f), m.tube({{0.028f, 0.24f, 0}, {0.050f, 0.27f, 0}, {0.0f, 0.315f, 0}, {-0.050f, 0.27f, 0}, {-0.028f, 0.24f, 0}}, {0.0036f, 0.0036f, 0.0036f, 0.0036f, 0.0036f}, 5), m.at = Xf{};
    });
    // A book bound in leather.
    l.prop[PBook] = made(l, 160.0f, [](Mesh& m, int) {
        m.at = move(0, -0.055f, -0.02f) * turnY(kPi * 0.5f), leather(m, kHidey);
        for (const float s : {-1.0f, 1.0f}) m.crate({s * 0.0155f, 0, 0}, {0.004f, 0.205f, 0.145f});
        m.crate({0, 0, 0.0715f}, {0.034f, 0.205f, 0.005f}), m.layer = 0, m.of(Plain, {0.42f, 0.36f, 0.25f}), m.crate({0, 0, -0.002f}, {0.027f, 0.193f, 0.137f}), leather(m, kHidey * 0.8f), m.crate({0, 0, -0.0735f}, {0.036f, 0.022f, 0.004f}), m.layer = 0, m.of(Metal, kBrassy), m.crate({0.019f, 0, -0.050f}, {0.003f, 0.012f, 0.012f}), m.at = Xf{};
    });
    // A straw doll with a kerchief and an apron.
    l.prop[PDoll] = made(l, 120.0f, [](Mesh& m, int f) {
        const int n = f ? 8 : 16;
        m.of(Straw, {0.330f, 0.240f, 0.110f}), m.at = move(0, -0.085f, -0.02f);
        m.lathe({{0.0f, -0.075f}, {0.048f, -0.078f}, {0.030f, -0.01f}, {0.016f, 0.030f}, {0.020f, 0.055f}, {0.012f, 0.080f}, {0.0f, 0.080f}}, n), m.blob({0, 0.104f, 0}, {0.022f, 0.026f, 0.022f}, 7, n), m.tube({{-0.075f, 0.030f, 0}, {-0.03f, 0.060f, 0}, {0.03f, 0.060f, 0}, {0.075f, 0.030f, 0}}, {0.0085f, 0.011f, 0.011f, 0.0085f}, 7);
        cloth(m, kFlax, 0), m.lathe({{0.0245f, 0.088f}, {0.0265f, 0.110f}, {0.014f, 0.132f}, {0.0f, 0.133f}}, n), m.of(Cloth, {0.16f, 0.045f, 0.030f}), m.lathe({{0.018f, 0.032f}, {0.0205f, 0.037f}, {0.018f, 0.043f}}, n), m.at = Xf{};
    });
    // A little horse, carved.
    l.prop[PHorse] = made(l, 120.0f, [](Mesh& m, int f) {
        m.of(Wood, {0.250f, 0.145f, 0.070f}), m.at = move(0, -0.055f, -0.01f) * turnY(kPi * 0.5f);
        m.blob({0, 0, 0}, {0.020f, 0.024f, 0.050f}, 7, f ? 8 : 14), m.tube({{0, 0.010f, -0.036f}, {0, 0.040f, -0.052f}, {0, 0.066f, -0.058f}}, {0.017f, 0.013f, 0.012f}, 8, true, 0.7f), m.tube({{0, 0.066f, -0.050f}, {0, 0.052f, -0.088f}}, {0.013f, 0.008f}, 8, true, 0.75f);
        for (const float s : {-1.0f, 1.0f}) { m.tube({{s * 0.005f, 0.075f, -0.052f}, {s * 0.006f, 0.088f, -0.053f}}, {0.004f, 0.0015f}, 5); for (const float z : {-0.036f, 0.036f}) m.tube({{s * 0.011f, -0.008f, z}, {s * 0.012f, -0.058f, z}}, {0.0085f, 0.0060f}, 6); }
        m.tube({{0, 0.012f, 0.048f}, {0, -0.006f, 0.060f}, {0, -0.030f, 0.060f}}, {0.006f, 0.006f, 0.003f}, 6), m.at = Xf{};
    });
    // A clay jug.
    l.prop[PJug] = made(l, 240.0f, [](Mesh& m, int f) {
        const int n = f ? 10 : 28;
        m.of(Plain, {0.260f, 0.125f, 0.060f}), m.at = move(0, -0.13f, 0);
        m.lathe({{0.0f, 0.0f}, {0.055f, 0.0f}, {0.082f, 0.060f}, {0.080f, 0.105f}, {0.045f, 0.165f}, {0.044f, 0.195f}, {0.054f, 0.212f}, {0.046f, 0.212f}, {0.036f, 0.190f}, {0.0f, 0.150f}}, n), m.tube({{0, 0.195f, 0.046f}, {0, 0.200f, 0.082f}, {0, 0.150f, 0.098f}, {0, 0.095f, 0.080f}}, {0.008f, 0.009f, 0.009f, 0.008f}, 8), m.at = Xf{};
    });
    // The speaking box: walnut, brass at the corners, one dial, one knob; it is the only new thing about whoever carries it.
    l.prop[PRadio] = made(l, 200.0f, [](Mesh& m, int f) {
        const int n = f ? 10 : 26;
        m.at = move(0, -0.185f, 0), m.of(Wood, {0.110f, 0.052f, 0.026f}), m.crate({0, 0, 0}, {0.060f, 0.225f, 0.125f});
        m.of(Metal, kBrassy);
        for (const float a : {-1.0f, 1.0f}) for (const float b : {-1.0f, 1.0f}) m.crate({0, a * 0.103f, b * 0.053f}, {0.064f, 0.024f, 0.024f});
        const Xf face = m.at * turnZ(-kPi * 0.5f);
        m.at = face * move(-0.042f, 0.030f, 0), m.lathe({{0.044f, 0.0f}, {0.044f, 0.007f}, {0.038f, 0.007f}}, n), m.of(Plain, {0.44f, 0.38f, 0.26f}), m.lathe({{0.039f, 0.0035f}, {0.0f, 0.0036f}}, n), m.of(Plain, {0.02f, 0.02f, 0.02f}), m.crate({-0.012f, 0.0055f, 0.008f}, {0.032f, 0.0015f, 0.0025f});
        m.at = face * move(0.055f, 0.030f, 0), m.lathe({{0.026f, 0.0f}, {0.024f, 0.012f}, {0.0f, 0.013f}}, n), m.at = Xf{};
        leather(m, kHidey), m.tube({{0, -0.075f, -0.045f}, {0, -0.012f, -0.030f}, {0, -0.012f, 0.030f}, {0, -0.075f, 0.045f}}, {0.009f, 0.010f, 0.010f, 0.009f}, 7, true, 0.4f), m.layer = 0;
    });
    // A flask of wood on a strap; a sickle; a hank of rope; a cabbage.
    l.prop[PFlask] = made(l, 200.0f, [](Mesh& m, int f) {
        const int n = f ? 10 : 28;
        m.of(Wood, kOaken), m.at = move(0, -0.20f, 0) * turnZ(kPi * 0.5f), m.lathe({{0.0f, -0.036f}, {0.075f, -0.036f}, {0.092f, -0.020f}, {0.092f, 0.020f}, {0.075f, 0.036f}, {0.0f, 0.036f}}, n), m.at = move(0, -0.20f, 0), m.lathe({{0.022f, 0.088f}, {0.020f, 0.120f}, {0.026f, 0.126f}, {0.0f, 0.134f}}, n), m.at = Xf{};
        leather(m, kHidey), m.tube({{0, -0.17f, -0.092f}, {0, -0.06f, -0.045f}, {0, 0.0f, 0}, {0, -0.06f, 0.045f}, {0, -0.17f, 0.092f}}, {0.007f, 0.007f, 0.007f, 0.007f, 0.007f}, 6, true, 0.35f), m.layer = 0;
    });
    l.prop[PSickle] = made(l, 200.0f, [](Mesh& m, int f) {
        m.of(Wood, kOaken * 1.2f), m.tube({{0, 0.065f, 0}, {0, 0, 0}, {0, -0.055f, 0}}, {0.013f, 0.015f, 0.011f}, 9), m.of(Metal, {0.19f, 0.185f, 0.18f});
        std::vector<Vec3> p; std::vector<float> r;
        const int n = f ? 8 : 18;
        for (int k = 0; k <= n; ++k) { const float t = static_cast<float>(k) / static_cast<float>(n), a = -0.4f + 3.5f * t; p.push_back({0, -0.055f - 0.135f - 0.135f * std::cos(a + 0.4f + kPi) * -1.0f + 0.0f, -0.135f * std::sin(a + 0.4f) * 1.15f}), r.push_back(0.012f * (1.0f - 0.85f * t)); }
        m.tube(p, r, 6, true, 0.18f);
    });
    l.prop[PRope] = made(l, 200.0f, [](Mesh& m, int f) { m.of(Straw, {0.30f, 0.225f, 0.130f}); for (int k = 0; k < (f ? 3 : 7); ++k) { std::vector<Vec3> p; const float w = 0.070f + 0.006f * static_cast<float>(k % 3), h = 0.150f + 0.010f * static_cast<float>(k % 4); for (int q = 0; q <= 20; ++q) { const float a = kTau * static_cast<float>(q) / 20.0f; p.push_back({0.010f * static_cast<float>(k - 3), -h + 0.010f + h * std::cos(a), w * std::sin(a)}); } m.tube(p, std::vector<float>(p.size(), 0.0062f), 6, false); } });
    l.prop[PCabbage] = made(l, 240.0f, [](Mesh& m, int f) { m.at = move(0, 0.05f, -0.06f), m.of(Plain, {0.215f, 0.300f, 0.120f}), m.blob({0, 0, 0}, {0.100f, 0.092f, 0.100f}, f ? 6 : 14, f ? 9 : 26, [](Vec3 p) { return 1.0f + 0.05f * std::abs(std::sin(std::atan2(p.z, p.x) * 3.5f + p.y * 9.0f)); }), m.at = Xf{}; });
}

}  // namespace lany
