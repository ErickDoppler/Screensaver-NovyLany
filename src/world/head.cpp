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
