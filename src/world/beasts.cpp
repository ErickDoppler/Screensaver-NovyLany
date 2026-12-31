// The beasts, shaped in the round after docs/people/10, 12, 13 and 16: hens, a cock, chicks, four cats, the dogs of plate and rib, the steppe oxen.
// Each is one body on bones, bent by Creature's reckoning (world/creature.hpp).
#include <atomic>
#include <functional>
#include <thread>

#include "world/creature.hpp"
#include "world/sculpt.hpp"

using namespace mc;

namespace lany {
namespace {
using namespace sculpt;

float leaf(Vec3 p, Vec3 c, Vec3 r, float ax) { p = p - c; const float s = std::sin(ax), k = std::cos(ax); return ell({p.x, p.y * k - p.z * s, p.y * s + p.z * k}, r); }
Vec3 mix(Vec3 a, Vec3 b, float t) { return a + (b - a) * saturate(t); }
float grain(Vec3 p, float f) { return noise(p.x * f, p.y * f, p.z * f); }

struct Shaper {
    Creature c;
    float rr = 0.03f, soft = 0.03f;       // how thick its legs are, how softly things pass into one another
    // which bones a place hangs on
    Weights weigh(Vec3 p) const {
        float much[kCreatureBones] = {};
        const float along = dot(p - c.neck, c.head - c.neck) / std::max(dot(c.head - c.neck, c.head - c.neck), 1e-6f);
        const Vec3 d = c.head - c.neck; const float off = length(p - c.neck - d * saturate(along));
        const float nk = smoothstep(-0.25f, 0.35f, along) * smoothstep(length(d) * 1.9f, length(d) * 1.2f, off), hd = smoothstep(0.55f, 1.0f, along);
        const float tl = c.tail.z > 0.0f ? smoothstep(c.tail.z - soft, c.tail.z + soft, p.z) * (c.tail2.z > c.tail.z ? 1.0f : 0.0f) : 0.0f, t2 = smoothstep(c.tail2.z - soft, c.tail2.z + soft, p.z);
        float leg = 0.0f;
        for (int k = 0; k < c.legs; ++k) {
            const std::size_t i = static_cast<std::size_t>(k);
            if (p.x * c.hip[i].x < 0.0f) continue;
            const float e = std::min(cap(p, c.hip[i], c.knee[i], 0, 0), cap(p, c.knee[i], c.foot[i], 0, 0));
            const float w = smoothstep(rr * 2.6f, rr * 1.5f, e) * smoothstep(c.hip[i].y + soft * 0.4f, c.hip[i].y - soft * 1.6f, p.y);
            if (w <= leg) continue;
            for (int q = 0; q < c.legs; ++q) much[CThigh + q] = much[CShin + q] = 0.0f;
            leg = w;
            const float low = smoothstep(c.knee[i].y + soft * 0.7f, c.knee[i].y - soft * 0.7f, p.y);
            much[CThigh + k] = w * (1.0f - low), much[CShin + k] = w * low;
        }
        const float rest = 1.0f - leg;
        much[CNeck] = rest * nk * (1.0f - hd), much[CHead] = rest * nk * hd, much[CTail] = rest * (1.0f - nk) * tl * (1.0f - t2), much[CTail2] = rest * (1.0f - nk) * tl * t2, much[CBody] = rest * (1.0f - nk) * (1.0f - tl);
        Weights r; float best[4], sum = 0.0f;
        for (std::size_t n = 0; n < 4; ++n) { int m = 0; for (int b = 1; b < kCreatureBones; ++b) if (much[b] > much[m]) m = b; r.bone[n] = static_cast<std::uint8_t>(m), best[n] = much[m], sum += much[m], much[m] = 0.0f; }
        int left = 255;
        for (std::size_t n = 3; n > 0; --n) { const int v = static_cast<int>(std::lround(255.0f * best[n] / std::max(sum, 1e-6f))); r.much[n] = static_cast<std::uint8_t>(v), left -= v; }
        r.much[0] = static_cast<std::uint8_t>(left);
        return r;
    }
    void hang(Mesh& m, std::size_t from, int only = -1) const { for (std::size_t k = from; k < m.v.size(); ++k) { Weights b; if (only >= 0) b.bone[0] = static_cast<std::uint8_t>(only); else b = weigh(m.v[k].at); for (std::size_t e = 0; e < 4; ++e) m.v[k].bone[e] = b.bone[e], m.v[k].much[e] = b.much[e]; } }
    template <class Far, class Colour> void skin(Mesh& m, Mat mat, Vec3 lo, Vec3 hi, float cell, const Far& far, const Colour& colour, int only = -1) const {
        net(m, mat, lo, hi, cell, far, [](Vec3) { return 0; }, [](Vec3 p, int) { return Vec3{p.x + p.z, p.y + 0.3f * p.x, 0}; }, colour, [this, only](Vec3 p) { if (only >= 0) { Weights b; b.bone[0] = static_cast<std::uint8_t>(only); return b; } return weigh(p); }, [](Vec3) { return false; });
    }
    template <class F> void hard(Mesh& m, int bone, const F& f) const { const std::size_t a = m.v.size(); f(), m.at = Xf{}, m.layer = 0, hang(m, a, bone); }
};
constexpr float kFiner[3] = {1.0f, 2.1f, 4.2f};

// ---- cats: 0 ginger, 1 grey-brown and striped, 2 of three colours, 3 black and white ----
Shaper catBones() {
    Shaper s;
    s.c.leg(0, {-0.043f, 0.205f, -0.125f}, {-0.040f, 0, -0.130f}, 0.108f, 0.112f, {0, 0, 1}), s.c.leg(1, {0.043f, 0.205f, -0.125f}, {0.040f, 0, -0.130f}, 0.108f, 0.112f, {0, 0, 1});
    s.c.leg(2, {-0.047f, 0.215f, 0.135f}, {-0.045f, 0, 0.165f}, 0.118f, 0.125f, {0, 0, -1}), s.c.leg(3, {0.047f, 0.215f, 0.135f}, {0.045f, 0, 0.165f}, 0.118f, 0.125f, {0, 0, -1});
    s.c.legs = 4, s.c.neck = {0, 0.262f, -0.150f}, s.c.head = {0, 0.318f, -0.222f}, s.c.tail = {0, 0.252f, 0.190f}, s.c.tail2 = {0, 0.215f, 0.330f}, s.rr = 0.021f, s.soft = 0.028f;
    return s;
}
Vec3 catCoat(int kind, Vec3 p) {
    const float n = grain(p, 26.0f), f = grain(p, 130.0f), y = p.y;
    const float wave = p.z * 62.0f + 2.6f * (grain(p, 13.0f) - 0.5f) + 9.0f * std::max(0.20f - y, 0.0f) * 3.0f, rings = p.z > 0.21f ? std::sin(p.z * 150.0f) : y < 0.17f ? std::sin(y * 125.0f) : std::sin(wave);
    const bool head = p.z < -0.185f && y > 0.27f;
    const float stripe = smoothstep(0.05f, 0.65f, head ? std::sin(std::abs(p.x) * 260.0f + 40.0f * (y - 0.35f)) * (y > 0.335f ? 1.0f : 0.35f) : rings) * smoothstep(0.155f, 0.200f, y > 0.18f || p.z > 0.2f ? 1.0f : 0.19f);
    const Vec3 white{0.50f, 0.47f, 0.42f}, black{0.017f, 0.015f, 0.014f}, ginger{0.42f, 0.190f, 0.070f}, rust{0.25f, 0.085f, 0.028f}, grey{0.150f, 0.118f, 0.082f}, dark{0.034f, 0.027f, 0.021f};
    const float muzzle = smoothstep(0.034f, 0.024f, length((p - Vec3{0, 0.302f, -0.268f}) * 1.0f)), chest = smoothstep(-0.135f, -0.165f, p.z) * smoothstep(0.285f, 0.255f, y) * smoothstep(0.050f, 0.030f, std::abs(p.x)), paws = smoothstep(0.050f, 0.030f, y);
    Vec3 c;
    if (kind == 0) c = mix(mix(ginger, rust, 0.75f * stripe), white, std::max(0.75f * muzzle, std::max(0.7f * chest, 0.65f * paws)));
    else if (kind == 1) c = mix(mix(grey, dark, 0.9f * stripe), white * 0.7f, std::max(0.6f * muzzle, 0.35f * chest));
    else if (kind == 2) { c = mix(ginger * 0.85f, mix(grey * 0.5f, black, stripe), smoothstep(0.46f, 0.52f, n + 0.25f * (grain(p, 9.0f) - 0.5f))); c = mix(c, white, std::max({muzzle, chest, smoothstep(0.125f, 0.095f, y + 0.03f * (n - 0.5f)), smoothstep(0.155f, 0.140f, y) * (p.z < 0.2f ? 1.0f : 0.0f)})); }
    else c = mix(black, white, std::max({muzzle, smoothstep(0.010f, 0.004f, std::abs(p.x)) * (head && p.z < -0.235f ? 1.0f : 0.0f), chest, smoothstep(0.080f, 0.060f, y + 0.02f * (n - 0.5f)) * (p.z < 0.21f ? 1.0f : 0.0f)}));
    return c * (0.78f + 0.44f * f);
}
void cat(Mesh& m, int f, int kind, const Shaper& s) {
    const auto body = [&](Vec3 p) {
        const Vec3 q{std::abs(p.x), p.y, p.z};
        float d = join(cap(p, {0, 0.225f, -0.120f}, {0, 0.222f, 0.020f}, 0.060f, 0.063f), cap(p, {0, 0.222f, 0.020f}, {0, 0.226f, 0.130f}, 0.063f, 0.062f), 0.04f);
        d = join(d, cap(p, {0, 0.248f, -0.140f}, {0, 0.310f, -0.210f}, 0.050f, 0.036f), 0.035f);
        for (int k : {0, 2}) { const std::size_t i = static_cast<std::size_t>(k); const Vec3 h{-s.c.hip[i].x, s.c.hip[i].y, s.c.hip[i].z}, n{-s.c.knee[i].x, s.c.knee[i].y, s.c.knee[i].z}, e{-s.c.foot[i].x, 0.016f, s.c.foot[i].z}; d = join(d, k ? join(cap(q, h, n, 0.040f, 0.026f), join(cap(q, n, {e.x, 0.075f, e.z + 0.030f}, 0.021f, 0.013f), cap(q, {e.x, 0.075f, e.z + 0.030f}, e, 0.013f, 0.013f), 0.01f), 0.015f) : join(cap(q, h, n, 0.030f, 0.020f), cap(q, n, e, 0.019f, 0.0135f), 0.015f), 0.022f); d = join(d, ell(q - Vec3{e.x, 0.013f, e.z - 0.014f}, {0.0165f, 0.0135f, 0.023f}), 0.008f); }
        // the head
        d = join(d, ell(p - Vec3{0, 0.322f, -0.228f}, {0.0440f, 0.0400f, 0.0440f}), 0.012f);
        d = join(d, ell(q - Vec3{0.022f, 0.306f, -0.238f}, {0.022f, 0.020f, 0.024f}), 0.012f);
        d = join(d, ell(q - Vec3{0.0075f, 0.3015f, -0.268f}, {0.0125f, 0.0095f, 0.0125f}), 0.007f);
        d = join(d, ell(p - Vec3{0, 0.316f, -0.270f}, {0.0085f, 0.0125f, 0.0120f}), 0.008f);
        d = join(d, ell(p - Vec3{0, 0.290f, -0.258f}, {0.0110f, 0.0080f, 0.0130f}), 0.006f);
        d = cut(d, ell(q - Vec3{0.0185f, 0.3240f, -0.2720f}, {0.0085f, 0.0072f, 0.0075f}), 0.004f);
        const Vec3 e = q - Vec3{0.0275f, 0.352f, -0.222f};      // ears: thin, open to the front
        const float up = e.y / 0.036f, half = 0.0185f * (1.0f - saturate(up)) + 0.001f;
        d = join(d, std::max({std::hypot(e.x - 0.12f * e.y, 0.0f) - half, std::abs(e.z - 5.0f * (half * half - e.x * e.x)) - 0.0024f, e.y - 0.036f, -0.012f - e.y}) * 0.7f, 0.007f);
        // the tail
        d = join(d, std::min(cap(p, {0, 0.238f, 0.170f}, s.c.tail2, 0.0175f, 0.0145f), cap(p, s.c.tail2, {0, 0.225f, 0.455f}, 0.0145f, 0.0100f)), 0.018f);
        return d - 0.0016f * (grain(p, 150.0f) - 0.5f);
    };
    const auto tint = [&](Vec3 p, Vec3 n, int) { const Vec3 q{std::abs(p.x), p.y, p.z}; Vec3 c = catCoat(kind, p); if (q.y > 0.352f && n.z < -0.4f) c = mix(c, {0.36f, 0.20f, 0.15f}, 0.55f); if (length(p - Vec3{0, 0.3135f, -0.2815f}) < 0.0050f) c = {0.27f, 0.105f, 0.085f}; return Paint{c, 0, 1.0f}; };
    s.skin(m, Fleece, {-0.075f, 0.0f, -0.205f}, {0.075f, 0.33f, 0.475f}, 0.0060f * kFiner[f], [&](Vec3 p) { return std::max(body(p), -0.198f - p.z); }, tint);
    s.skin(m, Fleece, {-0.060f, 0.255f, -0.295f}, {0.060f, 0.395f, -0.190f}, 0.0027f * kFiner[f], [&](Vec3 p) { return std::max(body(p), p.z + 0.196f); }, tint);
    if (f < 2) s.hard(m, CHead, [&] {
        const Vec3 eye = kind == 0 ? Vec3{0.190f, 0.150f, 0.040f} : Vec3{0.125f, 0.145f, 0.045f};
        for (const float x : {-1.0f, 1.0f}) {
            const Vec3 o{x * 0.0178f, 0.3240f, -0.2580f};
            m.of(Eye, eye), m.layer = 1, m.blob(o, {0.0082f, 0.0080f, 0.0085f}, f ? 5 : 9, f ? 7 : 14), m.of(Plain, {0.004f, 0.004f, 0.004f}), m.layer = 0, m.blob(o + Vec3{x * 0.0008f, 0.0f, -0.0062f}, {0.0014f, 0.0052f, 0.0026f}, 5, 7);
            if (!f) for (int k = 0; k < 6; ++k) { const float a = 0.10f * static_cast<float>(k % 3 - 1), y = 0.3035f - 0.0035f * static_cast<float>(k % 3); m.of(Plain, {0.42f, 0.40f, 0.37f}), m.tube({{x * 0.013f, y, -0.272f}, {x * 0.046f, y + 0.024f * a + 0.003f, -0.272f - 0.004f * static_cast<float>(k / 3)}, {x * 0.074f, y + 0.07f * a - 0.006f, -0.262f}}, {0.00035f, 0.00028f, 0.00015f}, 3, false); }
        }
    });
}

// ---- poultry: 0 the cock, 1 brown, 2 barred, 3 a chick ----
Shaper birdBones() {
    Shaper s;
    for (int k = 0; k < 2; ++k) { const float x = k ? 1.0f : -1.0f; s.c.leg(k, {x * 0.040f, 0.175f, 0.012f}, {x * 0.038f, 0, 0.004f}, 0.075f, 0.112f, {0, 0, 1}); }
    s.c.legs = 2, s.c.neck = {0, 0.255f, -0.078f}, s.c.head = {0, 0.372f, -0.128f}, s.c.tail = {0, 0.262f, 0.110f}, s.c.tail2 = {0, 0.300f, 0.105f}, s.rr = 0.009f, s.soft = 0.018f;
    return s;
}
Vec3 plumage(int kind, Vec3 p) {
    // feathers lie like tiles: rows along the body, each half a feather on
    const float along = p.z + 0.55f * (0.38f - p.y), a = std::atan2(p.x, p.y - 0.20f), row = along / 0.021f, q = a * 8.0f + (static_cast<int>(std::floor(row)) & 1 ? 0.5f : 0.0f), v = row - std::floor(row), u = q - std::floor(q) - 0.5f;
    const float tip = smoothstep(0.55f, 0.95f, v + 0.8f * u * u), n = grain(p, 90.0f), big = grain(p, 22.0f);
    const bool neck = p.y > 0.265f && p.z < 0.0f, tail = p.z > 0.105f && p.y > 0.245f, wing = std::abs(p.x) > 0.060f;
    if (kind == 1) { Vec3 c = mix({0.255f, 0.112f, 0.042f}, {0.38f, 0.205f, 0.090f}, big); c = mix(c, {0.50f, 0.335f, 0.185f}, 0.6f * smoothstep(0.19f, 0.12f, p.y)); if (neck) c = mix({0.275f, 0.095f, 0.028f}, {0.40f, 0.195f, 0.055f}, n); if (tail) c = mix(c, {0.030f, 0.021f, 0.016f}, smoothstep(0.150f, 0.195f, p.z)); return c * (1.0f - 0.42f * tip) * (0.85f + 0.3f * n); }
    if (kind == 2) { const float bar = std::sin(row * kTau * 1.0f + 2.0f * u * u), t = smoothstep(-0.15f, 0.25f, bar); return mix({0.040f, 0.040f, 0.042f}, {0.42f, 0.41f, 0.385f}, t) * (0.85f + 0.3f * n); }
    Vec3 c{0.030f, 0.026f, 0.020f};
    if (neck) c = mix({0.30f, 0.085f, 0.020f}, {0.46f, 0.215f, 0.048f}, 0.5f * n + smoothstep(0.30f, 0.36f, p.y)); else if (tail) c = {0.010f, 0.032f, 0.026f}; else if (wing) c = mix({0.170f, 0.038f, 0.018f}, {0.012f, 0.045f, 0.046f}, smoothstep(0.20f, 0.17f, p.y)); else if (p.y > 0.255f) c = {0.30f, 0.105f, 0.030f}; else c = mix(c, {0.115f, 0.035f, 0.016f}, tip);
    return c * (1.0f - 0.35f * tip * (neck ? 0.0f : 1.0f)) * (0.8f + 0.4f * n);
}
void bird(Mesh& m, int f, int kind, const Shaper& s) {
    const bool cock = kind == 0;
    const auto body = [&](Vec3 p) {
        const Vec3 q{std::abs(p.x), p.y, p.z};
        float d = leaf(p, {0, 0.212f, 0.008f}, {0.078f, 0.080f, 0.128f}, 0.18f);
        d = join(d, ell(p - Vec3{0, 0.222f, -0.060f}, {0.066f, 0.074f, 0.066f}), 0.035f), d = join(d, ell(p - Vec3{0, 0.160f, 0.050f}, {0.060f, 0.050f, 0.065f}), 0.040f);
        d = join(d, cap(p, {0, 0.250f, -0.075f}, {0, 0.352f, -0.120f}, cock ? 0.058f : 0.050f, 0.025f), 0.040f);
        d = join(d, ell(p - Vec3{0, 0.372f, -0.130f}, {0.0205f, 0.0225f, 0.0265f}), 0.014f);
        d = join(d, std::max(leaf(q, {0.072f, 0.214f, 0.028f}, {0.0165f, 0.052f, 0.098f}, 0.30f), -1.0f), 0.005f);
        d = join(d, leaf(p, {0, cock ? 0.268f : 0.288f, cock ? 0.115f : 0.140f}, {0.020f, cock ? 0.034f : 0.044f, cock ? 0.050f : 0.078f}, -0.85f), 0.030f);
        for (const float k : {1.0f}) d = join(d, cap(q, {0.040f * k, 0.168f, 0.012f}, {0.039f, 0.112f, 0.026f}, 0.034f, 0.012f), 0.022f);
        const float row = (p.z + 0.55f * (0.38f - p.y)) / 0.021f;
        return d - 0.0018f * (row - std::floor(row)) - 0.0010f * (grain(p, 170.0f) - 0.5f);
    };
    s.skin(m, Fleece, {-0.105f, 0.085f, -0.165f}, {0.105f, 0.405f, 0.225f}, 0.0046f * kFiner[f], body, [&](Vec3 p, Vec3, int) {
        Vec3 c = plumage(kind, p);
        const Vec3 h = p - Vec3{0, 0.372f, -0.138f};
        if (p.z < -0.118f && p.y > 0.350f && length(Vec3{h.x * 0.5f, h.y, h.z}) < 0.0165f) c = Vec3{0.30f, 0.040f, 0.030f} * (0.8f + 0.4f * grain(p, 300.0f));
        return Paint{c, 0, 1.0f};
    });
    const Vec3 red{0.36f, 0.030f, 0.026f}, horn{0.33f, 0.235f, 0.105f};
    const float big = cock ? 1.5f : 0.85f;
    s.hard(m, CHead, [&] {
        m.of(Plain, horn), m.tube({{0, 0.371f, -0.148f}, {0, 0.369f, -0.166f}, {0, 0.361f, -0.179f}}, {0.0085f, 0.0062f, 0.0012f}, f ? 5 : 9, true, 0.8f);
        m.of(Plain, red);
        for (int k = 0; k < 5; ++k) { const float t = static_cast<float>(k) / 4.0f, z = -0.150f + 0.046f * t, h = big * (0.020f + 0.012f * std::sin(t * kPi)); m.tube({{0, 0.386f + 0.004f * std::sin(t * kPi), z}, {0, 0.386f + 0.55f * h, z + 0.002f}, {0, 0.386f + h, z + 0.006f}}, {0.0078f, 0.0062f, 0.0012f}, 7, true, 0.42f); }
        for (const float x : {-1.0f, 1.0f}) { m.blob({x * 0.0072f, 0.356f - 0.009f * big, -0.150f}, {0.0042f, 0.0135f * big, 0.0085f * std::sqrt(big)}, 7, 10); if (f < 2) m.of(Eye, {0.21f, 0.105f, 0.022f}), m.layer = 1, m.blob({x * 0.0178f, 0.3765f, -0.1405f}, {0.0036f, 0.0052f, 0.0052f}, 6, 9), m.of(Plain, {0.004f, 0.003f, 0.003f}), m.layer = 0, m.blob({x * 0.0204f, 0.3765f, -0.1405f}, {0.0016f, 0.0027f, 0.0027f}, 5, 7), m.of(Plain, red); }
    });
    for (int k = 0; k < 2; ++k) {
        const std::size_t i = static_cast<std::size_t>(k);
        const std::size_t a = m.v.size();
        const Vec3 n = s.c.knee[i], e = s.c.foot[i];
        m.of(Plain, horn * 0.95f), m.tube({n + Vec3{0, 0.012f, 0}, n, {e.x, 0.055f, e.z + 0.006f}, {e.x, 0.010f, e.z}}, {0.0070f, 0.0078f, 0.0058f, 0.0068f}, f ? 5 : 9);
        if (f < 2) for (int t = 0; t < 4; ++t) { const float w = t == 3 ? kPi + 0.2f : -0.52f + 0.52f * static_cast<float>(t), l = t == 3 ? 0.022f : t == 1 ? 0.048f : 0.040f; const Vec3 d{std::sin(w), 0, -std::cos(w)}; m.of(Plain, horn * 0.95f), m.tube({Vec3{e.x, 0.010f, e.z}, Vec3{e.x, 0.010f, e.z} + d * (l * 0.5f), Vec3{e.x, 0.0055f, e.z} + d * l}, {0.0058f, 0.0050f, 0.0040f}, 6), m.of(Plain, horn * 0.35f), m.tube({Vec3{e.x, 0.0065f, e.z} + d * l, Vec3{e.x, 0.0020f, e.z} + d * (l + 0.011f)}, {0.0030f, 0.0006f}, 5); }
        if (cock && f < 2) m.of(Plain, horn * 0.6f), m.tube({{e.x, 0.048f, e.z + 0.008f}, {e.x - (k ? 0.010f : -0.010f), 0.054f, e.z + 0.022f}}, {0.0040f, 0.0008f}, 5);
        s.hang(m, a, CShin + k);
    }
    if (cock) {      // the sickles of his tail
        const std::size_t a = m.v.size();
        for (int k = 0; k < (f ? 7 : 15); ++k) {
            const float t = static_cast<float>(k) / (f ? 6.0f : 14.0f), side = (k % 3 - 1) * 0.022f, high = 0.150f + 0.075f * std::sin(t * 2.4f), far_ = 0.07f + 0.12f * t;
            m.of(Fleece, Vec3{0.012f, 0.034f, 0.029f} * (0.7f + 0.6f * hash(k, 3, 1)));
            m.tube({{side * 0.4f, 0.265f, 0.125f}, {side, 0.285f + high * 0.72f, 0.150f + far_ * 0.42f}, {side * 1.4f, 0.270f + high * (1.0f - 0.25f * t), 0.165f + far_ * 0.95f}, {side * 1.5f, 0.255f + high * (0.62f - 0.42f * t), 0.180f + far_ * 1.35f}}, {0.0070f, 0.0165f, 0.0150f, 0.0020f}, f ? 5 : 8, true, 0.22f);
        }
        s.hang(m, a, CTail);
    }
}
Shaper chickBones() {
    Shaper s;
    for (int k = 0; k < 2; ++k) { const float x = k ? 1.0f : -1.0f; s.c.leg(k, {x * 0.014f, 0.036f, 0.004f}, {x * 0.014f, 0, 0.002f}, 0.018f, 0.021f, {0, 0, 1}); }
    s.c.legs = 2, s.c.neck = {0, 0.058f, -0.020f}, s.c.head = {0, 0.078f, -0.030f}, s.c.tail = {0, 0.055f, 0.035f}, s.c.tail2 = {0, 0.055f, 0.034f}, s.rr = 0.003f, s.soft = 0.005f;
    return s;
}
void chick(Mesh& m, int f, const Shaper& s) {
    s.skin(m, Fleece, {-0.032f, 0.015f, -0.055f}, {0.032f, 0.102f, 0.050f}, 0.0022f * kFiner[f], [&](Vec3 p) { const Vec3 q{std::abs(p.x), p.y, p.z}; float d = join(ell(p - Vec3{0, 0.047f, 0.004f}, {0.025f, 0.026f, 0.033f}), ell(p - Vec3{0, 0.080f, -0.030f}, {0.0155f, 0.0155f, 0.0165f}), 0.024f); d = join(d, ell(q - Vec3{0.024f, 0.050f, 0.008f}, {0.006f, 0.013f, 0.020f}), 0.004f); return d - 0.0022f * grain(p, 420.0f); },
           [](Vec3 p, Vec3, int) { const float n = grain(p, 160.0f), back = smoothstep(0.052f, 0.066f, p.y) * smoothstep(-0.015f, 0.01f, p.z); return Paint{mix({0.50f, 0.355f, 0.155f}, {0.215f, 0.120f, 0.050f}, 0.75f * back + 0.4f * (n - 0.5f)), 0, 1.0f}; });
    if (f < 2) s.hard(m, CHead, [&] { m.of(Plain, {0.36f, 0.20f, 0.09f}), m.tube({{0, 0.078f, -0.044f}, {0, 0.0755f, -0.056f}}, {0.0040f, 0.0008f}, 6); for (const float x : {-1.0f, 1.0f}) m.of(Eye, {0.012f, 0.009f, 0.007f}), m.layer = 1, m.blob({x * 0.0128f, 0.083f, -0.036f}, {0.0022f, 0.0030f, 0.0030f}, 5, 7), m.layer = 0; });
    for (int k = 0; k < 2; ++k) { const std::size_t a = m.v.size(), i = static_cast<std::size_t>(k); const Vec3 e = s.c.foot[i]; m.of(Plain, {0.36f, 0.19f, 0.08f}), m.tube({s.c.knee[i], {e.x, 0.003f, e.z}}, {0.0026f, 0.0024f}, 5); if (!f) for (int t = 0; t < 3; ++t) { const float w = -0.5f + 0.5f * static_cast<float>(t); m.tube({{e.x, 0.003f, e.z}, {e.x + 0.017f * std::sin(w), 0.002f, e.z - 0.017f * std::cos(w)}}, {0.0021f, 0.0010f}, 5); } s.hang(m, a, CShin + k); }
}

// ---- the dog of plate and rib ----
Shaper ironBones() {
    Shaper s;
    for (int k = 0; k < 2; ++k) { const float x = k ? 1.0f : -1.0f; s.c.leg(k, {x * 0.115f, 0.430f, -0.200f}, {x * 0.108f, 0, -0.215f}, 0.215f, 0.235f, {0, 0, 1}), s.c.leg(k + 2, {x * 0.108f, 0.440f, 0.225f}, {x * 0.105f, 0, 0.275f}, 0.205f, 0.268f, {0, 0, -1}); }
    s.c.legs = 4, s.c.neck = {0, 0.500f, -0.255f}, s.c.head = {0, 0.665f, -0.340f}, s.c.tail = {0, 0.510f, 0.300f}, s.c.tail2 = {0, 0.430f, 0.420f}, s.rr = 0.05f, s.soft = 0.03f;
    return s;
}
void ironDog(Mesh& m, int f, const Shaper& s) {
    const Vec3 copper{0.185f, 0.080f, 0.042f}, bronze{0.235f, 0.150f, 0.062f}, steel{0.115f, 0.110f, 0.102f}, dark{0.030f, 0.029f, 0.028f};
    const int n = f == 0 ? 20 : f == 1 ? 12 : 7;
    const float cell = 0.0080f * kFiner[f];
    const auto barrel = [](Vec3 p) { float d = cap(p, {0, 0.455f, -0.180f}, {0, 0.470f, 0.040f}, 0.125f, 0.108f); return join(d, cap(p, {0, 0.470f, 0.040f}, {0, 0.470f, 0.215f}, 0.090f, 0.105f), 0.05f); };
    const auto worn = [](Vec3 c, Vec3 p) { const float a = grain(p, 11.0f), b = grain(p, 60.0f); return mix(c * (0.62f + 0.65f * a), Vec3{0.075f, 0.085f, 0.078f}, 0.45f * smoothstep(0.62f, 0.85f, a) + 0.15f * b); };
    const auto rivet = [&](Vec3 p, Vec3 out) { if (f) return; m.layer = 0, m.of(Metal, steel * 0.9f), m.blob(p + normalize(out) * 0.002f, {0.0062f, 0.0062f, 0.0062f}, 4, 7); };
    // within: a dark keel, and the ribs about it
    s.hard(m, CBody, [&] {
        m.layer = 0, m.of(Metal, dark), m.tube({{0, 0.460f, -0.250f}, {0, 0.458f, -0.100f}, {0, 0.475f, 0.060f}, {0, 0.475f, 0.260f}}, {0.075f, 0.082f, 0.066f, 0.070f}, n), m.layer = 0, m.of(Metal, steel);
        for (int k = 0; k < 8; ++k) { const float z = -0.110f + 0.034f * static_cast<float>(k), r = lerp(0.123f, 0.100f, static_cast<float>(k) / 7.0f); for (const float x : {-1.0f, 1.0f}) m.tube({{x * r * 0.62f, 0.462f + r * 0.76f, z - 0.010f}, {x * r * 0.98f, 0.468f, z}, {x * r * 0.62f, 0.460f - r * 0.78f, z + 0.012f}}, {0.0085f, 0.0085f, 0.0070f}, f ? 4 : 7, false); }
        for (const float x : {-1.0f, 1.0f}) m.rod({x * 0.045f, 0.360f, -0.12f}, {x * 0.045f, 0.392f, 0.17f}, 0.0095f, n / 2);
    });
    // the plates
    const auto shell = [&](Vec3 p, float out, float thick) { const float d = barrel(p) - out; return std::abs(d) - thick; };
    s.skin(m, Copper, {-0.17f, 0.42f, -0.16f}, {0.17f, 0.64f, 0.17f}, cell, [&](Vec3 p) { return both(shell(p, 0.012f, 0.0060f), std::max({0.485f + 0.10f * std::abs(p.z - 0.01f) - p.y, -0.115f - p.z, p.z - 0.135f}), 0.006f); }, [&](Vec3 p, Vec3, int) { return Paint{worn(copper, p), 1, 1.0f}; }, CBody);
    s.skin(m, Copper, {-0.19f, 0.27f, -0.35f}, {0.19f, 0.66f, -0.07f}, cell, [&](Vec3 p) { return both(shell(p, 0.016f, 0.0068f), std::max(p.z + 0.095f + 0.25f * (0.47f - p.y), -0.335f - p.z), 0.006f); }, [&](Vec3 p, Vec3, int) { return Paint{worn(p.y > 0.47f || p.z > -0.2f ? bronze : copper, p), 1, 1.0f}; }, CBody);
    s.skin(m, Copper, {-0.18f, 0.40f, 0.09f}, {0.18f, 0.64f, 0.37f}, cell, [&](Vec3 p) { return both(shell(p, 0.015f, 0.0066f), std::max(0.118f + 0.35f * std::max(0.50f - p.y, 0.0f) - p.z, 0.445f - p.y), 0.006f); }, [&](Vec3 p, Vec3, int) { return Paint{worn(copper * 1.1f, p), 1, 1.0f}; }, CBody);
    s.hard(m, CBody, [&] {
        for (int k = 0; k < 7; ++k) for (const float x : {-1.0f, 1.0f}) { const float z = -0.095f + 0.034f * static_cast<float>(k); rivet({x * 0.128f, 0.506f, z}, {x, 0.3f, 0}); rivet({x * 0.118f, 0.545f, -0.245f + 0.040f * static_cast<float>(k % 4)}, {x, 0.8f, 0}); }
        m.layer = 0, m.of(Metal, bronze), m.at = move(0, 0.590f, -0.05f), m.lathe({{0.022f, 0.0f}, {0.022f, 0.012f}, {0.014f, 0.016f}, {0.014f, 0.026f}, {0.0f, 0.027f}}, n);
    });
    // the neck: dark hoses, a collar with its tag
    { const std::size_t a = m.v.size();
      m.layer = 0, m.of(Metal, dark * 1.6f); for (int k = 0; k < (f ? 5 : 9); ++k) { const float w = kTau * static_cast<float>(k) / (f ? 5.0f : 9.0f); m.tube({{0.066f * std::cos(w), 0.500f + 0.045f * std::sin(w), -0.245f}, {0.050f * std::cos(w), 0.590f + 0.034f * std::sin(w), -0.300f + 0.020f * std::sin(w)}, {0.044f * std::cos(w), 0.665f + 0.026f * std::sin(w), -0.325f}}, {0.017f, 0.014f, 0.014f}, f ? 4 : 7); }
      s.hang(m, a); }
    s.skin(m, Copper, {-0.12f, 0.50f, -0.39f}, {0.12f, 0.73f, -0.20f}, cell, [&](Vec3 p) { const float d = cap(p, {0, 0.52f, -0.250f}, {0, 0.665f, -0.325f}, 0.088f, 0.068f), t = dot(p - Vec3{0, 0.52f, -0.25f}, normalize(Vec3{0, 0.145f, -0.075f})); return both(std::abs(d) - 0.0055f, std::max({-0.004f - (p.z + 0.5f * p.y + 0.0f) * 0.0f - t, t - 0.135f, -0.30f + 0.0f - (p.z + 0.52f * (p.y - 0.52f)) * 1.0f}), 0.005f); }, [&](Vec3 p, Vec3, int) { return Paint{worn(copper, p), 1, 1.0f}; });
    s.hard(m, CNeck, [&] { m.at = move(0, 0.548f, -0.263f) * turnX(0.47f), m.of(Dress, {0.105f, 0.055f, 0.028f}), m.layer = 7, m.lathe({{0.094f, -0.016f}, {0.101f, -0.014f}, {0.100f, 0.014f}, {0.092f, 0.016f}, {0.092f, -0.016f}}, n + 6), m.layer = 0, m.layer = 0, m.of(Metal, bronze), m.crate({0, 0, -0.103f}, {0.030f, 0.034f, 0.006f}), m.tube({{0, -0.018f, -0.105f}, {0, -0.040f, -0.112f}}, {0.003f, 0.003f}, 5), m.crate({0, -0.060f, -0.112f}, {0.020f, 0.034f, 0.004f}); });
    // the head
    const auto skull = [](Vec3 p) {
        const Vec3 q{std::abs(p.x), p.y, p.z};
        float d = ell(p - Vec3{0, 0.700f, -0.365f}, {0.074f, 0.066f, 0.080f});
        d = join(d, cap(p, {0, 0.688f, -0.410f}, {0, 0.668f, -0.520f}, 0.050f, 0.034f), 0.030f);
        d = join(d, cap(q, {0.018f, 0.728f, -0.410f}, {0.052f, 0.724f, -0.395f}, 0.014f, 0.013f), 0.012f);
        d = cut(d, length(q - Vec3{0.045f, 0.703f, -0.437f}) - 0.0225f, 0.005f);
        return d;
    };
    s.skin(m, Copper, {-0.10f, 0.61f, -0.57f}, {0.10f, 0.79f, -0.27f}, 0.0048f * kFiner[f], [&](Vec3 p) { float d = std::max(skull(p), 0.648f + 0.10f * (p.z + 0.52f) - p.y); d = std::max(d, 0.0016f - std::abs(p.x) - (p.y < 0.70f || p.z < -0.44f ? 1.0f : 0.0f) - (skull(p) < -0.004f ? 1.0f : 0.0f)); return d; }, [&](Vec3 p, Vec3, int) { return Paint{worn(bronze, p), 1, 1.0f}; }, CHead);
    s.skin(m, Copper, {-0.08f, 0.58f, -0.54f}, {0.08f, 0.68f, -0.30f}, 0.0052f * kFiner[f], [&](Vec3 p) { return std::max(cap(p, {0, 0.655f, -0.360f}, {0, 0.612f, -0.500f}, 0.046f, 0.026f), p.y - 0.652f - 0.32f * (p.z + 0.36f)); }, [&](Vec3 p, Vec3 q, int) { return Paint{q.y > 0.7f ? dark : worn(bronze * 0.85f, p), 1, 1.0f}; }, CHead);
    s.hard(m, CHead, [&] {
        for (const float x : {-1.0f, 1.0f}) {
            m.at = move(x * 0.045f, 0.703f, -0.430f) * turnY(x * 0.32f) * turnX(-kPi * 0.5f);
            m.layer = 0, m.of(Metal, dark * 1.5f), m.lathe({{0.0215f, 0.0f}, {0.0215f, 0.013f}, {0.0165f, 0.015f}, {0.0165f, 0.004f}}, n), m.of(Eye, {0.012f, 0.012f, 0.014f}), m.layer = 1, m.blob({0, 0.004f, 0}, {0.0160f, 0.0105f, 0.0160f}, 7, n), m.layer = 0, m.of(Glow, {1.0f, 0.62f, 0.25f}), m.blob({0, 0.0125f, 0}, {0.0030f, 0.0024f, 0.0030f}, 4, 6);
            m.at = move(x * 0.071f, 0.672f, -0.352f) * turnZ(-x * kPi * 0.5f), m.layer = 0, m.of(Metal, steel), m.lathe({{0.027f, 0.0f}, {0.027f, 0.010f}, {0.018f, 0.013f}, {0.017f, 0.008f}, {0.009f, 0.008f}, {0.008f, 0.014f}, {0.0f, 0.014f}}, n), m.at = Xf{};
            // the ears: thin cones, hollow in front
            const auto earAt = [&](float out) { std::vector<std::vector<Vec3>> e; for (int k = 0; k < 7; ++k) { const float t = static_cast<float>(k) / 6.0f, wide = (0.034f + out) * std::sqrt(std::max(1.0f - t * t, 0.0f)) * (1.0f - 0.25f * t) + 0.001f; std::vector<Vec3> r; for (int q = 0; q <= 8; ++q) { const float w = lerp(-1.45f, 1.45f, static_cast<float>(q) / 8.0f) + x * 0.35f; r.push_back({x * (0.044f + 0.024f * t) + wide * std::sin(w), 0.738f + 0.112f * t, -0.352f + 0.012f * t + 0.8f * wide * std::cos(w)}); } e.push_back(r); } return e; };
            m.layer = 1, m.of(Copper, bronze * 0.95f), m.sheet(earAt(0.0022f), false, false), m.of(Copper, bronze * 0.45f), m.ao = 0.7f, m.sheet(earAt(0.0f), false, true), m.ao = 1.0f;
            if (!f) for (int k = 0; k < 4; ++k) m.layer = 0, m.of(Metal, steel * 1.5f), m.tube({{x * (0.028f - 0.002f * static_cast<float>(k)), 0.644f - 0.004f * static_cast<float>(k & 1), -0.485f + 0.024f * static_cast<float>(k)}, {x * (0.028f - 0.002f * static_cast<float>(k)), 0.632f, -0.486f + 0.024f * static_cast<float>(k)}}, {0.0036f, 0.0008f}, 5);
        }
        m.layer = 0, m.of(Metal, dark * 0.8f), m.blob({0, 0.683f, -0.548f}, {0.0195f, 0.0150f, 0.0145f}, 7, n);
        for (int k = 0; k < 5; ++k) rivet({0.0f, 0.716f - 0.006f * static_cast<float>(k), -0.430f - 0.020f * static_cast<float>(k)}, {0, 1, -0.2f});
    });
    // the legs: a disc at each joint, a plate over a piston, a paw with claws
    for (int k = 0; k < 4; ++k) {
        const std::size_t i = static_cast<std::size_t>(k);
        const float x = k & 1 ? 1.0f : -1.0f; const bool hind = k > 1;
        const Vec3 h = s.c.hip[i], c = s.c.knee[i], e = s.c.foot[i], u = normalize(c - h), w = normalize(e - c);
        const auto joint = [&](Vec3 p, float r) { m.at = move(p) * turnZ(-x * kPi * 0.5f), m.layer = 0, m.of(Metal, steel), m.lathe({{0.0f, -0.032f}, {r * 0.8f, -0.032f}, {r, -0.022f}, {r, 0.020f}, {r * 0.86f, 0.028f}, {r * 0.70f, 0.028f}, {r * 0.66f, 0.022f}, {r * 0.40f, 0.022f}, {r * 0.36f, 0.030f}, {0.0f, 0.031f}}, n), m.at = Xf{}; };
        s.hard(m, CThigh + k, [&] { joint(h + Vec3{x * 0.020f, 0, 0}, hind ? 0.062f : 0.056f), m.layer = 0, m.of(Metal, dark * 1.8f), m.tube({h, c}, {0.026f, 0.020f}, n / 2 + 2); });
        s.skin(m, Copper, h - Vec3{0.09f, 0.26f, 0.12f}, h + Vec3{0.09f, 0.08f, 0.12f}, cell * 0.85f, [&](Vec3 p) { const float d = cap(p, h + u * 0.030f, c - u * 0.030f, hind ? 0.058f : 0.048f, 0.034f), t = dot(p - h, u); return both(std::max(d, -(d + 0.011f)), std::max({0.050f - t, t - s.c.l1[i] + 0.040f, -(p.x - h.x) * x - 0.016f}), 0.005f); }, [&](Vec3 p, Vec3, int) { return Paint{worn(copper, p), 1, 1.0f}; }, CThigh + k);
        s.hard(m, CShin + k, [&] {
            joint(c + Vec3{x * 0.006f, 0, 0}, 0.034f);
            const Vec3 a = c + w * 0.02f, b{e.x, 0.055f, e.z + (hind ? 0.018f : 0.010f)};
            m.layer = 0, m.of(Metal, steel), m.tube({a, lerp(a, b, 0.5f), b}, {0.015f, 0.018f, 0.014f}, n / 2 + 2), m.layer = 0, m.of(Metal, steel * 1.4f), m.rod(a + Vec3{0, 0, 0.022f}, b + Vec3{0, 0.02f, 0.018f}, 0.0060f, n / 3 + 2);
            joint({b.x, b.y + 0.004f, b.z}, 0.0215f);
            m.layer = 1, m.of(Copper, copper * 0.9f); for (int t = 0; t < 3; ++t) { const float o = (static_cast<float>(t) - 1.0f) * 0.021f; m.blob({b.x + o, 0.020f, e.z - 0.030f - (t == 1 ? 0.008f : 0.0f)}, {0.0125f, 0.0185f, 0.032f}, f ? 5 : 8, f ? 6 : 10); if (f < 2) m.layer = 0, m.of(Metal, dark * 1.6f), m.tube({{b.x + o, 0.018f, e.z - 0.058f - (t == 1 ? 0.008f : 0.0f)}, {b.x + o, 0.004f, e.z - 0.078f - (t == 1 ? 0.008f : 0.0f)}}, {0.0058f, 0.0012f}, 6), m.layer = 1, m.of(Copper, copper * 0.9f); }
            m.blob({b.x, 0.026f, e.z + 0.004f}, {0.031f, 0.025f, 0.030f}, f ? 5 : 8, f ? 7 : 12);
        });
        s.skin(m, Copper, lerp(c, e, 0.5f) - Vec3{0.06f, 0.14f, 0.10f}, lerp(c, e, 0.5f) + Vec3{0.06f, 0.14f, 0.10f}, cell * 0.85f, [&](Vec3 p) { const Vec3 b{e.x, 0.055f, e.z + (hind ? 0.018f : 0.010f)}, v = normalize(b - c); const float d = cap(p, c, b, 0.034f, 0.026f), t = dot(p - c, v); return both(std::max(d, -(d + 0.009f)), std::max({0.036f - t, t - 0.120f, (p.z - lerp(c, b, saturate(t / 0.2f)).z) - 0.004f}), 0.005f); }, [&](Vec3 p, Vec3, int) { return Paint{worn(copper, p), 1, 1.0f}; }, CShin + k);
    }
    {   // the tail, ring by ring
        const std::size_t a = m.v.size();
        for (int k = 0; k < 11; ++k) { const float t = static_cast<float>(k) / 10.0f, r = 0.0185f - 0.0105f * t; const auto on = [&](float q) { return q < 0.5f ? lerp(s.c.tail, s.c.tail2, q * 2.0f) + Vec3{0, 0.018f * std::sin(q * kTau), 0} : lerp(s.c.tail2, Vec3{0, 0.420f, 0.555f}, q * 2.0f - 1.0f); }; const Vec3 p = on(t * 0.95f), q = on(t * 0.95f + 0.040f); m.layer = 1, m.of(Copper, copper * (k & 1 ? 0.8f : 1.05f)), m.rod(p, q, r, n / 2 + 2); m.layer = 0, m.of(Metal, dark * 1.5f), m.rod(q, on(std::min(t * 0.95f + 0.055f, 1.0f)), r * 0.72f, n / 3 + 3); }
        s.hang(m, a);
    }
}

// ---- the steppe ox ----
Shaper oxBones() {
    Shaper s;
    for (int k = 0; k < 2; ++k) { const float x = k ? 1.0f : -1.0f; s.c.leg(k, {x * 0.205f, 0.860f, -0.560f}, {x * 0.200f, 0, -0.590f}, 0.430f, 0.455f, {0, 0, -1}), s.c.leg(k + 2, {x * 0.205f, 0.880f, 0.620f}, {x * 0.195f, 0, 0.720f}, 0.430f, 0.500f, {0, 0, -1}); }
    s.c.legs = 4, s.c.neck = {0, 1.140f, -0.780f}, s.c.head = {0, 1.260f, -1.180f}, s.c.tail = {0, 1.270f, 0.865f}, s.c.tail2 = {0, 0.980f, 0.905f}, s.rr = 0.085f, s.soft = 0.10f;
    return s;
}
void ox(Mesh& m, int f, const Shaper& s) {
    const auto body = [&](Vec3 p) {
        const Vec3 q{std::abs(p.x), p.y, p.z};
        float d = join(cap(p, {0, 0.985f, -0.480f}, {0, 0.930f, 0.080f}, 0.300f, 0.335f), cap(p, {0, 0.930f, 0.080f}, {0, 1.020f, 0.610f}, 0.335f, 0.275f), 0.16f);
        d = join(d, ell(p - Vec3{0, 1.270f, -0.490f}, {0.120f, 0.150f, 0.300f}), 0.16f);                                                    // the hump over the shoulders
        d = join(d, cap(p, {0, 1.240f, -0.30f}, {0, 1.265f, 0.760f}, 0.070f, 0.060f), 0.13f);                                                // the back
        d = join(d, ell(q - Vec3{0.225f, 1.180f, 0.650f}, {0.060f, 0.070f, 0.130f}), 0.09f);                                                  // the hip bones
        d = join(d, cap(p, {0, 1.080f, -0.700f}, {0, 1.245f, -1.090f}, 0.225f, 0.135f), 0.12f);
        d = join(d, ell(p - Vec3{0, 0.860f, -0.800f}, {0.034f, 0.190f, 0.240f}), 0.10f);                                     // what hangs under the neck
        d = join(d, ell(q - Vec3{0.185f, 0.900f, -0.560f}, {0.120f, 0.260f, 0.200f}), 0.10f), d = join(d, ell(q - Vec3{0.170f, 0.920f, 0.640f}, {0.145f, 0.300f, 0.235f}), 0.11f);
        for (int k : {1, 3}) {
            const std::size_t i = static_cast<std::size_t>(k);
            const Vec3 h = s.c.hip[i], c = s.c.knee[i], e = s.c.foot[i];
            const float hock = k == 3 ? 0.085f : 0.0f;
            d = join(d, cap(q, h, c, 0.125f, k == 3 ? 0.082f : 0.072f), 0.06f);
            const Vec3 mid{e.x, 0.42f * (k == 3 ? 1.0f : 0.0f) + 0.10f * (k == 1 ? 1.0f : 0.0f), e.z + hock};
            if (k == 3) d = join(d, cap(q, c, mid, 0.080f, 0.052f), 0.04f), d = join(d, cap(q, mid, {e.x, 0.085f, e.z}, 0.050f, 0.040f), 0.03f);
            else d = join(d, cap(q, c, {e.x, 0.085f, e.z}, 0.062f, 0.042f), 0.04f), d = join(d, ell(q - c, {0.066f, 0.075f, 0.066f}), 0.03f);
            d = join(d, ell(q - Vec3{e.x, 0.105f, e.z - 0.006f}, {0.056f, 0.045f, 0.060f}), 0.03f);
        }
        // the head: long, broad between the horns
        d = join(d, cap(p, {0, 1.300f, -1.150f}, {0, 1.165f, -1.360f}, 0.138f, 0.108f), 0.06f), d = join(d, cap(p, {0, 1.165f, -1.360f}, {0, 1.050f, -1.500f}, 0.100f, 0.090f), 0.05f);
        d = join(d, ell(p - Vec3{0, 1.030f, -1.520f}, {0.102f, 0.080f, 0.070f}), 0.03f), d = join(d, ell(q - Vec3{0.090f, 1.285f, -1.255f}, {0.030f, 0.024f, 0.045f}), 0.03f);
        d = cut(d, ell(q - Vec3{0.050f, 1.050f, -1.588f}, {0.016f, 0.022f, 0.022f}), 0.012f), d = cut(d, cap(q, {0, 0.985f, -1.59f}, {0.102f, 0.998f, -1.47f}, 0.003f, 0.003f), 0.010f);
        const Vec3 e = q - Vec3{0.215f, 1.315f, -1.135f};
        d = join(d, ell({e.x, e.y + 0.25f * e.x, e.z - 0.2f * e.x}, {0.110f, 0.042f, 0.018f}), 0.03f);
        return d - 0.006f * (grain(p, 32.0f) - 0.5f) - 0.0016f * std::sin(p.z * 46.0f) * smoothstep(-0.35f, -0.15f, p.z) * smoothstep(0.40f, 0.20f, p.z) * smoothstep(1.15f, 1.0f, p.y);
    };
    const auto tint = [](Vec3 p, Vec3 n, int) {
        const float a = grain(p, 7.0f), b = grain(p, 95.0f);
        Vec3 c = mix({0.096f, 0.090f, 0.081f}, {0.150f, 0.141f, 0.127f}, a);
        c = mix(c, {0.036f, 0.033f, 0.030f}, 0.75f * smoothstep(-0.42f, -0.70f, p.z) * smoothstep(1.30f, 1.0f, p.y) * smoothstep(-1.15f, -0.95f, p.z) + 0.55f * smoothstep(0.45f, 0.20f, p.y) + 0.35f * smoothstep(0.55f, 0.85f, p.z) * smoothstep(1.2f, 0.7f, p.y));
        if (p.z < -1.10f) { c = mix(c, {0.030f, 0.027f, 0.025f}, 0.8f * smoothstep(0.010f, 0.000f, length(Vec3{std::abs(p.x), p.y, p.z} - Vec3{0.118f, 1.262f, -1.262f}) - 0.024f)); c = mix(c, {0.215f, 0.200f, 0.178f}, smoothstep(-1.38f, -1.43f, p.z) * smoothstep(-1.51f, -1.47f, p.z)), c = mix(c, {0.030f, 0.026f, 0.025f}, smoothstep(-1.505f, -1.540f, p.z)); }
        (void)n;
        return Paint{c * (0.80f + 0.40f * b), 0, 1.0f};
    };
    s.skin(m, Fleece, {-0.46f, 0.06f, -1.12f}, {0.46f, 1.50f, 1.02f}, 0.0230f * kFiner[f], [&](Vec3 p) { return std::max(body(p), -1.085f - p.z); }, tint);
    s.skin(m, Fleece, {-0.36f, 0.92f, -1.68f}, {0.36f, 1.47f, -1.06f}, 0.0110f * kFiner[f], [&](Vec3 p) { return std::max(body(p), p.z + 1.080f); }, tint);
    const int n = f == 0 ? 16 : f == 1 ? 9 : 6;
    s.hard(m, CHead, [&] {
        for (const float x : {-1.0f, 1.0f}) {      // the long horns
            std::vector<Vec3> p; std::vector<float> r;
            for (int k = 0; k <= 12; ++k) { const float t = static_cast<float>(k) / 12.0f; p.push_back({x * (0.095f + 0.290f * std::sin(t * 1.95f)), 1.385f - 0.020f * std::sin(t * 3.1f) + 0.400f * t * t, -1.150f - 0.130f * std::sin(t * 2.4f)}), r.push_back(0.044f * std::pow(1.0f - 0.95f * t, 0.75f)); }
            m.of(Plain, {0.225f, 0.190f, 0.135f}); const std::size_t a = m.v.size(); m.tube(p, r, n);
            for (std::size_t k = a; k < m.v.size(); ++k) { const float t = smoothstep(1.54f, 1.74f, m.v[k].at.y); for (int e = 0; e < 3; ++e) m.v[k].tint[e] = static_cast<std::uint8_t>(static_cast<float>(m.v[k].tint[e]) * (1.0f - 0.72f * t)); }
            if (f < 2) m.of(Eye, {0.020f, 0.012f, 0.008f}), m.layer = 1, m.blob({x * 0.1170f, 1.262f, -1.262f}, {0.0150f, 0.0190f, 0.0220f}, 7, 10), m.layer = 0;
        }
    });
    for (int k = 0; k < 4; ++k) {      // hooves; and at the joint the one thing about it that was made
        const std::size_t i = static_cast<std::size_t>(k); const Vec3 e = s.c.foot[i], c = s.c.knee[i];
        s.hard(m, CShin + k, [&] {
            m.of(Plain, {0.030f, 0.025f, 0.021f}); for (const float o : {-0.026f, 0.026f}) m.at = move(e.x + o, 0, e.z - 0.012f), m.lathe({{0.0f, 0.0f}, {0.037f, 0.0f}, {0.030f, 0.075f}, {0.0f, 0.082f}}, n, 0.80f, 1.55f);
            if (f < 2) {
                const Vec3 steel{0.080f, 0.075f, 0.068f}, rust{0.105f, 0.060f, 0.035f}; const float o = c.x > 0.0f ? 1.0f : -1.0f, w = k > 1 ? 0.074f : 0.062f;
                const auto disc = [&](Vec3 p, float r) { m.at = move(p) * turnZ(-o * kPi * 0.5f), m.of(Metal, steel), m.lathe({{r, -0.020f}, {r, 0.010f}, {r * 0.84f, 0.018f}, {r * 0.70f, 0.018f}, {r * 0.66f, 0.010f}, {r * 0.40f, 0.010f}, {r * 0.36f, 0.020f}, {0.0f, 0.021f}}, n + 4), m.at = Xf{}; };
                disc(c + Vec3{o * w, 0, 0}, 0.046f), disc(lerp(c, e, 0.80f) + Vec3{o * 0.042f, 0, k > 1 ? 0.020f : 0.0f}, 0.030f);
                const Vec3 a = c + Vec3{o * (w + 0.004f), -0.045f, 0}, b = lerp(c, e, 0.76f) + Vec3{o * 0.048f, 0, k > 1 ? 0.022f : 0.0f}, bow{0, 0, k > 1 ? 0.050f : 0.0f};
                m.of(Metal, steel * 1.1f), m.tube({a, lerp(a, b, 0.5f) + bow, b}, {0.026f, 0.021f, 0.018f}, n / 2 + 3, true, 0.45f), m.of(Metal, rust), m.rod(a + Vec3{0, 0, -0.030f}, b + Vec3{0, 0.03f, -0.022f}, 0.0075f, 6);
            }
        });
    }
    if (f < 2) for (int k = 0; k < 4; ++k) { const Vec3 h = s.c.hip[static_cast<std::size_t>(k)]; const float o = h.x > 0.0f ? 1.0f : -1.0f, r = k > 1 ? 0.062f : 0.050f; s.hard(m, CThigh + k, [&] { m.at = move(h + Vec3{o * (k > 1 ? 0.112f : 0.106f), k > 1 ? 0.06f : -0.02f, 0}) * turnZ(-o * kPi * 0.5f), m.of(Metal, {0.080f, 0.075f, 0.068f}), m.lathe({{r, -0.05f}, {r, 0.008f}, {r * 0.86f, 0.016f}, {r * 0.74f, 0.016f}, {r * 0.70f, 0.008f}, {r * 0.34f, 0.008f}, {r * 0.30f, 0.018f}, {0.0f, 0.019f}}, n + 6); }); }
    { const std::size_t a = m.v.size(); m.of(Fleece, {0.110f, 0.103f, 0.092f}), m.tube({{0, 1.255f, 0.845f}, {0, 1.14f, 0.900f}, s.c.tail2, {0, 0.72f, 0.895f}}, {0.040f, 0.030f, 0.020f, 0.017f}, n), m.of(Fleece, {0.028f, 0.025f, 0.022f}), m.tube({{0, 0.74f, 0.895f}, {0, 0.60f, 0.90f}, {0, 0.44f, 0.895f}}, {0.022f, 0.045f, 0.008f}, n), s.hang(m, a); }
    if (f < 2) s.hard(m, CHead, [&] {      // the halter
        m.of(Dress, {0.075f, 0.036f, 0.018f}), m.layer = 7;
        for (const float z : {-1.405f, -1.235f}) { std::vector<Vec3> p; for (int k = 0; k <= 20; ++k) { const float a = kTau * static_cast<float>(k) / 20.0f; const Vec3 o{0, z < -1.3f ? 1.115f : 1.235f, z}, d{std::cos(a), 0.86f * std::sin(a), 0.5f * std::sin(a)}; float far_ = 0.03f; for (int q = 0; q < 20; ++q) { const float e = body(o + d * far_); if (e > 0.004f) break; far_ += std::max((0.004f - e) * 0.7f, 0.002f); } p.push_back(o + d * far_); } m.tube(p, std::vector<float>(p.size(), 0.013f), 6, false, 0.45f); }
    });
    // the yoke over its neck, and the straps
    s.hard(m, CBody, [&] {
        m.of(Wood, {0.150f, 0.092f, 0.048f}), m.tube({{-0.62f, 1.425f, -0.900f}, {-0.30f, 1.470f, -0.900f}, {0, 1.455f, -0.900f}, {0.30f, 1.470f, -0.900f}, {0.62f, 1.425f, -0.900f}}, {0.040f, 0.046f, 0.046f, 0.046f, 0.040f}, n), m.of(Dress, {0.075f, 0.036f, 0.018f}), m.layer = 7;
        const auto around = [&](float z, float lean, float out, float r, float flat) { std::vector<Vec3> p; for (int k = 0; k <= 28; ++k) { const float a = kTau * static_cast<float>(k) / 28.0f; const Vec3 d{std::cos(a), std::sin(a), 0}; Vec3 o{0, 1.08f, z}; float far_ = 0.05f; for (int q = 0; q < 24; ++q) { const Vec3 at{o.x + d.x * far_, o.y + d.y * far_, z + lean * d.y * far_}; const float e = body(at); if (e > out) break; far_ += std::max((out - e) * 0.7f, 0.002f); } p.push_back({o.x + d.x * far_, o.y + d.y * far_, z + lean * d.y * far_}); } m.tube(p, std::vector<float>(p.size(), r), f ? 5 : 9, false, flat); };
        around(-0.800f, -0.30f, 0.020f, 0.036f, 1.0f), around(-0.300f, 0.0f, 0.006f, 0.030f, 0.30f);
    });
}
}  // namespace

void makeBeasts(Library& l) {
    struct Kind { Shaper s; std::function<void(Mesh&, int, const Shaper&)> f; float see, near_, far_; Creature* to; };
    std::vector<Kind> all;
    l.cats.resize(4), l.birds.resize(4);
    for (int k = 0; k < 4; ++k) all.push_back({catBones(), [k](Mesh& m, int f, const Shaper& s) { cat(m, f, k, s); }, 160.0f, 4.5f, 16.0f, &l.cats[static_cast<std::size_t>(k)]});
    for (int k = 0; k < 3; ++k) all.push_back({birdBones(), [k](Mesh& m, int f, const Shaper& s) { bird(m, f, k, s); }, 170.0f, 4.5f, 16.0f, &l.birds[static_cast<std::size_t>(k)]});
    all.push_back({chickBones(), [](Mesh& m, int f, const Shaper& s) { chick(m, f, s); }, 70.0f, 2.5f, 8.0f, &l.birds[3]});
    all.push_back({ironBones(), [](Mesh& m, int f, const Shaper& s) { ironDog(m, f, s); }, 320.0f, 7.0f, 26.0f, &l.ironDog});
    all.push_back({oxBones(), [](Mesh& m, int f, const Shaper& s) { ox(m, f, s); }, 1500.0f, 14.0f, 50.0f, &l.oxen});
    std::vector<Model> made(all.size());
    std::atomic<std::size_t> next{0};
    const auto work = [&] { for (std::size_t k; (k = next++) < all.size() * 3;) { const std::size_t q = k % all.size(); all[q].f(made[q].lod[k / all.size()], static_cast<int>(k / all.size()), all[q].s); } };
    std::vector<std::thread> t;
    for (int k = 0; k < 7; ++k) t.emplace_back(work);
    work();
    for (std::thread& e : t) e.join();
    for (std::size_t k = 0; k < all.size(); ++k) { made[k].see = all[k].see, made[k].reach[0] = all[k].near_, made[k].reach[1] = all[k].far_; *all[k].to = all[k].s.c, all[k].to->done(), all[k].to->model = keep(l, std::move(made[k])); }
}

}  // namespace lany
