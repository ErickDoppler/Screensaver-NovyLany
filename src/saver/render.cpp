#include "world/ornament.hpp"
#include "world/body.hpp"
#include "world/head.hpp"
#include "render.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
#include <unordered_map>

#include "core/jobs.hpp"
#include "core/log.hpp"
#include "gfx/gl.hpp"
#include "shaders.hpp"
#include "world/stuff.hpp"

#undef near
#undef far

using namespace mc;

namespace lany {
namespace {

constexpr int kLevels = 9, kGrid = 64, kTint = 128, kTintMips = 6, kLayers = 1024;
constexpr double kLeast = 64.0;
constexpr float kNear = 0.10f, kSplit = 1.75f;
constexpr int kShadow = 2048, kSkyW = 2048, kSkyH = 640, kStrips = 64;
constexpr float kReach[3] = {30.0f, 120.0f, 520.0f};
constexpr double kBlocksTo = 2350.0;
constexpr float kLandmark = 4000.0f;
constexpr double kTuft = 32.0;

using ClipControlProc = void(APIENTRY*)(GLenum, GLenum);
using StorageProc = void(APIENTRY*)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);

double sideOf(int l) { return kLeast * static_cast<double>(1 << l); }
std::uint64_t keyOf(int l, int x, int z) { return (static_cast<std::uint64_t>(l) << 56) ^ (static_cast<std::uint64_t>(static_cast<std::uint32_t>(x) & 0xFFFFFFFu) << 28) ^ (static_cast<std::uint32_t>(z) & 0xFFFFFFFu); }
double wrap(double v) { const double m = std::fmod(v, 4096.0); return m < 0.0 ? m + 4096.0 : m; }
std::uint8_t byteOf(float v) { return static_cast<std::uint8_t>(std::lround(255.0f * saturate(v))); }

struct Inst { float m[12]; std::uint8_t dye[4]; float fade, glow, pad; };
static_assert(sizeof(Inst) == 64);

struct TileData { std::vector<float> high; std::vector<std::uint8_t> tint[kTintMips], mask[kTintMips]; float low = 0, top = 0; };
struct Tile { int l = 0, x = 0, z = 0, layer = -1; bool asked = false; float low = 0, top = 0; std::uint64_t used = 0; };

struct TuftInst { float at[4]; std::uint8_t tint[4], kind[4]; };
static_assert(sizeof(TuftInst) == 24);
struct Tufts { GLuint buffer = 0; std::vector<TuftInst> made; std::vector<int> upTo; bool asked = false; std::uint64_t used = 0; float low = 0, high = 0; };

struct Stand {                       // a square of things, ready to be drawn
    std::shared_ptr<Block> block;
    std::vector<Inst> inst;
    double x = 0, z = 0;
};

// Heights, colours and what grows there, for one tile. The large ones are worked out piece by piece: their roads are looked up in squares of a kilometre.
std::shared_ptr<TileData> makeTile(const Land& land, int l, int tx, int tz) {
    auto d = std::make_shared<TileData>();
    const double side = sideOf(l), x0 = tx * side, z0 = tz * side, step = side / kGrid;
    constexpr int kH = kGrid + 1, kE = kH + 2;
    std::vector<float> h(static_cast<std::size_t>(kE * kE));
    d->high.resize(static_cast<std::size_t>(kH * kH * 4));
    d->tint[0].resize(static_cast<std::size_t>(kTint * kTint * 4)), d->mask[0].resize(d->tint[0].size());
    const int parts = std::max(1, static_cast<int>(side / 1024.0));
    const double part = side / parts, texel = side / (kTint - 1);
    std::vector<Land::Near> near;
    near.reserve(static_cast<std::size_t>(parts * parts));
    for (int b = 0; b < parts; ++b) for (int a = 0; a < parts; ++a) near.push_back(land.near(x0 + a * part - step * 1.5, z0 + b * part - step * 1.5, x0 + (a + 1) * part + step * 1.5, z0 + (b + 1) * part + step * 1.5));
    if (l >= 5) for (auto& n : near) n.far = true;
    const auto by = [&](double x, double z) -> const Land::Near& { return near[static_cast<std::size_t>(std::clamp(static_cast<int>((z - z0) / part), 0, parts - 1) * parts + std::clamp(static_cast<int>((x - x0) / part), 0, parts - 1))]; };
    for (int a = 0; a < kE; ++a) for (int b = 0; b < kE; ++b) {
        const double x = x0 + (a - 1) * step, z = z0 + (b - 1) * step;
        const Land::Near& n = by(x, z);
        float v = land.height(n, x, z);
        if (l >= 4 && v > 1.0f) {      // so far off a wood is a part of the ground: its crowns are
            const float f = land.forest(n, x, z);
            if (f > 0.02f) v += f * (9.0f + 5.0f * landNoise(x / 41.0, z / 41.0, 5) + 2.5f * hashUnit(hashCoord(3, tx * 64 + a, tz * 64 + b))) * smoothstep(2.0f, 14.0f, land.road(n, x, z).d + static_cast<float>(step) * 0.1f);
        }
        h[static_cast<std::size_t>(b * kE + a)] = v;
    }
    d->low = 1e9f, d->top = -1e9f;
    for (int b = 0; b < kH; ++b) for (int a = 0; a < kH; ++a) {
        const auto at = [&](int p, int q) { return h[static_cast<std::size_t>((b + 1 + q) * kE + a + 1 + p)]; };
        const Vec3 n = normalize(Vec3{at(-1, 0) - at(1, 0), static_cast<float>(2.0 * step), at(0, -1) - at(0, 1)});
        float* o = &d->high[static_cast<std::size_t>((b * kH + a) * 4)];
        o[0] = at(0, 0), o[1] = n.x, o[2] = n.y, o[3] = n.z;
        d->low = std::min(d->low, o[0]), d->top = std::max(d->top, o[0]);
    }
    for (int a = 0; a < kTint; ++a) for (int b = 0; b < kTint; ++b) {
        const double x = x0 + a * texel, z = z0 + b * texel;
        const float gx = static_cast<float>(a) * static_cast<float>(kGrid) / static_cast<float>(kTint - 1), gz = static_cast<float>(b) * static_cast<float>(kGrid) / static_cast<float>(kTint - 1);
        const int ix = std::min(static_cast<int>(gx), kGrid - 1), iz = std::min(static_cast<int>(gz), kGrid - 1);
        const float fx = gx - static_cast<float>(ix), fz = gz - static_cast<float>(iz);
        const auto hi = [&](int p, int q) { return d->high[static_cast<std::size_t>(((iz + q) * kH + ix + p) * 4)]; };
        const float v = lerp(lerp(hi(0, 0), hi(1, 0), fx), lerp(hi(0, 1), hi(1, 1), fx), fz), slope = std::hypot(hi(1, 0) - hi(0, 0), hi(0, 1) - hi(0, 0)) / static_cast<float>(step);
        Ground g;
        const Land::Near& n = by(x, z);
        land.ground(n, x, z, v, l >= 4 ? std::min(slope, 0.2f) : slope, g);
        if (texel > 1.6) {             // a road narrower than a dot: so much of the dot as it covers
            const RoadNear r = land.road(n, x, z);
            const float t = static_cast<float>(texel), much = clampf((std::min(r.d + 0.5f * t, r.half) - std::max(r.d - 0.5f * t, -r.half)) / t, 0.0f, 1.0f);
            if (g.road > 0.0f && much < g.road) g.tint = lerp(g.tint, Vec3{0.13f, 0.135f, 0.055f}, g.road - much);
            else g.tint = lerp(g.tint, Vec3{0.21f, 0.155f, 0.10f}, (much - g.road) * (r.bridge > 0.0f ? 1.0f : 0.0f));
            g.road = much;
        }
        if (l >= 4 && g.forest > 0.0f) g.tint = lerp(g.tint, Vec3{0.050f, 0.074f, 0.022f} * (0.8f + 0.5f * hashUnit(hashCoord(9, tx * 128 + a, tz * 128 + b))), g.forest);
        const std::size_t o = static_cast<std::size_t>((b * kTint + a) * 4);
        d->tint[0][o] = byteOf(std::sqrt(g.tint.x)), d->tint[0][o + 1] = byteOf(std::sqrt(g.tint.y)), d->tint[0][o + 2] = byteOf(std::sqrt(g.tint.z)), d->tint[0][o + 3] = byteOf(g.forest);
        d->mask[0][o] = byteOf(g.road), d->mask[0][o + 1] = byteOf(g.crop), d->mask[0][o + 2] = byteOf(g.sand), d->mask[0][o + 3] = byteOf(g.flowers);
    }
    for (auto* set : {d->tint, d->mask}) for (int m = 1; m < kTintMips; ++m) {
        const int w = kTint >> m;
        set[m].resize(static_cast<std::size_t>(w * w * 4));
        for (int b = 0; b < w; ++b) for (int a = 0; a < w; ++a) for (int c = 0; c < 4; ++c) {
            int s = 0;
            for (int q = 0; q < 2; ++q) for (int p = 0; p < 2; ++p) s += set[m - 1][static_cast<std::size_t>(((b * 2 + q) * w * 2 + a * 2 + p) * 4 + c)];
            set[m][static_cast<std::size_t>((b * w + a) * 4 + c)] = static_cast<std::uint8_t>((s + 2) / 4);
        }
    }
    return d;
}

// What grows in a square of 32 metres near by: grass, ears, flowers, those that go first when it is further off standing last in the row.
void makeTufts(const Land& land, int ci, int cj, Tufts& out) {
    const double x0 = ci * kTuft, z0 = cj * kTuft;
    const Land::Near n = land.near(x0, z0, x0 + kTuft, z0 + kTuft);
    constexpr int kN = 33;
    std::vector<float> h(kN * kN);
    std::vector<Ground> g(kN * kN);
    std::vector<float> verge(kN * kN);
    for (int a = 0; a < kN; ++a) for (int b = 0; b < kN; ++b) h[static_cast<std::size_t>(b * kN + a)] = land.height(n, x0 + a, z0 + b);
    out.low = 1e9f, out.high = -1e9f;
    for (int a = 0; a < kN; ++a) for (int b = 0; b < kN; ++b) {
        const auto k = static_cast<std::size_t>(b * kN + a);
        const float slope = std::hypot(h[static_cast<std::size_t>(b * kN + std::min(a + 1, kN - 1))] - h[k], h[static_cast<std::size_t>(std::min(b + 1, kN - 1) * kN + a)] - h[k]);
        land.ground(n, x0 + a, z0 + b, h[k], slope, g[k]);
        const RoadNear r = land.road(n, x0 + a, z0 + b);
        verge[k] = r.d - r.half;
        out.low = std::min(out.low, h[k]), out.high = std::max(out.high, h[k] + 1.6f);
    }
    std::vector<std::pair<float, TuftInst>> all;
    constexpr double kStep = 0.335;
    const int many = static_cast<int>(kTuft / kStep);
    for (int a = 0; a < many; ++a) for (int b = 0; b < many; ++b) {
        Rng r(hashCoord(0x6A55, ci * many + a, cj * many + b), 7);
        const float x = static_cast<float>((a + static_cast<double>(r.unit())) * kTuft / many), z = static_cast<float>((b + static_cast<double>(r.unit())) * kTuft / many);
        const int ix = std::min(static_cast<int>(x), kN - 2), iz = std::min(static_cast<int>(z), kN - 2);
        const float fx = x - static_cast<float>(ix), fz = z - static_cast<float>(iz);
        const auto H = [&](int p, int q) { return h[static_cast<std::size_t>((iz + q) * kN + ix + p)]; };
        const auto near = static_cast<std::size_t>((iz + (fz > 0.5f)) * kN + ix + (fx > 0.5f));
        const Ground& s = g[near];
        const float y = lerp(lerp(H(0, 0), H(1, 0), fx), lerp(H(0, 1), H(1, 1), fx), fz), v = lerp(lerp(verge[static_cast<std::size_t>(iz * kN + ix)], verge[static_cast<std::size_t>(iz * kN + ix + 1)], fx), lerp(verge[static_cast<std::size_t>((iz + 1) * kN + ix)], verge[static_cast<std::size_t>((iz + 1) * kN + ix + 1)], fx), fz);
        const float steep = std::max(std::abs(H(1, 0) - H(0, 0)), std::abs(H(0, 1) - H(0, 0)));
        if (y < 0.35f || s.sand > 0.55f || steep > 1.1f || r.unit() < s.road * 1.15f) continue;
        const double wx = x0 + static_cast<double>(x), wz = z0 + static_cast<double>(z);
        const float dice = r.unit(), lush = 0.5f + 0.5f * landNoise(wx / 7.0, wz / 7.0, 91), patch_ = landNoise(wx / 17.0, wz / 17.0, 92);
        int layer = LGrass;
        float tall = 0.0f, wide = 1.0f, bend = 1.0f, rank = r.unit();
        const Vec3 like{s.tint.x / 0.135f, s.tint.y / 0.150f, s.tint.z / 0.052f};
        Vec3 c = lerp(Vec3{1, 1, 1}, like, 0.75f) * r.range(0.50f, 0.68f);
        const bool ripe = s.parcel.crop != Crop::None && s.crop > 0.2f && v > 1.6f;
        const Vec3 ear = Vec3{1, 1, 1} * r.range(0.62f, 0.80f);
        switch (ripe ? s.parcel.crop : Crop::None) {
            case Crop::Wheat: layer = LWheat, tall = r.range(0.92f, 1.14f), wide = 0.95f, bend = 0.8f, rank *= 0.72f, c = ear; break;
            case Crop::Barley: layer = LWheat, tall = r.range(0.74f, 0.92f), wide = 1.0f, bend = 0.9f, rank *= 0.75f, c = ear * Vec3{0.80f, 1.02f, 0.80f}; break;
            case Crop::Rye: layer = LRye, tall = r.range(1.25f, 1.55f), wide = 0.72f, bend = 1.0f, rank *= 0.75f, c = ear; break;
            case Crop::Flax: layer = LFlax, tall = r.range(0.55f, 0.72f), wide = 1.1f, rank *= 0.8f, c = ear; break;
            case Crop::Buckwheat: layer = LBuckwheat, tall = r.range(0.50f, 0.70f), wide = 1.1f, rank *= 0.8f, c = ear; break;
            case Crop::Sunflower: if (dice > 0.44f) continue; layer = LSunPlant, tall = r.range(1.5f, 1.95f), wide = 0.62f, bend = 0.35f, rank *= 0.6f, c = ear; break;
            case Crop::Plough: if (dice > 0.05f) continue; tall = 0.2f; break;
            case Crop::Clover: layer = dice < 0.3f ? LDaisy : LGrass, tall = r.range(0.22f, 0.38f), wide = 1.4f; break;
            case Crop::Meadow: if (dice > 0.75f) continue; layer = dice < 0.05f ? LTall : LGrass, tall = r.range(0.45f, 0.80f), wide = 1.25f, rank *= 0.9f; break;
            default: {
                const float worn = saturate(1.0f - v * 0.9f), town = s.village;
                if (dice > 0.90f + 0.1f * s.fringe - 0.35f * town - 0.45f * s.forest - 0.3f * worn || r.unit() < s.sand) continue;
                tall = lerp(0.20f, 0.50f, lush) * (1.0f - 0.45f * worn) * (1.0f - 0.35f * town * smoothstep(3.0f, 1.0f, v)) * r.range(0.75f, 1.2f), wide = 1.45f;
                const float bloom = r.unit() / std::max(s.flowers * (ripe ? 1.4f : 1.0f), 0.01f);
                if (bloom < 0.34f) { layer = patch_ > 0.18f ? LPoppy : patch_ > -0.10f ? LDaisy : patch_ > -0.32f ? LCornflower : LYellow, tall = r.range(0.38f, 0.66f), wide = 0.95f, c = Vec3{1, 1, 1} * r.range(0.65f, 0.85f), rank *= 0.72f; if (r.chance(0.12f)) layer = LTall, tall *= 1.4f; }
                else if (s.fringe > 0.3f && dice < 0.42f) layer = dice < 0.24f ? LTall : LNettle, tall = r.range(0.6f, 1.2f), wide = 1.0f;
                else if (s.forest > 0.4f && dice < 0.12f) layer = LNettle, tall = r.range(0.3f, 0.6f);
                else if (v > 0.8f && v < 3.2f && dice < 0.05f) layer = r.chance(0.5f) ? LTall : LNettle, tall = r.range(0.5f, 0.95f), wide = 0.9f;
            }
        }
        if (layer == LGrass || layer == LTall || layer == LNettle) c = lerp(s.tint, Vec3{0.100f, 0.132f, 0.036f}, 0.40f) * (layer == LNettle ? Vec3{0.72f, 0.95f, 0.65f} : Vec3{1.0f, 1.0f, 1.0f}) * r.range(1.15f, 1.65f);      // (these are painted grey)
        TuftInst t;
        t.at[0] = x, t.at[1] = y, t.at[2] = z, t.at[3] = tall;
        t.tint[0] = byteOf(std::sqrt(std::min(c.x, 1.0f))), t.tint[1] = byteOf(std::sqrt(std::min(c.y, 1.0f))), t.tint[2] = byteOf(std::sqrt(std::min(c.z, 1.0f))), t.tint[3] = byteOf(rank);
        t.kind[0] = static_cast<std::uint8_t>(layer), t.kind[1] = static_cast<std::uint8_t>(r.next() & 255u), t.kind[2] = byteOf(wide * 128.0f / 255.0f), t.kind[3] = byteOf(bend * 128.0f / 255.0f);
        all.push_back({rank, t});
    }
    std::sort(all.begin(), all.end(), [](const auto& p, const auto& q) { return p.first < q.first; });
    out.made.reserve(all.size());
    out.upTo.assign(33, 0);
    for (const auto& [rank, t] : all) { out.made.push_back(t); for (int k = static_cast<int>(rank * 32.0f) + 1; k <= 32; ++k) out.upTo[static_cast<std::size_t>(k)] = static_cast<int>(out.made.size()); }
}

struct Program {
    GLuint id = 0;
    std::unordered_map<std::string, GLint> at;
    GLint operator()(const char* n) { const auto f = at.find(n); if (f != at.end()) return f->second; return at[n] = glGetUniformLocation(id, n); }
    void set(const char* n, float v) { glUniform1f((*this)(n), v); }
    void set(const char* n, int v) { glUniform1i((*this)(n), v); }
    void set(const char* n, Vec2 v) { glUniform2f((*this)(n), v.x, v.y); }
    void set(const char* n, Vec3 v) { glUniform3f((*this)(n), v.x, v.y, v.z); }
    void set(const char* n, Vec4 v) { glUniform4f((*this)(n), v.x, v.y, v.z, v.w); }
    void set(const char* n, const Mat4& m) { glUniformMatrix4fv((*this)(n), 1, GL_FALSE, m.m); }
};

// (development) MC_TIMES: what each part of a frame costs the card and the processor.
struct Times {
    bool on = std::getenv("MC_TIMES") != nullptr;
    struct Part { const char* name; double gpu, cpu; int n; };
    std::vector<Part> parts;
    std::vector<std::pair<int, GLuint>> open;
    std::vector<double> at;
    std::vector<GLuint> spare;
    void mark(const char* name) {
        if (!on) return;
        int k = 0;
        while (k < static_cast<int>(parts.size()) && std::strcmp(parts[static_cast<std::size_t>(k)].name, name)) ++k;
        if (k == static_cast<int>(parts.size())) parts.push_back({name, 0, 0, 0});
        GLuint q = 0;
        if (spare.empty()) glGenQueries(1, &q); else q = spare.back(), spare.pop_back();
        glQueryCounter(q, 0x8E28), open.push_back({k, q}), at.push_back(static_cast<double>(SDL_GetTicksNS()) * 1e-6);
    }
    void end() {
        if (!on || open.empty()) return;
        mark("(end)");
        std::vector<GLuint64> t(open.size());
        for (std::size_t k = 0; k < open.size(); ++k) glGetQueryObjectui64v(open[k].second, GL_QUERY_RESULT, &t[k]), spare.push_back(open[k].second);
        for (std::size_t k = 0; k + 1 < open.size(); ++k) { Part& p = parts[static_cast<std::size_t>(open[k].first)]; p.gpu += static_cast<double>(t[k + 1] - t[k]) * 1e-6, p.cpu += at[k + 1] - at[k], ++p.n; }
        open.clear(), at.clear();
    }
};

}  // namespace

float lampLit(const Light& l, std::uint8_t lit, std::uint8_t seed) {
    if (!lit) return 0.0f;
    const float h = l.hour < 12.0f ? l.hour + 24.0f : l.hour, on = 18.9f + 0.9f * static_cast<float>(seed) / 255.0f, off = lit == 255 ? 29.4f : 21.6f + 3.6f * static_cast<float>(lit) / 255.0f;
    float g = smoothstep(on, on + 0.12f, h) * (1.0f - smoothstep(off, off + 0.08f, h));
    if (lit != 255) g = std::max(g, smoothstep(28.7f + 0.8f * static_cast<float>(seed) / 255.0f, 28.9f + 0.8f * static_cast<float>(seed) / 255.0f, h) * (1.0f - smoothstep(30.2f, 30.5f, h)) * 0.8f);   // (and those who rise early)
    return g;
}

struct Renderer::Impl {
    const Land& land;
    const Library& lib;
    GLuint ornTex[2] = {0, 0};
    const Places& places;
    bool reversed = false;
    int samples = 4;
    StorageProc storageMany = nullptr;
    Program thing, thingDeep, thingShade, ground, sea, pond, grass, sky, paint, puff, post;
    GLuint noise = 0, leaves = 0, stuffs[2] = {}, heights = 0, tints = 0, masks = 0, shadow = 0, shadowTo[3] = {}, skies[3] = {}, skiesTo[3] = {}, none = 0;
    GLuint thingVao = 0, thingVerts = 0, thingOrder = 0, thingInst = 0, gridVao = 0, gridVerts = 0, gridOrder = 0, gridInst = 0, grassVao = 0, puffVao = 0, puffInst = 0;
    GLsizei gridMany = 0;
    struct Span { GLsizei many = 0; std::size_t from = 0; };
    std::vector<Span> spans;               // four to a model
    struct Target { int w = 0, h = 0; GLuint many = 0, manyColour = 0, manyDepth = 0, one = 0, colour = 0, deep = 0, last = 0, lastColour = 0; } target[2];

    std::unordered_map<std::uint64_t, Tile> tiles;
    std::vector<int> layers;
    std::unordered_map<std::uint64_t, std::shared_ptr<Stand>> stands;    // empty: asked for
    std::unordered_map<std::uint64_t, std::shared_ptr<Stand>> marks;     // what is seen from afar, by its place's square
    std::unordered_map<std::uint64_t, Tufts> tufts;
    struct Arrived { std::uint64_t key; std::shared_ptr<TileData> tile; std::shared_ptr<Stand> stand, mark; std::shared_ptr<Tufts> tuft; };
    std::mutex lock;
    std::vector<Arrived> arrived;
    std::atomic<int> waiting{0}, busy{0};
    std::atomic<bool> closing{false};
    std::uint64_t frame = 1;
    int skyRow = 0, skyA = 0, skyB = 1, skyC = 2;
    float skyMix = 0.0f;
    bool skyKnown = false;
    Times times;
    std::vector<std::vector<Inst>> heap;
    std::vector<std::shared_ptr<Block>> around_;
    std::size_t drawn = 0, triangles = 0, shown = 0;
    int frames = 0;

    Impl(const Land& a, const Library& b, const Places& c) : land(a), lib(b), places(c) {}

    Program program(const char* what, const char* vert, const char* frag, const char* more = "") {
        Program p;
        const std::string head = std::string("#version 330 core\n#define FAR_Z ") + (reversed ? "0.0" : "1.0") + "\n" + more + glsl::kCommon;
        p.id = glCreateProgram();
        for (int k = 0; k < 2; ++k) {
            const GLuint s = glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
            const std::string text = head + (k ? frag : vert);
            const char* t = text.c_str();
            glShaderSource(s, 1, &t, nullptr), glCompileShader(s);
            GLint ok = 0;
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (!ok) { char log[3000]; glGetShaderInfoLog(s, sizeof log, nullptr, log), logMessage("lany: %s, %s: %s", what, k ? "fragment" : "vertex", log); glDeleteProgram(p.id), p.id = 0; return p; }
            glAttachShader(p.id, s), glDeleteShader(s);
        }
        glLinkProgram(p.id);
        GLint ok = 0;
        glGetProgramiv(p.id, GL_LINK_STATUS, &ok);
        if (!ok) { char log[2000]; glGetProgramInfoLog(p.id, sizeof log, nullptr, log), logMessage("lany: %s does not link: %s", what, log); glDeleteProgram(p.id), p.id = 0; return p; }
        glUseProgram(p.id);
        const std::pair<const char*, int> units[] = {{"uNoise", 0}, {"uLeaves", 1}, {"uHeights", 2}, {"uTint", 3}, {"uMask", 4}, {"uShadow", 5}, {"uSkyA", 6}, {"uSkyB", 7}, {"uScene", 8}, {"uDeep", 9}, {"uPicture", 8}, {"uStuff", 10}, {"uRelief", 11}, {"uBones", 12}, {"uMorph", 13}, {"uOrn", 14}, {"uOrnFar", 15}};
        for (const auto& [n, u] : units) if (p(n) >= 0) p.set(n, u);
        return p;
    }

    bool start() {
        auto clip = reinterpret_cast<ClipControlProc>(SDL_GL_GetProcAddress("glClipControl"));
        storageMany = reinterpret_cast<StorageProc>(SDL_GL_GetProcAddress("glRenderbufferStorageMultisample"));
        GLint major = 0, minor = 0, n = 0;
        glGetIntegerv(GL_MAJOR_VERSION, &major), glGetIntegerv(GL_MINOR_VERSION, &minor), glGetIntegerv(GL_NUM_EXTENSIONS, &n);
        bool has = major * 10 + minor >= 45, sharp = false;
        for (GLint k = 0; k < n; ++k) if (const auto* e = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(k)))) has = has || !std::strcmp(e, "GL_ARB_clip_control"), sharp = sharp || !std::strcmp(e, "GL_EXT_texture_filter_anisotropic");
        reversed = has && clip;
        if (reversed) clip(GL_LOWER_LEFT, 0x935F);   // GL_ZERO_TO_ONE
        GLint most = 0;
        glGetIntegerv(0x8D57, &most);                // GL_MAX_SAMPLES
        samples = storageMany ? std::clamp(most, 1, 4) : 1;
        logMessage("lany: %s, %s; depth %s, %d samples", reinterpret_cast<const char*>(glGetString(GL_RENDERER)), reinterpret_cast<const char*>(glGetString(GL_VERSION)), reversed ? "reversed" : "ordinary", samples);

        thing = program("things", glsl::kThingVert, glsl::kThingFrag), thingDeep = program("how deep things are", glsl::kThingVert, glsl::kThingDeepFrag), thingShade = program("things' shadows", glsl::kThingVert, glsl::kThingShadeFrag);
        ground = program("land", glsl::kLandVert, glsl::kLandFrag), sea = program("sea", glsl::kLandVert, glsl::kSeaFrag, "#define SEA\n"), pond = program("ponds", glsl::kPondVert, glsl::kSeaFrag, "#define POND\n");
        grass = program("grass", glsl::kGrassVert, glsl::kGrassFrag), sky = program("sky", glsl::kWholeVert, glsl::kSkyFrag), paint = program("clouds", glsl::kWholeVert, glsl::kPaintFrag);
        puff = program("smoke", glsl::kPuffVert, glsl::kPuffFrag), post = program("the last pass", glsl::kWholeVert, glsl::kPostFrag);
        for (const Program* p : {&thing, &thingDeep, &thingShade, &ground, &sea, &pond, &grass, &sky, &paint, &puff, &post}) if (!p->id) return false;

        glGenVertexArrays(1, &none);
        {   // noise: 64 by 64 by 64 throws of the dice, and its smaller pictures
            std::vector<std::uint8_t> d(64 * 64 * 64);
            Rng r(77);
            for (auto& v : d) v = static_cast<std::uint8_t>(r.next() >> 24);
            glGenTextures(1, &noise), glActiveTexture(GL_TEXTURE0), glBindTexture(GL_TEXTURE_3D, noise), glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage3D(GL_TEXTURE_3D, 0, GL_R8, 64, 64, 64, 0, GL_RED, GL_UNSIGNED_BYTE, d.data()), glGenerateMipmap(GL_TEXTURE_3D);
            glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR), glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            for (const GLenum w : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T, GL_TEXTURE_WRAP_R}) glTexParameteri(GL_TEXTURE_3D, w, GL_REPEAT);
        }
        {
            const StuffPictures p = paintStuff();
            glGenTextures(2, stuffs);
            for (int k = 0; k < 2; ++k) {
                glActiveTexture(GL_TEXTURE10 + static_cast<GLenum>(k)), glBindTexture(GL_TEXTURE_2D_ARRAY, stuffs[k]);
                glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, kStuffSize, kStuffSize, kStuffLayers, 0, GL_RGBA, GL_UNSIGNED_BYTE, (k ? p.relief : p.colour).data()), glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
                glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
                glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_REPEAT), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_REPEAT);
                if (sharp) glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, 8.0f);
            }
        }
        {
            const auto p = paintLeaves();
            glGenTextures(1, &leaves), glActiveTexture(GL_TEXTURE1), glBindTexture(GL_TEXTURE_2D_ARRAY, leaves);
            for (std::size_t m = 0; m < p.size(); ++m) glTexImage3D(GL_TEXTURE_2D_ARRAY, static_cast<GLint>(m), GL_RGBA8, kLeafSize >> m, kLeafSize >> m, kLeafLayers, 0, GL_RGBA, GL_UNSIGNED_BYTE, p[m].data());
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, static_cast<GLint>(p.size()) - 1);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        }
        const auto array = [&](GLuint& t, int unit, GLenum inner, GLenum outer, GLenum type, int side, int mips) {
            glGenTextures(1, &t), glActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit)), glBindTexture(GL_TEXTURE_2D_ARRAY, t);
            for (int m = 0; m < mips; ++m) glTexImage3D(GL_TEXTURE_2D_ARRAY, m, static_cast<GLint>(inner), side >> m, side >> m, kLayers, 0, outer, type, nullptr);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, mips - 1);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, mips > 1 ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            if (sharp && mips > 1) glTexParameterf(GL_TEXTURE_2D_ARRAY, 0x84FE, 6.0f);
        };
        array(heights, 2, GL_RGBA32F, GL_RGBA, GL_FLOAT, kGrid + 1, 1), array(tints, 3, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, kTint, kTintMips), array(masks, 4, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, kTint, kTintMips);
        for (int k = kLayers - 1; k >= 0; --k) layers.push_back(k);

        glGenTextures(1, &shadow), glActiveTexture(GL_TEXTURE5), glBindTexture(GL_TEXTURE_2D_ARRAY, shadow);
        glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT32F, kShadow, kShadow, 3, 0, GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
        glGenFramebuffers(3, shadowTo);
        for (int k = 0; k < 3; ++k) { glBindFramebuffer(GL_FRAMEBUFFER, shadowTo[k]), glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, shadow, 0, k); glDrawBuffer(GL_NONE), glReadBuffer(GL_NONE); }
        glGenTextures(3, skies), glGenFramebuffers(3, skiesTo);
        for (int k = 0; k < 3; ++k) {
            glActiveTexture(GL_TEXTURE6), glBindTexture(GL_TEXTURE_2D, skies[k]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, kSkyW, kSkyH, 0, GL_RGBA, GL_HALF_FLOAT, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glBindFramebuffer(GL_FRAMEBUFFER, skiesTo[k]), glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, skies[k], 0);
        }

        // All shapes, one behind another.
        std::size_t nv = 0, ni = 0;
        for (const Model& m : lib.all) for (const Mesh& q : m.lod) nv += q.v.size(), ni += q.i.size();
        glGenVertexArrays(1, &thingVao), glBindVertexArray(thingVao);
        glGenBuffers(1, &thingVerts), glBindBuffer(GL_ARRAY_BUFFER, thingVerts), glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(nv * sizeof(Vertex)), nullptr, GL_STATIC_DRAW);
        glGenBuffers(1, &thingOrder), glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, thingOrder), glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(ni * 4), nullptr, GL_STATIC_DRAW);
        spans.resize(lib.all.size() * 4), heap.resize(spans.size());
        nv = ni = 0;
        std::vector<std::uint32_t> order;
        for (std::size_t m = 0; m < lib.all.size(); ++m) for (std::size_t f = 0; f < 4; ++f) {
            const Mesh& q = lib.all[m].lod[f];
            if (q.i.empty()) { spans[m * 4 + f] = f ? spans[m * 4 + f - 1] : Span{}; continue; }
            order.resize(q.i.size());
            for (std::size_t k = 0; k < q.i.size(); ++k) order[k] = q.i[k] + static_cast<std::uint32_t>(nv);
            glBufferSubData(GL_ARRAY_BUFFER, static_cast<GLintptr>(nv * sizeof(Vertex)), static_cast<GLsizeiptr>(q.v.size() * sizeof(Vertex)), q.v.data());
            glBufferSubData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLintptr>(ni * 4), static_cast<GLsizeiptr>(order.size() * 4), order.data());
            spans[m * 4 + f] = {static_cast<GLsizei>(q.i.size()), ni * 4};
            nv += q.v.size(), ni += q.i.size();
        }
        const auto off = [](std::size_t o) { return reinterpret_cast<const void*>(o); };
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), off(offsetof(Vertex, at))), glVertexAttribPointer(1, 4, GL_BYTE, GL_TRUE, sizeof(Vertex), off(offsetof(Vertex, normal)));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), off(offsetof(Vertex, u))), glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), off(offsetof(Vertex, tint)));
        glVertexAttribIPointer(4, 4, GL_UNSIGNED_BYTE, sizeof(Vertex), off(offsetof(Vertex, mat)));
        glVertexAttribIPointer(10, 4, GL_UNSIGNED_BYTE, sizeof(Vertex), off(offsetof(Vertex, bone))), glVertexAttribPointer(11, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), off(offsetof(Vertex, much))), glEnableVertexAttribArray(10), glEnableVertexAttribArray(11);
        glVertexAttribIPointer(12, 2, GL_UNSIGNED_SHORT, sizeof(Vertex), off(offsetof(Vertex, corner))), glEnableVertexAttribArray(12);
        rowsOf = reinterpret_cast<void (APIENTRY*)(GLenum, GLenum, GLuint)>(SDL_GL_GetProcAddress("glTexBuffer"));
        static_assert(kIdentity == 64 && kExpression == 33 && kNeck == 12 && kBones == 33, "morph() in shaders.hpp divides by these");
        if (!lib.ornaments.empty()) {      // the embroidery: the sheets as they are, and again with the thread weighed by how much cloth it covers, for afar
            std::vector<std::uint8_t> far_ = lib.ornaments;
            for (std::size_t k = 0; k + 3 < far_.size(); k += 4) { const bool on = far_[k + 3] != 0; if (!on) far_[k] = far_[k + 1] = far_[k + 2] = 0; far_[k + 3] = on ? 255 : 0; }
            GLuint* t = ornTex;
            glGenTextures(2, t);
            for (int k = 0; k < 2; ++k) {
                glActiveTexture(GL_TEXTURE14 + static_cast<GLenum>(k)), glBindTexture(GL_TEXTURE_2D_ARRAY, t[k]);
                glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, kOrnW, kOrnH, kOrnDesigns, 0, GL_RGBA, GL_UNSIGNED_BYTE, (k ? far_ : lib.ornaments).data());
                if (k) glGenerateMipmap(GL_TEXTURE_2D_ARRAY), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 4);
                else glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAX_LEVEL, 0);
                glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, k ? GL_LINEAR_MIPMAP_LINEAR : GL_NEAREST), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, k ? GL_LINEAR : GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE), glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            }
        }
        if (lib.head) {      // the shapes the head can take: for every shape and corner how far it goes, and how its surface turns (0x805B: sixteen bits a part)
            const HeadShape& h = *lib.head;
            const std::size_t n = h.at.size(), shapes = static_cast<std::size_t>(kIdentity) + static_cast<std::size_t>(kExpression) + static_cast<std::size_t>(kNeck);
            std::vector<std::uint16_t> data(shapes * n * 8, 32768);
            std::vector<Vec3> plain, moved, turned;
            turnsOf(h, h.at, plain);
            for (std::size_t t = 0; t < shapes; ++t) {
                const std::vector<Vec3>& d = t < kIdentity ? h.identity[t] : t < kIdentity + kExpression ? h.expression[t - kIdentity] : h.neck[t - kIdentity - kExpression];
                moved = h.at;
                for (std::size_t k = 0; k < n; ++k) moved[k] = moved[k] + d[k];
                turnsOf(h, moved, turned);
                for (std::size_t k = 0; k < n; ++k) {
                    const auto put = [&](std::size_t at, Vec3 v, float span) { const float q[3] = {v.x, v.y, v.z}; for (int c = 0; c < 3; ++c) data[at + static_cast<std::size_t>(c)] = static_cast<std::uint16_t>(std::clamp(32768.0f + q[c] / span * 65535.0f, 0.0f, 65535.0f)); };
                    put((t * n + k) * 8, d[k], 0.25f), put((t * n + k) * 8 + 4, turned[k] - plain[k], 4.0f);
                }
            }
            GLuint buffer = 0, tex = 0;
            glGenBuffers(1, &buffer), glBindBuffer(GL_TEXTURE_BUFFER, buffer), glBufferData(GL_TEXTURE_BUFFER, static_cast<GLsizeiptr>(data.size() * 2), data.data(), GL_STATIC_DRAW);
            glGenTextures(1, &tex), glActiveTexture(GL_TEXTURE13), glBindTexture(GL_TEXTURE_BUFFER, tex), (rowsOf ? rowsOf(GL_TEXTURE_BUFFER, 0x805B, buffer) : void()), glActiveTexture(GL_TEXTURE0);
        }
        glGenBuffers(1, &boneRows), glGenTextures(1, &boneTex);
        rowsOf = reinterpret_cast<void (APIENTRY*)(GLenum, GLenum, GLuint)>(SDL_GL_GetProcAddress("glTexBuffer"));
        for (GLuint k = 0; k < 10; ++k) { glEnableVertexAttribArray(k); if (k > 4) glVertexAttribDivisor(k, 1); }
        glGenBuffers(1, &thingInst);

        // The tiles' one net, with a skirt.
        std::vector<float> v; std::vector<std::uint32_t> i;
        constexpr int kW = kGrid + 1;
        for (int b = 0; b < kW; ++b) for (int a = 0; a < kW; ++a) v.insert(v.end(), {static_cast<float>(a), static_cast<float>(b), 0.0f});
        for (int b = 0; b < kGrid; ++b) for (int a = 0; a < kGrid; ++a) {
            const auto p = static_cast<std::uint32_t>(b * kW + a), q = p + 1, r = p + kW, s = r + 1;
            i.insert(i.end(), {p, r, s, p, s, q});        // (all cut the same way: from its corner to the far one, as its parent's are)
        }
        for (int e = 0; e < 4; ++e) for (int a = 0; a < kGrid; ++a) {
            const auto at = [&](int k) { return e == 0 ? k : e == 1 ? kGrid * kW + k : e == 2 ? k * kW : k * kW + kGrid; };
            const auto base = static_cast<std::uint32_t>(v.size() / 3);
            for (const int k : {a, a + 1}) { const int id = at(k); v.insert(v.end(), {static_cast<float>(id % kW), static_cast<float>(id / kW), 1.0f}); }
            const auto p = static_cast<std::uint32_t>(at(a)), q = static_cast<std::uint32_t>(at(a + 1));
            i.insert(i.end(), {p, q, base, q, base + 1, base});
        }
        gridMany = static_cast<GLsizei>(i.size());
        glGenVertexArrays(1, &gridVao), glBindVertexArray(gridVao);
        glGenBuffers(1, &gridVerts), glBindBuffer(GL_ARRAY_BUFFER, gridVerts), glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(v.size() * 4), v.data(), GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 12, nullptr), glVertexAttribPointer(1, 1, GL_FLOAT, GL_FALSE, 12, off(8));
        glGenBuffers(1, &gridOrder), glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gridOrder), glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(i.size() * 4), i.data(), GL_STATIC_DRAW);
        glGenBuffers(1, &gridInst), glBindBuffer(GL_ARRAY_BUFFER, gridInst);
        glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, 32, nullptr), glVertexAttribPointer(6, 4, GL_FLOAT, GL_FALSE, 32, off(16));
        for (const GLuint k : {0u, 1u, 5u, 6u}) { glEnableVertexAttribArray(k); if (k > 4) glVertexAttribDivisor(k, 1); }

        glGenVertexArrays(1, &grassVao), glBindVertexArray(grassVao);
        for (const GLuint k : {5u, 6u, 7u}) glEnableVertexAttribArray(k), glVertexAttribDivisor(k, 1);
        glGenVertexArrays(1, &puffVao), glBindVertexArray(puffVao), glGenBuffers(1, &puffInst), glBindBuffer(GL_ARRAY_BUFFER, puffInst);
        for (const GLuint k : {5u, 6u, 7u}) glVertexAttribPointer(k, 4, GL_FLOAT, GL_FALSE, 48, off((k - 5) * 16)), glEnableVertexAttribArray(k), glVertexAttribDivisor(k, 1);
        glBindVertexArray(0), glActiveTexture(GL_TEXTURE0);
        return !gl::checkError("start");
    }

    // ---- bringing it in ----
    std::atomic<std::uint64_t> spent[4] = {}, made[4] = {};
    template <class Make> void ask(const Make& make) {
        ++waiting;
        JobPool::instance().submit([this, make] {
            if (!closing) { const Uint64 t0 = SDL_GetTicksNS(); Arrived a = make(); const auto e = static_cast<std::size_t>(a.tile ? 0 : a.stand ? 1 : a.mark ? 2 : 3); spent[e] += SDL_GetTicksNS() - t0, ++made[e]; std::lock_guard<std::mutex> l(lock); arrived.push_back(std::move(a)); }
            --waiting;
        });
    }
    void askTile(int l, int x, int z) {
        Tile& t = tiles[keyOf(l, x, z)];
        t.l = l, t.x = x, t.z = z, t.used = frame;
        if (t.asked || t.layer >= 0) return;
        t.asked = true;
        ask([this, l, x, z] { return Arrived{keyOf(l, x, z), makeTile(land, l, x, z), nullptr, nullptr, nullptr}; });
    }
    std::shared_ptr<Stand> standOf(std::shared_ptr<Block> b) const {
        auto s = std::make_shared<Stand>();
        s->x = b->x, s->z = b->z;
        s->inst.reserve(b->things.size());
        for (const Thing& t : b->things) {
            const Basis m = basisFromQuat({static_cast<float>(t.turn[0]) / 32767.0f, static_cast<float>(t.turn[1]) / 32767.0f, static_cast<float>(t.turn[2]) / 32767.0f, static_cast<float>(t.turn[3]) / 32767.0f});
            const Vec3 x = m.x * t.grow.x, y = m.y * t.grow.y, z = m.z * t.grow.z;
            Inst i{{x.x, y.x, z.x, t.at.x, x.y, y.y, z.y, t.at.y, x.z, y.z, z.z, t.at.z}, {t.dye[0], t.dye[1], t.dye[2], t.seed}, 1.0f, 0.0f, 0.0f};
            s->inst.push_back(i);
        }
        s->block = std::move(b);
        return s;
    }
    void askStand(int i, int j) {
        const auto k = keyOf(0, i, j);
        if (stands.count(k)) return;
        stands[k] = nullptr;
        ask([this, i, j, k] { return Arrived{k, nullptr, standOf(places.block(i, j)), nullptr, nullptr}; });
    }
    void askMark(int i, int j) {
        const auto k = keyOf(1, i, j);
        if (j < 0 || marks.count(k)) return;
        marks[k] = nullptr;
        ask([this, i, j, k] { return Arrived{k, nullptr, nullptr, standOf(places.landmarks(i, j, kLandmark)), nullptr}; });
    }
    void askTufts(int i, int j) {
        Tufts& t = tufts[keyOf(2, i, j)];
        t.used = frame;
        if (t.asked) return;
        t.asked = true;
        ask([this, i, j] { auto p = std::make_shared<Tufts>(); makeTufts(land, i, j, *p); return Arrived{keyOf(2, i, j), nullptr, nullptr, nullptr, std::move(p)}; });
    }
    // What has come: into the card's memory, no more than so much of a frame's time.
    void take(double budgetMs) {
        const Uint64 t0 = SDL_GetTicksNS();
        for (;;) {
            Arrived a;
            { std::lock_guard<std::mutex> l(lock); if (arrived.empty()) return; a = std::move(arrived.back()), arrived.pop_back(); }
            if (a.tile) {
                Tile& t = tiles[a.key];
                if (layers.empty()) evict();
                if (layers.empty()) { t.asked = false; continue; }
                t.layer = layers.back(), layers.pop_back(), t.asked = false, t.low = a.tile->low, t.top = a.tile->top, t.used = frame;
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glActiveTexture(GL_TEXTURE2), glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, t.layer, kGrid + 1, kGrid + 1, 1, GL_RGBA, GL_FLOAT, a.tile->high.data());
                for (int m = 0; m < kTintMips; ++m) {
                    glActiveTexture(GL_TEXTURE3), glTexSubImage3D(GL_TEXTURE_2D_ARRAY, m, 0, 0, t.layer, kTint >> m, kTint >> m, 1, GL_RGBA, GL_UNSIGNED_BYTE, a.tile->tint[m].data());
                    glActiveTexture(GL_TEXTURE4), glTexSubImage3D(GL_TEXTURE_2D_ARRAY, m, 0, 0, t.layer, kTint >> m, kTint >> m, 1, GL_RGBA, GL_UNSIGNED_BYTE, a.tile->mask[m].data());
                }
            } else if (a.stand) stands[a.key] = std::move(a.stand);
            else if (a.mark) marks[a.key] = std::move(a.mark);
            else if (a.tuft) {
                Tufts& t = tufts[a.key];
                t.low = a.tuft->low, t.high = a.tuft->high, t.upTo = std::move(a.tuft->upTo);
                if (!t.buffer) glGenBuffers(1, &t.buffer);
                glBindBuffer(GL_ARRAY_BUFFER, t.buffer), glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(a.tuft->made.size() * sizeof(TuftInst)), a.tuft->made.data(), GL_STATIC_DRAW);
            }
            if (static_cast<double>(SDL_GetTicksNS() - t0) * 1e-6 > budgetMs) return;
        }
    }
    void evict() {
        std::vector<std::pair<std::uint64_t, std::uint64_t>> old;
        for (const auto& [k, t] : tiles) if (t.layer >= 0 && t.used + 4 < frame) old.push_back({t.used, k});
        std::sort(old.begin(), old.end());
        for (std::size_t k = 0; k < old.size() && k < 64; ++k) { layers.push_back(tiles[old[k].second].layer); tiles.erase(old[k].second); }
    }
    struct Pick { const Tile* t; int parent, quarter; };
    std::vector<Pick> picks;
    std::vector<std::pair<double, Tile>> wanted;
    int ready = 0, wants = 0;
    const Tile* have(int l, int x, int z) { const auto f = tiles.find(keyOf(l, x, z)); if (f == tiles.end() || f->second.layer < 0) return nullptr; f->second.used = frame; return &f->second; }
    void want(int l, int x, int z, double d) { ++wants; if (const Tile* t = have(l, x, z)) { (void)t, ++ready; return; } Tile t; t.l = l, t.x = x, t.z = z; wanted.push_back({d / sideOf(l), t}); }
    void visit(const Tile* t, int parent, int quarter, double cx, double cz) {
        if (t->l > 0) {
            const double side = sideOf(t->l), dx = std::max({t->x * side - cx, cx - (t->x + 1) * side, 0.0}), dz = std::max({t->z * side - cz, cz - (t->z + 1) * side, 0.0}), d = std::hypot(dx, dz);
            if (d < static_cast<double>(kSplit) * side) {
                const Tile* k[4];
                bool all = true;
                for (int q = 0; q < 4; ++q) { want(t->l - 1, t->x * 2 + (q & 1), t->z * 2 + (q >> 1), d); k[q] = have(t->l - 1, t->x * 2 + (q & 1), t->z * 2 + (q >> 1)); all = all && k[q]; }
                if (all) { for (int q = 0; q < 4; ++q) visit(k[q], t->layer, q, cx, cz); return; }
            }
        }
        picks.push_back({t, parent, quarter});
    }
    float gather(double x, double z, bool whole) {
        int tries = 0;
        for (;;) {
            take(whole ? 1000.0 : 1.6);
            picks.clear(), wanted.clear(), ready = wants = 0;
            const double root = sideOf(kLevels - 1);
            const int rx = static_cast<int>(std::floor(x / root)), rz = static_cast<int>(std::floor(z / root));
            for (int b = -2; b <= 2; ++b) for (int a = -2; a <= 2; ++a) {
                const int i = rx + a, j = rz + b;
                const double dx = std::max({i * root - x, x - (i + 1) * root, 0.0}), dz = std::max({j * root - z, z - (j + 1) * root, 0.0}), d = std::hypot(dx, dz);
                if (d > 21000.0) continue;
                want(kLevels - 1, i, j, d);
                if (const Tile* t = have(kLevels - 1, i, j)) visit(t, -1, 0, x, z);
            }
            std::sort(wanted.begin(), wanted.end(), [](const auto& p, const auto& q) { return p.first < q.first; });
            for (const auto& [d, t] : wanted) { if (!whole && waiting > 60) break; askTile(t.l, t.x, t.z); }
            const int bi = static_cast<int>(std::floor(x / kBlock)), bj = static_cast<int>(std::floor(z / kBlock)), br = static_cast<int>(kBlocksTo / kBlock) + 1;
            for (int r = 0; r <= br; ++r) for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) {
                if (std::max(std::abs(a), std::abs(b)) != r || std::hypot(a, b) * kBlock > kBlocksTo + kBlock) continue;
                if (!whole && waiting > 60) continue;
                ++wants;
                const auto f = stands.find(keyOf(0, bi + a, bj + b));
                if (f == stands.end()) askStand(bi + a, bj + b); else ready += f->second != nullptr;
            }
            const int ci = Land::cellI(x), cj = land.cellJ(x, z);
            for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) askMark(ci + a, cj + b);
            int bare = 0;
            const int ti = static_cast<int>(std::floor(x / kTuft)), tj = static_cast<int>(std::floor(z / kTuft));
            for (int r = 0; r <= 4; ++r) for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) if (std::max(std::abs(a), std::abs(b)) == r) { askTufts(ti + a, tj + b); bare += !tufts[keyOf(2, ti + a, tj + b)].buffer; }
            const float part = static_cast<float>(ready) / static_cast<float>(std::max(wants, 1)) * (bare ? 0.97f : 1.0f);      // (the grass, too, before the light comes back)
            if (!whole || (wanted.empty() && waiting == 0 && [&] { std::lock_guard<std::mutex> l(lock); return arrived.empty(); }())) {
                if (frame % 240 == 0) tidy(x, z);
                return part;
            }
            if (++tries > 20000) return part;
            SDL_Delay(2);
        }
    }
    double alsoX = 0.0, alsoZ = 0.0;
    int also = 0;
    void tidy(double x, double z) {
        if (also > 0) --also;
        std::erase_if(stands, [&](const auto& e) { return e.second && std::hypot(e.second->x + 64.0 - x, e.second->z + 64.0 - z) > kBlocksTo + 700.0 && !(also && std::hypot(e.second->x + 64.0 - alsoX, e.second->z + 64.0 - alsoZ) < kBlocksTo + 700.0); });
        const int ci = Land::cellI(x), cj = land.cellJ(x, z);
        std::erase_if(marks, [&](const auto& e) { return e.second && (std::abs(e.second->block->i - ci) > 12 || std::abs(e.second->block->j - cj) > 12); });
        std::erase_if(tufts, [&](auto& e) { if (e.second.buffer && e.second.used + 200 < frame) { glDeleteBuffers(1, &e.second.buffer); return true; } return false; });
        places.forget(ci, cj, 14);
    }

    // ---- drawing ----
    static Mat4 projOf(const Looks& l, bool rev) {
        Mat4 p;
        for (float& v : p.m) v = 0.0f;
        const float w = l.right - l.left, h = l.up - l.down;
        p.m[0] = 2.0f / w, p.m[5] = 2.0f / h, p.m[8] = (l.right + l.left) / w, p.m[9] = (l.up + l.down) / h, p.m[11] = -1.0f;
        if (rev) p.m[14] = kNear; else p.m[10] = -1.0f, p.m[14] = -2.0f * kNear;
        return p * mat4View(l.basis, Vec3{0, 0, 0});
    }
    struct Cone {      // the four sides of what is seen, from the camera
        Vec3 n[4]; float off = 0.0f;
        explicit Cone(const Looks& l) {
            const Vec3 f = l.basis.z * -1.0f, r = l.basis.x, u = l.basis.y;
            n[0] = normalize(cross(u, f + r * l.left)) , n[1] = normalize(cross(f + r * l.right, u)), n[2] = normalize(cross(f + u * l.down, r)), n[3] = normalize(cross(r, f + u * l.up));
            for (Vec3& v : n) if (dot(v, f) < 0.0f && dot(v, f + r * ((l.left + l.right) * 0.5f) + u * ((l.up + l.down) * 0.5f)) < 0.0f) v = v * -1.0f;
            const Vec3 mid = f + r * ((l.left + l.right) * 0.5f) + u * ((l.up + l.down) * 0.5f);
            for (Vec3& v : n) if (dot(v, mid) < 0.0f) v = v * -1.0f;
            off = length(l.head);
        }
        bool ball(Vec3 p, float r) const { for (const Vec3& v : n) if (dot(v, p) < -r - off) return false; return true; }
        bool box(Vec3 mid, Vec3 half) const { for (const Vec3& v : n) if (dot(v, mid) < -(std::abs(v.x) * half.x + std::abs(v.y) * half.y + std::abs(v.z) * half.z) - off) return false; return true; }
    };
    void common(Program& p, const Scene& s, const Mat4& proj, Vec3 head) {
        glUseProgram(p.id);
        p.set("uProj", proj), p.set("uHead", head), p.set("uOrg", Vec3{static_cast<float>(wrap(s.x)), static_cast<float>(s.y), static_cast<float>(wrap(s.z))});
        const Light& l = s.light;
        p.set("uClose", s.close), p.set("uView", s.view), p.set("uStudio", s.studio ? 1.0f : 0.0f), p.set("uDrink", s.drink), p.set("uSun", l.sun), p.set("uSunColour", l.colour), p.set("uHigh", l.high), p.set("uLow", l.low), p.set("uTime", static_cast<float>(std::fmod(s.time, 36000.0))), p.set("uNight", l.night), p.set("uMist", l.mist), p.set("uWet", l.wet), p.set("uCover", l.cover), p.set("uDrift", l.drift), p.set("uSkyMix", smoothstep(0.0f, 1.0f, skyMix)), p.set("uWind", l.wind);
        if (p("uFromSun[0]") >= 0) { for (int k = 0; k < 3; ++k) { const std::string n = "uFromSun[" + std::to_string(k) + "]"; p.set(n.c_str(), fromSun[k]); } p.set("uTexel", Vec4{2.0f * kReach[0] / kShadow, 2.0f * kReach[1] / kShadow, 2.0f * kReach[2] / kShadow, 0}), p.set("uReach", Vec3{kReach[0] * 0.97f, kReach[1] * 0.97f, kReach[2] * 0.97f}); }
        if (p("uLamps") >= 0) { p.set("uLamps", static_cast<int>(lamps.size())); if (!lamps.empty()) glUniform4fv(p("uLamp[0]"), static_cast<GLsizei>(lamps.size()), &lamps[0].x); }
        p.set("uSize", Vec2{static_cast<float>(wide), static_cast<float>(tall)}), p.set("uNear", kNear), p.set("uReversed", reversed ? 1.0f : 0.0f);
    }
    Mat4 fromSun[3], toSun[3];
    std::vector<Vec4> lamps;
    int wide = 1, tall = 1;

    struct Batch { std::size_t from; int many; int span; };
    std::vector<Inst> sent;
    std::vector<Batch> batches[4];
    std::vector<const Stand*> inOrder;
    std::vector<float> boneSent;
    GLuint boneRows = 0, boneTex = 0;
    void (APIENTRY* rowsOf)(GLenum, GLenum, GLuint) = nullptr;      // glTexBuffer
    void close(int pass) {      // the heaps become one row
        for (std::size_t k = 0; k < heap.size(); ++k) if (!heap[k].empty()) {
            batches[pass].push_back({sent.size(), static_cast<int>(heap[k].size()), static_cast<int>(k)});
            sent.insert(sent.end(), heap[k].begin(), heap[k].end()), heap[k].clear();
        }
    }
    void push(const Model& m, int model, const Inst& i, float d, float size, int coarser) {
        const float see = m.see * size, a = m.reach[0] * size, b = m.reach[1] * size, c = m.leafy ? b * 2.2f : 1e9f;
        if (d > see) return;
        const auto put = [&](int f, float fade) { Inst q = i; q.fade = fade; heap[static_cast<std::size_t>(model * 4 + (f == 3 ? 3 : std::min(f + coarser, 2)))].push_back(q); };
        const float out = 1.0f - smoothstep(see * 0.86f, see, d);
        if (coarser) { put(d < a ? 0 : d < b ? 1 : d < c ? 2 : 3, 1.0f); return; }
        if (out < 0.999f) { put(d < a ? 0 : d < b ? 1 : d < c ? 2 : 3, out); return; }
        // near where one form gives over to the next both are there, each in the other's gaps
        const auto over = [&](float at, int f) { const float t = (d - at * 0.90f) / (at * 0.20f); if (t <= 0.0f || t >= 1.0f) return false; put(f, 1.0f - t), put(f + 1, -(1.0f - t) - 1e-5f); return true; };
        if (over(a, 0)) return;
        if (b < 1e8f && over(b, 1)) return;
        if (c < 1e8f && over(c, 2)) return;
        put(d < a ? 0 : d < b ? 1 : d < c ? 2 : 3, 1.0f);
    }
    // pass 0: what is seen; 1 .. 3: what throws a shadow into each of the sun's looks
    void collect(const Scene& s, const std::vector<Cone>& cones, int pass) {
        const float reach = pass ? kReach[pass - 1] : 0.0f;
        const auto seen = [&](Vec3 p, float r) {
            if (pass) { const Vec3 q{dot(p, sx), dot(p, sy), 0}; return std::abs(q.x) < reach + r && std::abs(q.y) < reach + r; }
            for (const Cone& c : cones) if (c.ball(p, r)) return true;
            return false;
        };
        const auto stand = [&](const Stand& t, float least, float most) {
            const Vec3 o{static_cast<float>(t.x - s.x), static_cast<float>(-s.y), static_cast<float>(t.z - s.z)};
            for (std::size_t k = 0; k < t.inst.size(); ++k) {
                const Thing& th = t.block->things[k];
                const Model& m = lib.all[th.model];
                if (m.see < least || m.see >= most || (pass && !m.shadow)) continue;
                Inst i = t.inst[k];
                i.m[3] += o.x, i.m[7] += o.y, i.m[11] += o.z;
                const Vec3 p{i.m[3], i.m[7], i.m[11]};
                const float grown = std::max({th.grow.x, th.grow.y, std::min(th.grow.z, 30.0f)}), d = length(p), size = std::min(th.grow.x, 1.0f);
                if (d > m.see * size || !seen(p, m.radius * grown)) continue;
                if (pass && (m.radius * grown < 0.35f * static_cast<float>(pass * pass) * 0.25f || d > reach * 1.6f + 60.0f)) continue;
                if (th.how & kTurns) {        // a mill's sails, to the wind
                    const float a = static_cast<float>(std::fmod(s.time * 0.55 * static_cast<double>(s.light.wind) + th.seed, static_cast<double>(kTau))), c = std::cos(a), q = std::sin(a);
                    for (int r = 0; r < 3; ++r) { const float x = i.m[r * 4], y = i.m[r * 4 + 1]; i.m[r * 4] = x * c + y * q, i.m[r * 4 + 1] = y * c - x * q; }
                } else if (th.how & kSwims) {
                    const float t1 = static_cast<float>(std::fmod(s.time, 6000.0)) * 0.9f + static_cast<float>(th.seed), a = 0.022f * std::sin(t1), b = 0.012f * std::sin(t1 * 0.73f + 1.0f);
                    i.m[7] += 0.045f * std::sin(t1 * 0.81f);
                    for (int c = 0; c < 3; ++c) { const float x = i.m[c], y = i.m[4 + c], z = i.m[8 + c]; i.m[c] = x - a * y, i.m[4 + c] = y + a * x - b * z, i.m[8 + c] = z + b * y; }
                }
                i.glow = lampLit(s.light, th.lit, th.seed);
                push(m, th.model, i, d, size, pass ? (m.leafy ? pass : pass - 1) : 0);
            }
        };
        for (const Stand* t : inOrder) {
            const Vec3 mid{static_cast<float>(t->x + 64.0 - s.x), 0.5f * (t->block->low + t->block->high) - static_cast<float>(s.y), static_cast<float>(t->z + 64.0 - s.z)}, half{76.0f, 0.5f * (t->block->high - t->block->low) + 1.0f, 76.0f};
            if (pass) { if (length(Vec3{mid.x, 0, mid.z}) > reach * 1.6f + 160.0f) continue; }
            else { bool any = false; for (const Cone& c : cones) any = any || c.box(mid, half); if (!any) continue; }
            stand(*t, 0.0f, kLandmark);
        }
        if (pass != 1 && pass != 0) { for (const auto& [k, t] : marks) if (t && std::hypot(t->x - s.x, t->z - s.z) < 3500.0) stand(*t, kLandmark, 1e9f); }
        else for (const auto& [k, t] : marks) if (t) stand(*t, kLandmark, 1e9f);
        for (const Actor& a : s.actors) {
            const Model& m = lib.all[static_cast<std::size_t>(a.model)];
            const float grown = std::max({length(a.at.x), length(a.at.y), length(a.at.z)}), d = length(a.at.o);
            if ((pass && (!m.shadow || d > reach * 1.6f + 60.0f || m.see > 15000.0f)) || !seen(a.at.o, m.radius * grown)) continue;
            Inst i{{a.at.x.x, a.at.y.x, a.at.z.x, a.at.o.x, a.at.x.y, a.at.y.y, a.at.z.y, a.at.o.y, a.at.x.z, a.at.y.z, a.at.z.z, a.at.o.z}, {byteOf(std::sqrt(a.dye.x)), byteOf(std::sqrt(a.dye.y)), byteOf(std::sqrt(a.dye.z)), byteOf(a.seed)}, 1.0f, a.glow, a.bones < 0 ? 0.0f : static_cast<float>(a.bones / kBones + 1)};
            push(m, a.model, i, d, std::max(grown, 1.0f), pass > 2 ? 1 : 0);
        }
        close(pass);
    }
    Vec3 sx, sy;
    void things(int pass) {
        glBindVertexArray(thingVao), glBindBuffer(GL_ARRAY_BUFFER, thingInst);
        const auto off = [](std::size_t o) { return reinterpret_cast<const void*>(o); };
        for (int form = 0; form < 4; ++form) for (const Batch& b : batches[pass]) {
            if (b.span % 4 != form) continue;
            const Span& sp = spans[static_cast<std::size_t>(b.span)];
            if (!sp.many) continue;
            const std::size_t o = b.from * sizeof(Inst);
            for (GLuint k = 0; k < 3; ++k) glVertexAttribPointer(5 + k, 4, GL_FLOAT, GL_FALSE, sizeof(Inst), off(o + k * 16));
            glVertexAttribPointer(8, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Inst), off(o + 48)), glVertexAttribPointer(9, 3, GL_FLOAT, GL_FALSE, sizeof(Inst), off(o + 52));
            glDrawElementsInstanced(GL_TRIANGLES, sp.many, GL_UNSIGNED_INT, off(sp.from), b.many);
            triangles += static_cast<std::size_t>(sp.many / 3) * static_cast<std::size_t>(b.many), drawn += static_cast<std::size_t>(b.many);
        }
    }

    void clouds(const Scene& s) {
        const auto strip = [&](int to, int k) {
            glBindFramebuffer(GL_FRAMEBUFFER, skiesTo[to]), glViewport(0, 0, kSkyW, kSkyH), glEnable(GL_SCISSOR_TEST), glScissor(k * kSkyW / kStrips, 0, kSkyW / kStrips, kSkyH);
            glDrawArrays(GL_TRIANGLES, 0, 3), glDisable(GL_SCISSOR_TEST);
        };
        glDisable(GL_DEPTH_TEST), glDisable(GL_BLEND);
        wide = kSkyW, tall = kSkyH;
        common(paint, s, Mat4{}, {0, 0, 0});
        glBindVertexArray(none);
        if (!skyKnown) { for (int k = 0; k < kStrips; ++k) strip(skyA, k), strip(skyB, k); skyKnown = true, skyMix = 0.0f, skyRow = 0; }
        strip(skyC, skyRow++), skyMix = static_cast<float>(skyRow) / static_cast<float>(kStrips);
        if (skyRow == kStrips) { const int a = skyA; skyA = skyB, skyB = skyC, skyC = a, skyRow = 0, skyMix = 0.0f; }
        glActiveTexture(GL_TEXTURE6), glBindTexture(GL_TEXTURE_2D, skies[skyA]), glActiveTexture(GL_TEXTURE7), glBindTexture(GL_TEXTURE_2D, skies[skyB]);
    }
    bool size(Target& t, int w, int h) {
        if (t.w == w && t.h == h) return true;
        if (!t.many) { glGenFramebuffers(1, &t.many), glGenFramebuffers(1, &t.one), glGenFramebuffers(1, &t.last), glGenRenderbuffers(1, &t.manyColour), glGenRenderbuffers(1, &t.manyDepth), glGenTextures(1, &t.colour), glGenTextures(1, &t.deep), glGenTextures(1, &t.lastColour); }
        t.w = w, t.h = h;
        const auto store = [&](GLuint r, GLenum f) { glBindRenderbuffer(GL_RENDERBUFFER, r); if (samples > 1) storageMany(GL_RENDERBUFFER, samples, f, w, h); else glRenderbufferStorage(GL_RENDERBUFFER, f, w, h); };
        store(t.manyColour, GL_RGBA8), store(t.manyDepth, GL_DEPTH_COMPONENT32F);
        glBindFramebuffer(GL_FRAMEBUFFER, t.many), glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, t.manyColour), glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, t.manyDepth);
        bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        const auto tex = [&](GLuint x, GLenum in, GLenum out, GLenum type, GLenum how) {
            glActiveTexture(GL_TEXTURE8), glBindTexture(GL_TEXTURE_2D, x), glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(in), w, h, 0, out, type, nullptr);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, static_cast<GLint>(how)), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, static_cast<GLint>(how)), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        };
        tex(t.colour, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR), tex(t.deep, GL_DEPTH_COMPONENT32F, GL_DEPTH_COMPONENT, GL_FLOAT, GL_NEAREST), tex(t.lastColour, GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, t.one), glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.colour, 0), glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, t.deep, 0);
        ok = ok && glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
        glBindFramebuffer(GL_FRAMEBUFFER, t.last), glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t.lastColour, 0);
        if (!ok) logMessage("lany: a picture of %d by %d cannot be had", w, h);
        return ok;
    }

    void draw(const Scene& s, const Looks* looks, int n, int w, int h, const unsigned* to) {
        ++frame, ++frames, drawn = triangles = 0;
        times.mark("clouds");
        clouds(s);
        times.mark("gathering");
        // the sun's three looks: each keeps to whole takes of its own, so that no edge of a shadow crawls as one walks
        const Vec3 f = s.light.sun;
        sx = normalize(cross(std::abs(f.y) > 0.98f ? Vec3{1, 0, 0} : Vec3{0, 1, 0}, f)), sy = cross(f, sx);
        const Vec3 cam{static_cast<float>(std::fmod(s.x, 256.0)), static_cast<float>(std::fmod(s.y, 256.0)), static_cast<float>(std::fmod(s.z, 256.0))};
        for (int k = 0; k < 3; ++k) {
            const float r = kReach[k], texel = 2.0f * r / kShadow, a = dot(cam, sx), b = dot(cam, sy), ox = std::floor(a / texel) * texel - a, oy = std::floor(b / texel) * texel - b, deep = 1400.0f;
            Mat4 m;
            m.m[0] = sx.x / r, m.m[4] = sx.y / r, m.m[8] = sx.z / r, m.m[12] = -ox / r, m.m[1] = sy.x / r, m.m[5] = sy.y / r, m.m[9] = sy.z / r, m.m[13] = -oy / r;
            m.m[2] = -f.x / deep, m.m[6] = -f.y / deep, m.m[10] = -f.z / deep, m.m[14] = 0.0f, m.m[3] = m.m[7] = m.m[11] = 0.0f, m.m[15] = 1.0f;
            fromSun[k] = m;
            if (reversed) m.m[2] *= 0.5f, m.m[6] *= 0.5f, m.m[10] *= 0.5f, m.m[14] = 0.5f;
            toSun[k] = m;
        }
        std::vector<Cone> cones;
        for (int k = 0; k < n; ++k) cones.emplace_back(looks[k]);
        // lamps near by
        lamps.clear();
        std::vector<std::pair<float, Vec4>> lit;
        for (const auto& [k, t] : stands) if (t && s.light.hour > 0.0f) {
            if (std::hypot(t->x + 64.0 - s.x, t->z + 64.0 - s.z) > 220.0) continue;
            for (const Lamp& q : t->block->lamps) { const Vec3 p{static_cast<float>(q.at.x - s.x), q.y - static_cast<float>(s.y), static_cast<float>(q.at.z - s.z)}; const float g = lampLit(s.light, q.window ? 150 : 255, static_cast<std::uint8_t>(static_cast<int>(q.at.x * 7.0) & 255)), d = length(p); if (g > 0.01f && d < 130.0f) lit.push_back({d, Vec4{p, (q.window ? 1.3f : 3.4f) * g * (1.0f - smoothstep(90.0f, 130.0f, d))}}); }
        }
        std::sort(lit.begin(), lit.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        for (std::size_t k = 0; k < std::min<std::size_t>(lit.size(), 24); ++k) { Vec4 v = lit[k].second; if (lit.size() > 24) v.w *= 1.0f - smoothstep(lit[23].first * 0.7f, lit[23].first, lit[k].first); lamps.push_back(v); }
        sent.clear();
        for (auto& b : batches) b.clear();
        {   // the nearest first: they hide what is behind them before it is painted
            std::vector<std::pair<double, const Stand*>> o;
            o.reserve(stands.size());
            for (const auto& [k, t] : stands) if (t && !t->inst.empty()) o.push_back({std::hypot(t->x + 64.0 - s.x, t->z + 64.0 - s.z), &*t});
            std::sort(o.begin(), o.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            inOrder.clear();
            for (const auto& e : o) inOrder.push_back(e.second);
        }
        for (int p = 0; p < 4; ++p) collect(s, cones, p);
        {   // everybody's bones
            boneSent.resize(std::max<std::size_t>(s.bones.size(), kBones) * 12);
            for (std::size_t k = 0; k < s.bones.size(); ++k) { const Xf& b = s.bones[k]; const float q[12] = {b.x.x, b.y.x, b.z.x, b.o.x, b.x.y, b.y.y, b.z.y, b.o.y, b.x.z, b.y.z, b.z.z, b.o.z}; std::copy(q, q + 12, boneSent.begin() + static_cast<std::ptrdiff_t>(k * 12)); }
            glBindBuffer(GL_TEXTURE_BUFFER, boneRows), glBufferData(GL_TEXTURE_BUFFER, static_cast<GLsizeiptr>(boneSent.size() * 4), boneSent.data(), GL_STREAM_DRAW);
            glActiveTexture(GL_TEXTURE12), glBindTexture(GL_TEXTURE_BUFFER, boneTex), (rowsOf ? rowsOf(GL_TEXTURE_BUFFER, GL_RGBA32F, boneRows) : void()), glActiveTexture(GL_TEXTURE0);
        }
        glBindBuffer(GL_ARRAY_BUFFER, thingInst), glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(sent.size() * sizeof(Inst)), sent.data(), GL_STREAM_DRAW);

        times.mark("shadows");
        glEnable(GL_DEPTH_TEST), glDepthMask(GL_TRUE), glDisable(GL_CULL_FACE), glDisable(GL_BLEND), glEnable(GL_DEPTH_CLAMP);
        glDepthFunc(GL_LEQUAL), glClearDepth(1.0), glEnable(GL_POLYGON_OFFSET_FILL), glPolygonOffset(1.6f, 2.0f);
        for (int k = 0; k < 3; ++k) {
            glBindFramebuffer(GL_FRAMEBUFFER, shadowTo[k]), glViewport(0, 0, kShadow, kShadow), glClear(GL_DEPTH_BUFFER_BIT);
            common(thingShade, s, toSun[k], {0, 0, 0}), things(k + 1);
        }
        glDisable(GL_POLYGON_OFFSET_FILL), glDisable(GL_DEPTH_CLAMP);

        std::vector<float> rows;
        for (int e = 0; e < n; ++e) {
            Target& t = target[e];
            if (!size(t, w, h)) return;
            wide = w, tall = h;
            const Mat4 proj = projOf(looks[e], reversed);
            const Cone& cone = cones[static_cast<std::size_t>(e)];
            glBindFramebuffer(GL_FRAMEBUFFER, t.many), glViewport(0, 0, w, h);
            glClearColor(s.studio ? s.backdrop.x : 0.0f, s.studio ? s.backdrop.y : 0.0f, s.studio ? s.backdrop.z : 0.0f, 1.0f);
            glEnable(GL_DEPTH_TEST), glDepthMask(GL_TRUE), glDepthFunc(reversed ? GL_GEQUAL : GL_LEQUAL), glClearDepth(reversed ? 0.0 : 1.0), glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            if (s.studio) {      // the heads alone: the same things, lit and painted as in the world
                times.mark("things");
                if (samples > 1) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                if (s.wire) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                common(thing, s, proj, looks[e].head), things(0);
                if (s.over) {
                    Scene lines = s; lines.view = 10;
                    glEnable(GL_POLYGON_OFFSET_LINE), glPolygonOffset(reversed ? 1.0f : -1.0f, reversed ? 2.0f : -2.0f), glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
                    common(thing, lines, proj, looks[e].head), things(0);
                    glDisable(GL_POLYGON_OFFSET_LINE);
                }
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL), glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
                times.mark("last");
                glBindFramebuffer(GL_READ_FRAMEBUFFER, t.many), glBindFramebuffer(GL_DRAW_FRAMEBUFFER, t.last), glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            } else {
            // land, and then the sea: the same tiles
            const auto tilesOf = [&](bool wet) {
                rows.clear();
                for (const Pick& p : picks) {
                    const Tile& q = *p.t;
                    if (wet && q.low > 0.25f) continue;
                    const double side = sideOf(q.l);
                    const float x = static_cast<float>(q.x * side - s.x), z = static_cast<float>(q.z * side - s.z), sd = static_cast<float>(side), y0 = (wet ? -0.5f : q.low - sd * 0.03f) - static_cast<float>(s.y), y1 = (wet ? 0.5f : q.top) - static_cast<float>(s.y);
                    if (!cone.box({x + sd * 0.5f, 0.5f * (y0 + y1), z + sd * 0.5f}, {sd * 0.5f, 0.5f * (y1 - y0) + 0.5f, sd * 0.5f})) continue;
                    const float end = kSplit * sd * 2.0f;
                    rows.insert(rows.end(), {x, z, sd, static_cast<float>(q.layer), end * 0.76f, end * 0.985f, static_cast<float>(p.parent), static_cast<float>(p.quarter)});
                }
                glBindVertexArray(gridVao), glBindBuffer(GL_ARRAY_BUFFER, gridInst), glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(rows.size() * 4), rows.data(), GL_STREAM_DRAW);
                if (!rows.empty()) glDrawElementsInstanced(GL_TRIANGLES, gridMany, GL_UNSIGNED_INT, nullptr, static_cast<GLsizei>(rows.size() / 8));
            };
            times.mark("things");
            if (samples > 1) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE), common(thingDeep, s, proj, looks[e].head), things(0);
            glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE), glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
            glDepthFunc(GL_EQUAL), glDepthMask(GL_FALSE), common(thing, s, proj, looks[e].head), things(0);
            glDepthMask(GL_TRUE), glDepthFunc(reversed ? GL_GEQUAL : GL_LEQUAL);
            times.mark("land");      // (after the things that stand on it, so that nothing is painted twice)
            common(ground, s, proj, looks[e].head), tilesOf(false);
            shown = rows.size() / 8;
            if (samples > 1) glEnable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            times.mark("grass");
            common(grass, s, proj, looks[e].head);
            constexpr float kFull = 16.0f, kNone = 128.0f;
            grass.set("uGrass", Vec4{kFull, kNone, 1, 0});
            glBindVertexArray(grassVao);
            for (auto& [k, g] : tufts) {
                if (!g.buffer || g.used + 2 < frame) continue;
                const int gi = static_cast<int>(static_cast<std::int32_t>(static_cast<std::uint32_t>((k >> 28) & 0xFFFFFFFu) << 4) >> 4), gj = static_cast<int>(static_cast<std::int32_t>(static_cast<std::uint32_t>(k & 0xFFFFFFFu) << 4) >> 4);
                const Vec3 o{static_cast<float>(gi * kTuft - s.x), static_cast<float>(-s.y), static_cast<float>(gj * kTuft - s.z)};
                const float dx = std::max({o.x, -o.x - 32.0f, 0.0f}), dz = std::max({o.z, -o.z - 32.0f, 0.0f}), d = std::hypot(dx, dz);
                if (d > kNone || !cone.box({o.x + 16.0f, 0.5f * (g.low + g.high) + o.y, o.z + 16.0f}, {17.0f, 0.5f * (g.high - g.low) + 0.5f, 17.0f})) continue;
                float keep = 1.0f - smoothstep(kFull, kNone, d);
                keep = std::min(keep * keep * 1.10f, 1.0f);
                const int many = g.upTo[static_cast<std::size_t>(std::min(static_cast<int>(keep * 32.0f) + 1, 32))];
                if (!many) continue;
                glBindBuffer(GL_ARRAY_BUFFER, g.buffer);
                glVertexAttribPointer(5, 4, GL_FLOAT, GL_FALSE, sizeof(TuftInst), nullptr), glVertexAttribPointer(6, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(TuftInst), reinterpret_cast<const void*>(16)), glVertexAttribIPointer(7, 4, GL_UNSIGNED_BYTE, sizeof(TuftInst), reinterpret_cast<const void*>(20));
                grass.set("uCorner", o);
                glDrawArraysInstanced(GL_TRIANGLES, 0, 18, many), triangles += static_cast<std::size_t>(many) * 6u;
            }
            glDisable(GL_SAMPLE_ALPHA_TO_COVERAGE);
            times.mark("sky");
            common(sky, s, proj, looks[e].head);
            {
                const Looks& l = looks[e];
                const Vec3 a = l.basis.x * ((l.right - l.left) * 0.5f), b = l.basis.y * ((l.up - l.down) * 0.5f), c = l.basis.z * -1.0f + l.basis.x * ((l.right + l.left) * 0.5f) + l.basis.y * ((l.up + l.down) * 0.5f);
                const float r[9] = {a.x, a.y, a.z, b.x, b.y, b.z, c.x, c.y, c.z};
                glUniformMatrix3fv(sky("uRays"), 1, GL_FALSE, r);
                sky.set("uMoon", s.light.moon), sky.set("uPole", s.light.pole), sky.set("uWheel", s.light.wheel), sky.set("uSunIs", s.light.sunIs);
                glDepthMask(GL_FALSE), glBindVertexArray(none), glDrawArrays(GL_TRIANGLES, 0, 3), glDepthMask(GL_TRUE);
            }
            times.mark("water");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, t.many), glBindFramebuffer(GL_DRAW_FRAMEBUFFER, t.one), glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, t.many);
            glActiveTexture(GL_TEXTURE8), glBindTexture(GL_TEXTURE_2D, t.colour), glActiveTexture(GL_TEXTURE9), glBindTexture(GL_TEXTURE_2D, t.deep);
            glEnable(GL_BLEND), glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE);
            common(sea, s, proj, looks[e].head), sea.set("uWaves", 0.8f + 0.4f * s.light.wind), tilesOf(true);
            common(pond, s, proj, looks[e].head), glBindVertexArray(none);
            for (const auto& [k, m] : marks) if (m) for (const Pond& q : land.cell(m->block->i, m->block->j)->ponds) {
                const Vec3 p{static_cast<float>(q.at.x - s.x), q.level - static_cast<float>(s.y), static_cast<float>(q.at.z - s.z)};
                if (length(p) > 3000.0f || !cone.ball(p, q.r + 3.0f)) continue;
                pond.set("uPond", Vec4{p, q.r * 1.12f + 0.6f}), glDrawArrays(GL_TRIANGLES, 0, 144);
            }
            times.mark("smoke");
            if (!s.puffs.empty()) {
                std::vector<float> q;
                q.reserve(s.puffs.size() * 12);
                for (const Puff& p : s.puffs) q.insert(q.end(), {p.at.x, p.at.y, p.at.z, p.size, p.tint.x, p.tint.y, p.tint.z, p.thick, p.kind, p.turn, p.seed, p.tall});
                glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA), glDepthMask(GL_FALSE);
                common(puff, s, proj, looks[e].head), puff.set("uAcross", looks[e].basis.x), puff.set("uUp", looks[e].basis.y);
                glBindVertexArray(puffVao), glBindBuffer(GL_ARRAY_BUFFER, puffInst), glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(q.size() * 4), q.data(), GL_STREAM_DRAW);
                glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, static_cast<GLsizei>(s.puffs.size())), glDepthMask(GL_TRUE);
            }
            glDisable(GL_BLEND);
            times.mark("last");
            glBindFramebuffer(GL_READ_FRAMEBUFFER, t.many), glBindFramebuffer(GL_DRAW_FRAMEBUFFER, t.last), glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            }
            glBindFramebuffer(GL_FRAMEBUFFER, to[e]), glDisable(GL_DEPTH_TEST);
            glActiveTexture(GL_TEXTURE8), glBindTexture(GL_TEXTURE_2D, t.lastColour);
            glUseProgram(post.id), post.set("uFade", s.fade), post.set("uNarrow", s.narrow), post.set("uMiddle", Vec2{-looks[e].left / (looks[e].right - looks[e].left), -looks[e].down / (looks[e].up - looks[e].down)});
            glBindVertexArray(none), glDrawArrays(GL_TRIANGLES, 0, 3);
        }
        times.end();
        glBindVertexArray(0), glActiveTexture(GL_TEXTURE0), glUseProgram(0);
        gl::checkError("draw");
        // (what others draw over it finds the first place empty of a picture of ours that is not flat)
    }
};

void Renderer::ornament(int layer, const std::uint8_t* sheet) {
    if (!p_->ornTex[0] || layer < 0 || layer >= kOrnDesigns) return;
    std::vector<std::uint8_t> far_(sheet, sheet + static_cast<std::size_t>(kOrnW) * kOrnH * 4);
    for (std::size_t k = 0; k + 3 < far_.size(); k += 4) { const bool on = far_[k + 3] != 0; if (!on) far_[k] = far_[k + 1] = far_[k + 2] = 0; far_[k + 3] = on ? 255 : 0; }
    for (int k = 0; k < 2; ++k) {
        glActiveTexture(GL_TEXTURE14 + static_cast<GLenum>(k)), glBindTexture(GL_TEXTURE_2D_ARRAY, p_->ornTex[k]);
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, layer, kOrnW, kOrnH, 1, GL_RGBA, GL_UNSIGNED_BYTE, k ? far_.data() : sheet);
        if (k) glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    }
    glActiveTexture(GL_TEXTURE0);
}
Renderer::Renderer(const Land& land, const Library& lib, const Places& places) : p_(std::make_unique<Impl>(land, lib, places)) {}
Renderer::~Renderer() { stop(); }
bool Renderer::start() { return p_->start(); }
void Renderer::stop() { if (!p_) return; p_->closing = true; while (p_->waiting > 0) SDL_Delay(1); }
float Renderer::gather(double x, double z, bool whole) { return p_->gather(x, z, whole); }
void Renderer::ahead(double x, double z) { p_->alsoX = x, p_->alsoZ = z, p_->also = 3, p_->gather(x, z, false); }
void Renderer::things(double x, double z) {
    const int i = static_cast<int>(std::floor(x / kBlock)), j = static_cast<int>(std::floor(z / kBlock));
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) { auto& s = p_->stands[keyOf(0, i + a, j + b)]; if (!s) s = p_->standOf(p_->places.block(i + a, j + b)); }
    std::erase_if(p_->stands, [&](const auto& e) { return e.second && std::hypot(e.second->x + 64.0 - x, e.second->z + 64.0 - z) > 600.0; });
}
void Renderer::draw(const Scene& s, const Looks* l, int n, int w, int h, const unsigned* f) { p_->draw(s, l, n, w, h, f); }
std::shared_ptr<Block> Renderer::blockAt(int i, int j) const { const auto f = p_->stands.find(keyOf(0, i, j)); return f == p_->stands.end() || !f->second ? nullptr : f->second->block; }
const std::vector<std::shared_ptr<Block>>& Renderer::around(double x, double z, double far_) {
    p_->around_.clear();
    const int i0 = static_cast<int>(std::floor((x - far_) / kBlock)), i1 = static_cast<int>(std::floor((x + far_) / kBlock)), j0 = static_cast<int>(std::floor((z - far_) / kBlock)), j1 = static_cast<int>(std::floor((z + far_) / kBlock));
    for (int i = i0; i <= i1; ++i) for (int j = j0; j <= j1; ++j) if (auto b = blockAt(i, j)) p_->around_.push_back(std::move(b));
    return p_->around_;
}
void Renderer::log() const {
    logMessage("lany: %d things drawn (with shadows), %.2f million triangles without the land, %d tiles seen, %d there, %d squares of things, %d of grass, %d still asked for", static_cast<int>(p_->drawn), static_cast<double>(p_->triangles) * 1e-6, static_cast<int>(p_->shown), static_cast<int>(p_->tiles.size()), static_cast<int>(p_->stands.size()), static_cast<int>(p_->tufts.size()), p_->waiting.load());
    { static const char* const what[] = {"tiles", "blocks", "landmarks", "grass"}; for (std::size_t k = 0; k < 4; ++k) logMessage("made: %-10s %6d, %.2f ms each", what[k], static_cast<int>(p_->made[k]), static_cast<double>(p_->spent[k]) * 1e-6 / static_cast<double>(std::max<std::uint64_t>(p_->made[k], 1))); }
    for (const auto& t : p_->times.parts) if (t.n) logMessage("time: %-12s card %6.2f ms, processor %6.2f ms", t.name, t.gpu / t.n, t.cpu / t.n);
}

}  // namespace lany
