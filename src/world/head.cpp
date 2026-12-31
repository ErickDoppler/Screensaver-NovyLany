// The one head: GNM Head (Google, Apache License 2.0; docs/Models-CREDITS.md and docs/licences/GNM-Apache-2.0.txt), refitted to this
// game by tools/gnm/convert.py into world/gnmhead.bin, which is built into the program. docs/FACES.md.
#include "world/head.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <thread>

extern "C" const unsigned char lanyHeadData[], lanyHeadEnd[];

namespace lany {
using mc::smoothstep; using mc::lerp; using mc::kTau; using mc::kPi;

const char* const kIdentityName[kIdentity] = {"woman", "child", "old man", "old woman", "head width", "head height", "head depth", "forehead height", "forehead width", "temples", "face length", "midface length",
    "cheekbone width", "cheekbone prominence", "cheek fullness", "lower cheek fullness", "jaw width", "jaw angle", "chin width", "chin height", "chin projection",
    "eye size", "eye spacing", "eye depth", "eye slant", "socket depth", "upper lid", "lower lid", "brow ridge", "brow height",
    "nose length", "nose width", "bridge height", "bridge curve", "tip projection", "tip width", "tip turned up", "nostril width",
    "mouth width", "upper lip", "lower lip", "cupid's bow", "mouth projection", "philtrum length", "mouth curve",
    "ear size", "ear projection", "ear angle", "earlobe", "nasolabial fold", "chin dimple", "neck",
    "likeness 1", "likeness 2", "likeness 3", "likeness 4", "likeness 5", "likeness 6", "likeness 7", "likeness 8", "likeness 9", "likeness 10", "likeness 11", "likeness 12"};
const char* const kExpressionName[kExpression] = {"blink L", "blink R", "squint L", "squint R", "widen L", "widen R", "lids down", "brow up L", "brow up R", "brow down L", "brow down R", "inner brow up", "brows together", "nose wrinkle",
    "smile L", "smile R", "frown L", "frown R", "corner out L", "corner out R", "lips open", "lips close", "upper lip up", "lower lip down", "lips pressed", "pucker", "cheek up L", "cheek up R", "cheeks puffed", "cheeks sucked",
    "jaw open", "jaw left", "jaw right"};

void turnsOf(const HeadShape& h, const std::vector<Vec3>& at, std::vector<Vec3>& n) {
    n.assign(at.size(), Vec3{0, 0, 0});
    const auto& t = h.net[0];
    for (std::size_t k = 0; k + 2 < t.size(); k += 3) { const Vec3 a = at[t[k]], c = cross(at[t[k + 1]] - a, at[t[k + 2]] - a); n[t[k]] = n[t[k]] + c, n[t[k + 1]] = n[t[k + 1]] + c, n[t[k + 2]] = n[t[k + 2]] + c; }
    for (Vec3& e : n) { const float l = length(e); e = l > 1e-14f ? e * (1.0f / l) : Vec3{0, 0, -1}; }
}

void shapeOf(const HeadShape& h, const Identity& who, const Identity& uneven, std::vector<Vec3>& at) {
    at = h.at;
    std::vector<float> side(at.size());
    for (std::size_t k = 0; k < at.size(); ++k) side[k] = 2.0f * smoothstep(-0.008f, 0.008f, h.at[k].x) - 1.0f;
    for (std::size_t t = 0; t < kIdentity; ++t) {
        const float w = who[t], u = uneven[t];
        if (w == 0.0f && u == 0.0f) continue;
        const std::vector<Vec3>& d = h.identity[t];
        for (std::size_t k = 0; k < at.size(); ++k) at[k] = at[k] + d[k] * (w + u * side[k]);
    }
}

namespace {
struct Reader {
    const unsigned char* p;
    template <class T> T one() { T v; std::memcpy(&v, p, sizeof v), p += sizeof v; return v; }
};
constexpr int kWarpRound = 48, kWarpUp = 24;
}  // namespace

void HeadShape::make() {
    Reader r{lanyHeadData};
    r.p += 4;      // "GNMH"
    const auto total = r.one<std::uint32_t>();
    r.one<std::uint32_t>();
    std::uint32_t tris[3];
    for (auto& t : tris) t = r.one<std::uint32_t>();
    at.resize(total), corner.assign(total, {}), twin.resize(total);
    for (Vec3& v : at) v.x = r.one<float>(), v.y = r.one<float>(), v.z = r.one<float>();
    for (HeadCorner& c : corner) {
        c.part = r.one<std::uint8_t>();
        for (float* f : {&c.lip, &c.blush, &c.shaved, &c.thin, &c.shade}) *f = static_cast<float>(r.one<std::uint8_t>()) / 255.0f;
    }
    r.p += (4 - total * 6 % 4) % 4;
    for (int& t : twin) t = r.one<std::int32_t>();
    for (std::size_t s = 0; s < 3; ++s) {
        net[s].resize(tris[s] * 3);
        for (auto& i : net[s]) i = r.one<std::uint32_t>();
    }
    for (int& m : mark) m = r.one<std::int32_t>();
    eyes = static_cast<int>(total) - 2;
    for (std::size_t k = 0; k < total; ++k) corner[k].uv = {std::atan2(at[k].x, -at[k].z) * 0.085f, -at[k].y};
    identity.assign(kIdentity, {}), expression.assign(kExpression, {}), neck.assign(kNeck, {});
    for (std::size_t t = 0; t < static_cast<std::size_t>(kIdentity) + static_cast<std::size_t>(kExpression) + static_cast<std::size_t>(kNeck); ++t) {
        std::vector<Vec3>& d = t < kIdentity ? identity[t] : t < kIdentity + kExpression ? expression[t - kIdentity] : neck[t - kIdentity - kExpression];
        const float span = r.one<float>() / 32767.0f;
        d.resize(total);
        for (Vec3& v : d) v.x = span * r.one<std::int16_t>(), v.y = span * r.one<std::int16_t>(), v.z = span * r.one<std::int16_t>();
    }
    // GNM's likenesses and its woman thrust the lips out and roll them over (a fish's mouth). About the mouth they move it more nearly as one with what is round it.
    const Vec3 mouth = (at[static_cast<std::size_t>(mark[LLipUp])] + at[static_cast<std::size_t>(mark[LLipLow])]) * 0.5f;
    std::vector<float> near_(total), ring(total);
    float round_ = 0.0f;
    for (std::size_t k = 0; k < total; ++k) {
        const Vec3 o = at[k] - mouth;
        const float r = std::sqrt(o.x * o.x * 0.50f + o.y * o.y + o.z * o.z * 0.35f);
        near_[k] = 1.0f - smoothstep(0.014f, 0.034f, r), ring[k] = smoothstep(0.022f, 0.030f, r) * (1.0f - smoothstep(0.036f, 0.044f, r)), round_ += ring[k];
    }
    for (std::size_t t = 0; t < kIdentity; ++t) {
        const float keep = t == IWoman ? 0.25f : t >= ILikeness ? 0.06f : 1.0f;
        if (keep == 1.0f || round_ <= 0.0f) continue;
        Vec3 mean{0, 0, 0};
        for (std::size_t k = 0; k < total; ++k) mean = mean + identity[t][k] * (ring[k] / round_);
        for (std::size_t k = 0; k < total; ++k) identity[t][k] = lerp(identity[t][k], mean, near_[k] * (1.0f - keep));
    }
    // Drawn this wide, the likenesses carry small ripples that fold the finest triangles (lids, nostrils, mouth). The ripples are smoothed
    // away; what tells faces apart is broad and stays.
    {
        std::vector<std::vector<std::uint32_t>> by(total);
        for (std::size_t k = 0; k + 2 < net[0].size(); k += 3) for (int e = 0; e < 3; ++e) by[net[0][k + static_cast<std::size_t>(e)]].push_back(net[0][k + static_cast<std::size_t>((e + 1) % 3)]);
        std::vector<Vec3> was;
        for (std::size_t t = ILikeness; t < kIdentity; ++t) for (int pass = 0; pass < 55; ++pass) {
            was = identity[t];
            for (std::size_t k = 0; k < total; ++k) {
                if (by[k].empty()) continue;
                Vec3 mean{0, 0, 0};
                for (const std::uint32_t q : by[k]) mean = mean + was[q];
                identity[t][k] = lerp(was[k], mean * (1.0f / static_cast<float>(by[k].size())), 0.6f);
            }
        }
        // About the mouth, where the triangles are finest and folded soonest, the likenesses are smoothed further still.
        {
            const Vec3 m = (at[static_cast<std::size_t>(mark[LMouthL])] + at[static_cast<std::size_t>(mark[LMouthR])]) * 0.5f;
            for (std::size_t t = 4; t < kIdentity; ++t) for (int pass = 0; pass < (t >= ILikeness ? 120 : t == IMouthWide || t == IMouthCurve || t == IMouthOut ? 25 : 0); ++pass) {
                was = identity[t];
                for (std::size_t k = 0; k < total; ++k) {
                    if (by[k].empty() || length(at[k] - m) > 0.034f) continue;
                    Vec3 mean{0, 0, 0};
                    for (const std::uint32_t q : by[k]) mean = mean + was[q];
                    identity[t][k] = lerp(was[k], mean * (1.0f / static_cast<float>(by[k].size())), 0.6f);
                }
            }
        }
        // The nose's measures are sculpted here, in place of the model's own: those hardly told one nose from another, and drawn further they
        // pulled the mouth and eyes into other shapes. Each moves the nose alone. (-z is forward.)
        {
            const auto p = [&](int m) { return at[static_cast<std::size_t>(mark[static_cast<std::size_t>(m)])]; };
            const Vec3 root = p(LNoseRoot), tip = p(LNoseTip), base = p(LNoseBase), lip = p(LLipUp);
            const Vec3 bridge = lerp(root, tip, 0.55f);
            const auto near_ = [](Vec3 v, Vec3 c, float r) { const float d = length(v - c) / r; return std::exp(-d * d * d * d); };
            const auto soft = [](Vec3 v, Vec3 c, float r) { const float d = length(v - c) / r; return std::exp(-d * d); };
            for (std::size_t t = INoseLong; t <= INostrilWide; ++t) identity[t].assign(total, Vec3{0, 0, 0});
            for (std::size_t k = 0; k < total; ++k) {
                const Vec3 v = at[k];
                const float keep = smoothstep(0.003f, 0.012f, length(v - lip)), x = v.x - tip.x;
                const float low = std::max(soft(v, tip, 0.015f), soft(v, base, 0.012f)) * keep;
                const float wings = std::exp(-std::pow((v.y - base.y - 0.004f) / 0.011f, 2.0f) - std::pow(x / 0.022f, 4.0f)) * near_(v, tip, 0.030f) * keep;
                identity[INoseLong][k] = Vec3{0, -0.0040f, 0} * low;
                identity[INoseWide][k] = Vec3{x * 0.24f, 0, 0} * wings;
                identity[IBridgeHigh][k] = Vec3{0, 0, -0.0026f} * soft(v, bridge, 0.012f);
                identity[IBridgeCurve][k] = Vec3{0, 0, -0.0026f} * soft(v, lerp(root, tip, 0.42f), 0.0085f);
                identity[ITipOut][k] = Vec3{0, 0, -0.0038f} * soft(v, tip, 0.013f) * keep;
                identity[ITipWide][k] = Vec3{x * 0.30f, 0, 0} * soft(v, tip, 0.012f) * keep;
                identity[ITipUp][k] = Vec3{0, 0.0022f, 0.0003f} * soft(v, tip, 0.012f) * keep;
                identity[INostrilWide][k] = Vec3{(x < 0.0f ? -0.0018f : 0.0018f) * smoothstep(0.004f, 0.011f, std::abs(x)), 0, 0} * wings;
                for (std::size_t t = INoseLong; t <= INostrilWide; ++t) identity[t][k] = identity[t][k] * (t == ITipUp ? 1.4f : 1.8f);
            }
        }
        // Only its own measure presses the lips thin or spreads the jaw past the cheekbones; no likeness or other measure does: what it would do to either is taken back, about the
        // places measured.
        for (std::size_t t = 4; t < kIdentity; ++t) {
            const auto place_ = [&](int m) { return static_cast<std::size_t>(mark[static_cast<std::size_t>(m)]); };
            const auto about_ = [&](std::size_t c, Vec3 shift, float wide) {
                const Vec3 o = at[c];
                for (std::size_t k = 0; k < total; ++k) {
                    if (corner[k].part >= 2) continue;
                    const float r = length(at[k] - o) / wide;
                    if (r < 2.5f) identity[t][k] = identity[t][k] + shift * std::exp(-r * r);
                }
            };
            const std::size_t up = place_(LLipUp), low = place_(LLipLow);
            const float thinned = identity[t][up].y - identity[t][low].y;
            if (thinned < 0.0f && t != IUpperLip && t != ILowerLip) about_(up, {0, -0.5f * thinned, 0}, 0.006f), about_(low, {0, 0.5f * thinned, 0}, 0.006f);
            for (int side = 0; side < 2; ++side) {
                const std::size_t j = place_(side ? LJawR : LJawL), c = place_(side ? LBoneR : LBoneL);
                const float out = at[j].x < 0.0f ? -1.0f : 1.0f, more = out * (identity[t][j].x - identity[t][c].x);
                if (more > 0.0f && t != IJawWide && t != ICheekboneWide) about_(j, {-out * 0.6f * more, 0, 0}, 0.020f);
            }
        }
    }
    // and her mouth itself, sculpted to the lip atlas (in her own measure): a bow above, lips that thin to their corners, the upper resting
    // back with a small middle swell, two soft cushions below, a parting that reads as a line, the corners a little raised, the hollow above the chin
    for (std::size_t k = 0; k < total; ++k) {
        const Vec3 q = at[k] + identity[IWoman][k];
        if (corner[k].part == 3) {      // the teeth go back with the lips, and a little further, or they come through
            identity[IWoman][k].z += 0.0034f;
            continue;
        }
        const float x = std::abs(q.x), front = (1.0f - smoothstep(0.024f, 0.033f, x)) * smoothstep(-0.068f, -0.078f, q.z);
        if (front <= 0.0f || q.y > -0.040f || q.y < -0.085f) continue;
        const auto g = [](float v, float at_, float wide) { const float e = (v - at_) / wide; return std::exp(-e * e); };
        const float u = std::min(x / 0.026f, 1.0f), seam = -0.0586f - 0.0010f * u * u, taper = smoothstep(0.30f, 1.0f, u);
        float dy = 0.0f, dz = 0.0f;
        dy += g(q.y, -0.0505f, 0.0024f) * (0.0010f * g(x, 0.0065f, 0.0036f) - 0.0012f * g(x, 0.0f, 0.0030f));      // the bow
        if (q.y > seam && q.y < -0.047f) dy -= (q.y - seam) * 0.38f * taper;
        if (q.y <= seam) dy += (seam - q.y) * 0.16f * taper * smoothstep(-0.080f, -0.066f, q.y);      // (fading out: a hard end left a shelf below the lip)
        dz += 0.0011f * g(q.y, -0.0525f, 0.0045f);
        const float swell = g(q.y, -0.0564f, 0.0017f) * g(x, 0.0f, 0.0042f);
        dz -= 0.0006f * swell, dy -= 0.0005f * swell;
        dz += g(q.y, -0.0627f, 0.0030f) * (0.0003f * g(x, 0.0f, 0.0024f) - 0.0004f * g(x, 0.0085f, 0.0050f) + 0.0005f);
        dz += 0.0011f * g(q.y, seam, 0.0009f);
        const float end = g(x, 0.025f, 0.0060f) * g(q.y, seam, 0.0060f);
        dy += 0.0009f * end, dz += 0.0009f * end;
        dz += 0.0006f * g(q.y, -0.0745f, 0.0060f) * (1.0f - smoothstep(0.012f, 0.023f, x));
        dz += 0.0019f * g(q.y, -0.0600f, 0.0105f);      // the whole mouth lies back
        dz += 0.0005f * g(q.y, -0.0640f, 0.0040f);      // (the lower lip no roll)
        identity[IWoman][k] = identity[IWoman][k] + Vec3{q.x * 0.05f * g(q.y, seam, 0.012f), dy, dz} * front;
    }
    for (std::size_t k = 0; k < total; ++k) if (corner[k].part == 3) at[k].z += 0.0026f;      // (the teeth well behind shut lips, however the face is shaped)
    warp.resize(kWarpRound * kWarpUp);
    for (float& w : warp) w = r.one<float>();
}

// Hair, hats and spectacles were shaped about the head this one replaced: each point is drawn in or let out by how far the two skulls differ that way.
Vec3 refit(const HeadShape& h, Vec3 p) {
    const Vec3 centre{0.0f, 0.010f, 0.005f}, d = p - centre;
    const float l = length(d);
    if (l < 1e-4f || h.warp.empty()) return p;
    const float a = (std::atan2(d.x, -d.z) / kTau + 0.5f) * kWarpRound - 0.5f, b = std::clamp((std::asin(std::clamp(d.y / l, -1.0f, 1.0f)) / kPi + 0.5f) * kWarpUp - 0.5f, 0.0f, kWarpUp - 1.001f);
    const int a0 = static_cast<int>(std::floor(a)), b0 = static_cast<int>(b);
    const auto at_ = [&](int i, int j) { return h.warp[static_cast<std::size_t>(j * kWarpRound + (i + kWarpRound) % kWarpRound)]; };
    const float u = a - static_cast<float>(a0), v = b - static_cast<float>(b0);
    const float k = lerp(lerp(at_(a0, b0), at_(a0 + 1, b0), u), lerp(at_(a0, b0 + 1), at_(a0 + 1, b0 + 1), u), v);
    return centre + d * lerp(1.0f, k, smoothstep(-0.150f, -0.100f, p.y));      // (what hangs below the chin stays with the body)
}

}  // namespace lany
