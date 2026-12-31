// What people have built inland: houses and all that stands about them.
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

const Vec3 kLime{0.70f, 0.665f, 0.585f}, kOldWood{0.200f, 0.165f, 0.125f}, kGreyWood{0.235f, 0.205f, 0.165f}, kNewWood{0.330f, 0.215f, 0.115f}, kStraw{0.315f, 0.235f, 0.128f}, kIron{0.085f, 0.080f, 0.078f};
const Vec3 kPaints[4] = {{0.060f, 0.165f, 0.300f}, {0.065f, 0.150f, 0.095f}, {0.080f, 0.215f, 0.330f}, {0.090f, 0.055f, 0.036f}};

// A roof of thatch over a house `half` wide each way, hipped: from its eaves, thick and round, to the ridge.
void thatch(Mesh& m, Vec2 half, float eave, float high, float over, float ridge, int fine, Vec3 straw, std::uint64_t seed, bool crest) {
    const float a = half.x + over, b = half.y + over;
    const int n = fine * 4;
    const auto outline = [&](float t, float x, float z, float round_) {   // a rectangle with round corners
        std::vector<Vec3> p;
        for (int k = 0; k < n; ++k) {
            const float q = kTau * (static_cast<float>(k) + 0.5f) / static_cast<float>(n), c = std::cos(q), s = std::sin(q), e = 2.0f / round_;
            p.push_back({x * sign(c) * std::pow(std::abs(c), e), t, z * sign(s) * std::pow(std::abs(s), e)});
        }
        return p;
    };
    Rng r(seed);
    std::vector<float> uneven;
    for (int k = 0; k < n; ++k) uneven.push_back(r.range(-1.0f, 1.0f));
    m.of(Thatch, straw);
    std::vector<std::vector<Vec3>> rows;
    std::vector<float> shade;
    const auto row = [&](float y, float x, float z, float rnd, float wob, float s) { auto p = outline(y, x, z, rnd); for (int k = 0; k < n; ++k) p[static_cast<std::size_t>(k)].y += wob * uneven[static_cast<std::size_t>(k)]; rows.push_back(p), shade.push_back(s); };
    row(eave + 0.10f, half.x - 0.05f, half.y - 0.05f, 9.0f, 0.0f, 0.25f);      // under the eaves
    row(eave - 0.12f, a - 0.16f, b - 0.16f, 7.0f, 0.02f, 0.45f);
    row(eave - 0.10f, a - 0.03f, b - 0.03f, 7.0f, 0.03f, 0.70f);
    row(eave + 0.06f, a, b, 7.0f, 0.03f, 0.95f);
    row(eave + 0.24f, a - 0.09f, b - 0.09f, 7.0f, 0.02f, 1.0f);
    const int up = fine >= 8 ? 7 : fine >= 5 ? 3 : 1;
    for (int k = 1; k <= up; ++k) {
        const float t = static_cast<float>(k) / static_cast<float>(up), y = lerp(eave + 0.24f, high, t) + 0.10f * std::sin(kPi * t);
        row(y, lerp(a - 0.09f, ridge, t), lerp(b - 0.09f, 0.10f, t), lerp(7.0f, 5.0f, t), 0.03f * (1.0f - t), 1.0f);
    }
    m.sheet(rows, true, true, &shade);
    if (crest) {
        m.tint = straw * 1.12f;
        m.tube({{-ridge - 0.12f, high - 0.02f, 0}, {-ridge * 0.4f, high + 0.07f, 0}, {ridge * 0.4f, high + 0.07f, 0}, {ridge + 0.12f, high - 0.02f, 0}}, {0.17f, 0.19f, 0.19f, 0.17f}, 9);
        m.of(Wood, kGreyWood);
        for (float x = -ridge; x <= ridge + 0.01f; x += std::max(ridge * 0.34f, 0.5f)) m.rod({x - 0.03f, high - 0.32f, -0.42f}, {x + 0.05f, high + 0.40f, 0.20f}, 0.035f, 5), m.rod({x + 0.05f, high - 0.32f, 0.42f}, {x - 0.03f, high + 0.40f, -0.20f}, 0.035f, 5);
    }
}

// A window in a wall that looks along -z, its middle at `c`.
void window_(Mesh& m, Vec3 c, float w, float h, Vec3 paint, bool shutters, int fine) {
    m.of(Window, {0.030f, 0.038f, 0.045f}), m.ao = 0.8f;
    m.quad({c.x + w * 0.5f, c.y - h * 0.5f, c.z - 0.012f}, {c.x - w * 0.5f, c.y - h * 0.5f, c.z - 0.012f}, {c.x - w * 0.5f, c.y + h * 0.5f, c.z - 0.012f}, {c.x + w * 0.5f, c.y + h * 0.5f, c.z - 0.012f});
    m.ao = 1.0f, m.of(Wood, paint);
    const float t = 0.085f, d = 0.07f;
    const auto bar = [&](float x0, float y0, float x1, float y1, float deep) { m.box({c.x + x0, c.y + y0, c.z - deep}, {c.x + x1, c.y + y1, c.z + 0.01f}, true); };
    bar(-w * 0.5f - t, -h * 0.5f - t, -w * 0.5f, h * 0.5f + t, d), bar(w * 0.5f, -h * 0.5f - t, w * 0.5f + t, h * 0.5f + t, d), bar(-w * 0.5f, h * 0.5f, w * 0.5f, h * 0.5f + t, d), bar(-w * 0.5f, -h * 0.5f - t, w * 0.5f, -h * 0.5f, d);
    if (fine > 1) return;
    m.tint = kLime;
    bar(-0.018f, -h * 0.5f, 0.018f, h * 0.5f, 0.035f), bar(-w * 0.5f, h * 0.16f, w * 0.5f, h * 0.16f + 0.036f, 0.035f);
    m.tint = paint;
    bar(-w * 0.5f - t - 0.05f, -h * 0.5f - t - 0.05f, w * 0.5f + t + 0.05f, -h * 0.5f - t, d + 0.06f);
    if (fine == 0) {   // the carved board above
        bar(-w * 0.5f - t - 0.06f, h * 0.5f + t, w * 0.5f + t + 0.06f, h * 0.5f + t + 0.06f, d + 0.03f);
        for (int k = -2; k <= 2; ++k) m.lathe({{0.0f, c.y + h * 0.5f + t + 0.06f}, {0.045f, c.y + h * 0.5f + t + 0.09f}, {0.0f, c.y + h * 0.5f + t + (k ? 0.13f : 0.19f)}}, 5), m.at = m.at;
    }
    if (shutters) for (const float s : {-1.0f, 1.0f}) {
        const float x = s * (w * 0.5f + t + 0.03f + w * 0.24f);
        bar(x - w * 0.24f, -h * 0.5f, x + w * 0.24f, h * 0.5f, 0.045f);
        if (fine == 0) m.tint = lerp(paint, kLime, 0.55f), bar(x - w * 0.15f, -h * 0.38f, x + w * 0.15f, -h * 0.06f, 0.058f), bar(x - w * 0.15f, h * 0.06f, x + w * 0.15f, h * 0.38f, 0.058f), m.tint = paint;
    }
}
void door_(Mesh& m, Vec3 foot, float w, float h, Vec3 paint, int fine) {
    m.of(Wood, paint * 0.85f), m.ao = 0.9f;
    m.box({foot.x - w * 0.5f, foot.y, foot.z - 0.05f}, {foot.x + w * 0.5f, foot.y + h, foot.z + 0.01f});
    if (fine == 0) {
        m.tint = paint * 1.25f;
        for (int k = 0; k < 2; ++k) for (int q = 0; q < 2; ++q) m.box({foot.x + (static_cast<float>(k) - 0.95f) * w * 0.42f, foot.y + h * (0.10f + 0.45f * static_cast<float>(q)), foot.z - 0.075f}, {foot.x + (static_cast<float>(k) - 0.10f) * w * 0.42f + 0.02f, foot.y + h * (0.46f + 0.45f * static_cast<float>(q)), foot.z});
        m.of(Metal, kIron), m.rod({foot.x + w * 0.38f, foot.y + h * 0.48f, foot.z - 0.13f}, {foot.x + w * 0.38f, foot.y + h * 0.58f, foot.z - 0.13f}, 0.014f, 5);
    }
    m.of(Wood, paint), m.ao = 1.0f;
    for (const float s : {-1.0f, 1.0f}) m.box({foot.x + s * w * 0.5f - (s < 0 ? 0.10f : 0.0f), foot.y, foot.z - 0.09f}, {foot.x + s * w * 0.5f + (s > 0 ? 0.10f : 0.0f), foot.y + h + 0.10f, foot.z});
    m.box({foot.x - w * 0.5f, foot.y + h, foot.z - 0.09f}, {foot.x + w * 0.5f, foot.y + h + 0.10f, foot.z});
}

Model khata(int plan) {
    Model o;
    Rng r(1000u + static_cast<unsigned>(plan) * 17u);
    const float L = r.range(4.3f, 6.2f), W = r.range(2.6f, 3.1f), foot = 0.38f, wall = 2.52f, high = foot + wall + r.range(2.7f, 3.3f), ridge = (L - W * 0.88f) + 0.35f, door = L * (plan % 3 == 0 ? 0.0f : plan % 3 == 1 ? -0.22f : 0.24f);
    const Vec3 paint = kPaints[plan % 4], plinth = plan % 3 == 0 ? Vec3{0.30f, 0.165f, 0.080f} : plan % 3 == 1 ? Vec3{0.145f, 0.205f, 0.270f} : Vec3{0.25f, 0.20f, 0.15f};
    const Vec3 straw = lerp(kStraw, plan % 2 ? Vec3{0.255f, 0.215f, 0.155f} : Vec3{0.375f, 0.265f, 0.120f}, r.unit());
    const bool porch = plan % 4 == 1, wattled = plan % 4 == 3;
    for (int l = 0; l < 3; ++l) {
        Mesh& m = o.lod[l];
        m.of(Masonry, plinth);
        m.box({-L - 0.08f, -0.8f, -W - 0.08f}, {L + 0.08f, foot, W + 0.08f});
        m.of(Whitewash, kLime);
        const int n = l ? 1 : 3;      // the walls, dark under the eaves and by the ground
        for (int s = 0; s < 4; ++s) {
            const float len = s % 2 ? W : L, off = s % 2 ? L : W;
            const Xf t = turnY(static_cast<float>(s) * kPi * 0.5f);
            for (int k = 0; k < n; ++k) {
                const float y0 = foot + wall * static_cast<float>(k) / static_cast<float>(n), y1 = foot + wall * static_cast<float>(k + 1) / static_cast<float>(n);
                const auto sh = [&](float y) { const float f = (y - foot) / wall; return lerp(0.72f, 1.0f, smoothstep(0.0f, 0.3f, f)) * lerp(1.0f, 0.42f, smoothstep(0.55f, 1.0f, f)); };
                m.quad(t.point({len, y0, -off}), t.point({-len, y0, -off}), t.point({-len, y1, -off}), t.point({len, y1, -off}), sh(y0), sh(y0), sh(y1), sh(y1));
            }
        }
        thatch(m, {L, W}, foot + wall - 0.02f, high, 0.72f, ridge, l == 0 ? 12 : l == 1 ? 6 : 3, straw, 40u + static_cast<unsigned>(plan), l < 2);
        const float cx = door + (door > 0 ? -1.4f : 1.4f);
        o.chimney = {cx, high + 0.8f, 0.4f};
        m.of(Whitewash, kLime * 0.92f), m.box({cx - 0.30f, high - 1.3f, 0.12f}, {cx + 0.30f, high + 0.62f, 0.66f});
        m.of(Brick, {0.28f, 0.125f, 0.075f}), m.box({cx - 0.36f, high + 0.62f, 0.06f}, {cx + 0.36f, high + 0.76f, 0.72f});
        if (l == 2) {
            m.of(Window, {0.03f, 0.038f, 0.045f});
            for (const float x : {-L * 0.72f, L * 0.72f}) m.quad({x + 0.42f, foot + 0.9f, -W - 0.02f}, {x - 0.42f, foot + 0.9f, -W - 0.02f}, {x - 0.42f, foot + 1.85f, -W - 0.02f}, {x + 0.42f, foot + 1.85f, -W - 0.02f});
            continue;
        }
        const float wy = foot + 1.36f;
        for (int k = 0; k < 4; ++k) {
            const float x = L * (-0.78f + 0.52f * static_cast<float>(k));
            if (std::abs(x - door) < 1.25f) continue;
            window_(m, {x, wy, -W}, 0.72f, 0.92f, paint, plan % 5 != 2, l);
        }
        door_(m, {door, foot, -W}, 0.98f, 1.92f, paint, l);
        for (int s = 1; s < 4; ++s) {      // the ends and the back
            const Xf was = m.at;
            m.at = was * turnY(static_cast<float>(s) * kPi * 0.5f);
            const float len = s % 2 ? W : L, off = s % 2 ? L : W;
            if (s % 2) window_(m, {len * 0.05f, wy, -off}, 0.66f, 0.84f, paint, false, l);
            else window_(m, {-len * 0.5f, wy, -off}, 0.62f, 0.8f, paint, false, l), window_(m, {len * 0.5f, wy, -off}, 0.62f, 0.8f, paint, false, l);
            m.at = was;
        }
        // The bench of clay along the wall, and the step.
        m.of(Whitewash, plinth * 1.2f), m.ao = 0.85f;
        if (door > -L * 0.5f) m.box({-L + 0.2f, -0.6f, -W - 0.52f}, {door - 0.75f, foot + 0.06f, -W - 0.08f});
        if (door < L * 0.5f) m.box({door + 0.75f, -0.6f, -W - 0.52f}, {L - 0.2f, foot + 0.06f, -W - 0.08f});
        m.of(Masonry, {0.24f, 0.22f, 0.19f}), m.box({door - 0.7f, -0.6f, -W - 0.75f}, {door + 0.7f, foot * 0.45f, -W - 0.05f}), m.ao = 1.0f;
        if (porch) {
            m.of(Wood, paint);
            for (const float s : {-1.0f, 1.0f}) m.box({door + s * 0.95f - 0.06f, -0.4f, -W - 1.45f}, {door + s * 0.95f + 0.06f, foot + 2.05f, -W - 1.33f}), m.beam({door + s * 0.95f, foot + 0.85f, -W - 1.39f}, {door + s * 0.95f, foot + 0.85f, -W}, 0.05f, 0.08f);
            m.of(Shingle, kOldWood);
            const float y = foot + 2.05f, t = foot + 2.75f, z0 = -W - 1.65f, z1 = -W + 0.9f;
            m.quad({door - 1.25f, y, z0}, {door - 1.25f, y, z1}, {door, t, z1}, {door, t, z0}), m.quad({door + 1.25f, y, z1}, {door + 1.25f, y, z0}, {door, t, z0}, {door, t, z1});
            m.of(Wood, kLime * 0.8f), m.face({door + 1.15f, y, z0 + 0.1f}, {door - 1.15f, y, z0 + 0.1f}, {door, t - 0.05f, z0 + 0.1f});
        }
        if (l == 0) {
            if (wattled) { m.of(Wood, {0.24f, 0.17f, 0.10f}); for (int k = 0; k < 5; ++k) m.rod({-L - 0.12f, foot + 1.9f, -W * 0.7f + 0.3f * static_cast<float>(k)}, {-L - 0.12f, foot + 1.2f + 0.05f * static_cast<float>(k % 2), -W * 0.7f + 0.3f * static_cast<float>(k)}, 0.05f, 5); }   // onions, hung up to dry
            m.of(Plain, {0.30f, 0.125f, 0.060f});            // pots on the bench
            for (int k = 0; k < 3; ++k) { const Xf was = m.at; m.at = was * move(L - 0.55f - 0.34f * static_cast<float>(k), foot + 0.06f, -W - 0.30f); m.lathe({{0.07f, 0.0f}, {0.12f, 0.10f}, {0.10f, 0.19f}, {0.075f, 0.22f}, {0.095f, 0.26f}}, 9); m.at = was; }
        }
    }
    o.solids.push_back({{0, 1.3f, 0}, {L + 0.05f, 2.2f, W + 0.05f}}), o.solids.push_back({{0, 0.0f, -W - 0.3f}, {L - 0.2f, foot + 0.06f, 0.24f}});
    o.see = 5200.0f, o.reach[0] = 48.0f, o.reach[1] = 240.0f;
    return o;
}

inline float lump(Vec3 d) { return std::sin(d.x * 5.1f + 1.0f) * std::sin(d.y * 4.3f + 2.0f) * std::cos(d.z * 4.7f); }

// Boards and thatch, no windows; `open`: one side of it is.
Model outhouse(float L, float W, float wall, bool open, bool straw, Vec3 wood, int seed) {
    Model o;
    for (int l = 0; l < 3; ++l) {
        Mesh& m = o.lod[l];
        m.of(Masonry, {0.21f, 0.19f, 0.165f}), m.box({-L - 0.05f, -0.8f, -W - 0.05f}, {L + 0.05f, 0.22f, W + 0.05f});
        m.of(Wood, wood);
        for (int s = 0; s < 4; ++s) {
            if (open && s == 0) continue;
            const float len = s % 2 ? W : L, off = s % 2 ? L : W;
            const Xf t = turnY(static_cast<float>(s) * kPi * 0.5f);
            if (l == 0) {
                const int n = static_cast<int>(len * 2.0f / 0.24f);
                Rng r(static_cast<unsigned>(seed * 7 + s));
                for (int k = 0; k < n; ++k) {      // board by board
                    const float a = len * 2.0f * static_cast<float>(k) / static_cast<float>(n) - len, b = a + len * 2.0f / static_cast<float>(n) - 0.012f, out = r.range(0.0f, 0.025f);
                    m.tint = wood * r.range(0.78f, 1.18f);
                    m.quad(t.point({b, 0.22f, -off - out}), t.point({a, 0.22f, -off - out}), t.point({a, wall, -off - out}), t.point({b, wall, -off - out}), 0.75f, 0.75f, 0.45f, 0.45f);
                }
                m.tint = wood * 0.35f, m.quad(t.point({len, 0.2f, -off + 0.03f}), t.point({-len, 0.2f, -off + 0.03f}), t.point({-len, wall, -off + 0.03f}), t.point({len, wall, -off + 0.03f}));
            } else m.tint = wood, m.quad(t.point({len, 0.2f, -off}), t.point({-len, 0.2f, -off}), t.point({-len, wall, -off}), t.point({len, wall, -off}), 0.75f, 0.75f, 0.45f, 0.45f);
        }
        m.tint = wood * 0.9f;
        for (const float x : {-L, L}) for (const float z : {-W, W}) m.box({x - 0.09f, -0.3f, z - 0.09f}, {x + 0.09f, wall + 0.05f, z + 0.09f});
        if (!open && l < 2) {       // the big doors
            m.tint = wood * 0.72f;
            for (const float s : {-1.0f, 1.0f}) { m.box({std::min(0.03f * s, 1.25f * s), 0.2f, -W - 0.09f}, {std::max(0.03f * s, 1.25f * s), wall - 0.25f, -W - 0.03f}); if (l == 0) m.beam({0.12f * s, 0.35f, -W - 0.12f}, {1.15f * s, wall - 0.4f, -W - 0.12f}, 0.10f, 0.05f, {0, 0, 1}); }
        }
        if (open && l < 2) { m.of(Straw, {0.36f, 0.265f, 0.125f}), m.blob({-L * 0.35f, 0.2f, W * 0.35f}, {L * 0.55f, wall * 0.62f, W * 0.6f}, 7, 12, [](Vec3 d) { return 1.0f + 0.08f * lump(d); }), m.of(Wood, wood), m.beam({-L, wall - 0.05f, -W}, {L, wall - 0.05f, -W}, 0.14f, 0.16f); }
        if (straw) thatch(m, {L, W}, wall, wall + W * 0.98f, 0.55f, std::max(L - W * 0.75f, 0.3f), l == 0 ? 10 : l == 1 ? 5 : 3, Vec3{0.265f, 0.215f, 0.145f}, static_cast<unsigned>(seed) + 80u, l < 1);
        else {
            m.of(Shingle, kGreyWood);
            const float t = wall + W * 0.85f, e = 0.4f;
            for (const float s : {-1.0f, 1.0f}) m.quad({-L - e, wall - 0.15f, s * (W + e)}, {L + e, wall - 0.15f, s * (W + e)}, {L + e, t, 0}, {-L - e, t, 0});
            m.of(Wood, wood * 0.9f);
            for (const float s : {-1.0f, 1.0f}) m.face({s * L, wall, -W}, {s * L, wall, W}, {s * L, t - 0.2f, 0});
        }
    }
    if (open) { for (const float s : {-1.0f, 1.0f}) o.solids.push_back({{s * L, wall * 0.5f, 0}, {0.12f, wall * 0.5f, W}}); o.solids.push_back({{0, wall * 0.5f, W}, {L, wall * 0.5f, 0.12f}}); }
    else o.solids.push_back({{0, wall * 0.5f, 0}, {L + 0.05f, wall * 0.5f + 0.6f, W + 0.05f}});
    o.see = 4200.0f, o.reach[0] = 40.0f, o.reach[1] = 170.0f;
    return o;
}

Model small(float see, float a, const std::function<void(Mesh&, int)>& make, std::vector<Solid> s = {}, int lods = 2) {
    Model o;
    for (int l = 0; l < lods; ++l) make(o.lod[l], l);
    o.see = see, o.reach[0] = a, o.reach[1] = 1e9f, o.solids = std::move(s);
    return o;
}

void wheel(Mesh& m, Vec3 c, float r, int fine, Vec3 wood) {   // it turns about x
    const Xf was = m.at;
    m.at = was * move(c) * turnZ(kPi * 0.5f);
    m.of(Wood, wood);
    m.lathe({{r - 0.07f, -0.035f}, {r, -0.035f}, {r, 0.035f}, {r - 0.07f, 0.035f}, {r - 0.07f, -0.035f}}, fine ? 10 : 20);
    m.of(Metal, kIron), m.lathe({{r + 0.001f, -0.037f}, {r + 0.012f, -0.03f}, {r + 0.012f, 0.03f}, {r + 0.001f, 0.037f}}, fine ? 10 : 20);
    m.of(Wood, wood), m.lathe({{0.0f, -0.11f}, {0.06f, -0.11f}, {0.085f, 0.0f}, {0.06f, 0.11f}, {0.0f, 0.11f}}, 9);
    for (int k = 0; k < (fine ? 6 : 10); ++k) { const float a = kTau * static_cast<float>(k) / (fine ? 6.0f : 10.0f); m.rod({0, 0, 0}, {std::cos(a) * (r - 0.05f), 0, std::sin(a) * (r - 0.05f)}, 0.02f, fine ? 3 : 5, false); }
    m.at = was;
}

Model church(int) {
    Model o;
    const Vec3 dome{0.085f, 0.185f, 0.140f}, trim{0.115f, 0.180f, 0.235f};
    for (int l = 0; l < 3; ++l) {
        Mesh& m = o.lod[l];
        const int s8 = 8, r = l == 0 ? 24 : l == 1 ? 14 : 8;
        const auto drum = [&](Vec3 at, float half, float y0, float y1, float cap, float scale) {     // eight walls, a cornice, a pear-shaped dome, a lantern, a cross
            const Xf was = m.at;
            m.at = was * move(at);
            m.of(Whitewash, kLime * 1.05f), m.lathe({{half, y0}, {half, y1}}, s8, 1, 1, true, kPi / 8);
            m.of(Wood, kLime), m.lathe({{half, y1 - 0.25f}, {half + 0.30f, y1 - 0.05f}, {half + 0.30f, y1 + 0.12f}, {half - 0.1f, y1 + 0.2f}}, s8, 1, 1, true, kPi / 8);
            m.of(Copper, dome);
            const float w = half + 0.12f;
            m.lathe({{w, y1 + 0.15f}, {w * 0.93f, y1 + cap * 0.10f}, {w * 0.99f, y1 + cap * 0.24f}, {w * 0.93f, y1 + cap * 0.40f}, {w * 0.70f, y1 + cap * 0.58f}, {w * 0.42f, y1 + cap * 0.72f}, {w * 0.28f, y1 + cap * 0.84f}, {w * 0.26f, y1 + cap * 0.95f}}, r);
            m.of(Whitewash, kLime), m.lathe({{w * 0.23f, y1 + cap * 0.92f}, {w * 0.23f, y1 + cap * 1.12f}}, s8, 1, 1, true);
            m.of(Copper, dome), m.lathe({{w * 0.30f, y1 + cap * 1.11f}, {w * 0.34f, y1 + cap * 1.20f}, {w * 0.24f, y1 + cap * 1.32f}, {w * 0.06f, y1 + cap * 1.44f}, {0.03f, y1 + cap * 1.52f}}, std::max(r / 2, 6));
            m.of(Metal, {0.55f, 0.38f, 0.10f});
            const float c = y1 + cap * 1.52f, k = scale;
            m.box({-0.035f, c - 0.1f, -0.035f}, {0.035f, c + 1.45f * k, 0.035f}), m.box({-0.42f * k, c + 0.92f * k, -0.03f}, {0.42f * k, c + 1.0f * k, 0.03f}), m.box({-0.2f * k, c + 1.18f * k, -0.03f}, {0.2f * k, c + 1.25f * k, 0.03f}), m.beam({-0.24f * k, c + 0.56f * k, 0}, {0.24f * k, c + 0.38f * k, 0}, 0.06f, 0.07f);
            if (l < 2) for (int q = 0; q < s8; ++q) {       // tall windows with round heads
                const Xf w2 = m.at;
                m.at = w2 * turnY(kTau * static_cast<float>(q) / s8);
                const float f = half * std::cos(kPi / 8), ww = half * 0.17f, h0 = lerp(y0, y1, 0.42f), h1 = lerp(y0, y1, 0.80f);
                m.of(Window, {0.03f, 0.038f, 0.045f});
                std::vector<Vec3> arc;
                for (int e = 0; e <= 8; ++e) { const float a = kPi * static_cast<float>(e) / 8.0f; arc.push_back({ww * std::cos(a), h1 + ww * std::sin(a), -f - 0.015f}); }
                m.quad({ww, h0, -f - 0.015f}, {-ww, h0, -f - 0.015f}, {-ww, h1, -f - 0.015f}, {ww, h1, -f - 0.015f});
                for (int e = 0; e < 8; ++e) m.face({0, h1, -f - 0.015f}, arc[static_cast<std::size_t>(e) + 1], arc[static_cast<std::size_t>(e)]);
                m.of(Wood, trim);
                for (int e = 0; e < 8; ++e) m.beam(arc[static_cast<std::size_t>(e)] * 1.0f + Vec3{0, 0, -0.03f}, arc[static_cast<std::size_t>(e) + 1] + Vec3{0, 0, -0.03f}, 0.08f, 0.10f, {0, 0, 1});
                m.box({-ww - 0.10f, h0 - 0.12f, -f - 0.09f}, {-ww, h1, -f}), m.box({ww, h0 - 0.12f, -f - 0.09f}, {ww + 0.10f, h1, -f}), m.box({-ww - 0.18f, h0 - 0.24f, -f - 0.13f}, {ww + 0.18f, h0 - 0.12f, -f});
                m.at = w2;
            }
            m.at = was;
        };
        m.of(Masonry, {0.25f, 0.23f, 0.20f});
        for (const float z : {-9.2f, 0.0f, 8.4f}) { const float h = z == 0.0f ? 4.9f : 3.7f; m.lathe({{h + 0.35f, -1.6f}, {h + 0.35f, 0.75f}, {h, 0.8f}}, s8, 1, 1, true, kPi / 8); (void)z; const Xf w = m.at; m.at = w; }
        const auto base = [&](float z, float half) { const Xf w = m.at; m.at = w * move(0, 0, z); m.lathe({{half + 0.35f, -1.6f}, {half + 0.35f, 0.75f}, {0, 0.78f}}, s8, 1, 1, true, kPi / 8); m.at = w; };
        base(-8.2f, 3.6f), base(0.0f, 4.9f), base(7.6f, 3.6f);
        drum({0, 0, 0}, 4.7f, 0.7f, 8.6f, 5.6f, 1.1f), drum({0, 0, -8.2f}, 3.3f, 0.7f, 6.2f, 3.9f, 0.85f), drum({0, 0, 7.6f}, 3.3f, 0.7f, 6.2f, 3.9f, 0.85f);
        // the porch and its door, to the west
        if (l < 2) {
            m.of(Wood, trim);
            const Xf w = m.at;
            m.at = w * move(0, 0.75f, -8.2f - 3.3f * std::cos(kPi / 8));
            m.box({-0.95f, 0, -0.10f}, {0.95f, 2.7f, 0.0f}), m.of(Wood, {0.16f, 0.09f, 0.05f}), m.box({-0.8f, 0, -0.16f}, {-0.02f, 2.5f, -0.05f}), m.box({0.02f, 0, -0.16f}, {0.8f, 2.5f, -0.05f});
            m.of(Wood, kLime);
            for (const float x : {-1.6f, 1.6f}) m.rod({x, -0.9f, -1.9f}, {x, 2.9f, -1.9f}, 0.11f, 9);
            m.of(Shingle, kOldWood), m.quad({-2.0f, 2.85f, -2.3f}, {-2.0f, 2.85f, 0.3f}, {0, 3.9f, 0.3f}, {0, 3.9f, -2.3f}), m.quad({2.0f, 2.85f, 0.3f}, {2.0f, 2.85f, -2.3f}, {0, 3.9f, -2.3f}, {0, 3.9f, 0.3f});
            m.of(Masonry, {0.27f, 0.25f, 0.215f});
            for (int k = 0; k < 4; ++k) m.box({-1.9f - 0.15f * static_cast<float>(k), -1.6f, -2.3f - 0.32f * static_cast<float>(k + 1)}, {1.9f + 0.15f * static_cast<float>(k), -0.02f - 0.18f * static_cast<float>(k), 0.0f});
            m.at = w;
        }
        // the belfry, by itself
        const Xf w = m.at;
        m.at = w * move(11.5f, 0, -7.0f);
        m.of(Masonry, {0.25f, 0.23f, 0.20f}), m.box({-2.6f, -1.6f, -2.6f}, {2.6f, 0.6f, 2.6f});
        m.of(Wood, kLime * 0.95f), m.box({-2.3f, 0.6f, -2.3f}, {2.3f, 5.6f, 2.3f});
        m.of(Shingle, kOldWood), m.lathe({{4.1f, 5.45f}, {2.75f, 6.4f}}, 4, 1, 1, true, kPi / 4);
        m.of(Wood, trim);
        for (const float x : {-1.7f, 0.0f, 1.7f}) for (const float z : {-1.7f, 0.0f, 1.7f}) if (x != 0.0f || z != 0.0f) m.box({x - 0.11f, 6.2f, z - 0.11f}, {x + 0.11f, 8.6f, z + 0.11f});
        m.box({-1.85f, 6.2f, -1.85f}, {1.85f, 7.0f, 1.85f});
        m.of(Copper, {0.24f, 0.15f, 0.06f}), m.lathe({{0.62f, 7.25f}, {0.52f, 7.4f}, {0.36f, 7.8f}, {0.28f, 8.15f}, {0.0f, 8.3f}}, 14);
        m.of(Shingle, kOldWood), m.lathe({{3.2f, 8.5f}, {1.9f, 9.4f}, {0.8f, 11.0f}, {0.06f, 13.2f}}, 4, 1, 1, true, kPi / 4);
        m.of(Metal, {0.55f, 0.38f, 0.10f}), m.box({-0.03f, 13.0f, -0.03f}, {0.03f, 14.3f, 0.03f}), m.box({-0.33f, 13.8f, -0.025f}, {0.33f, 13.87f, 0.025f});
        m.at = w;
    }
    o.solids = {{{0, 3, 0}, {4.6f, 5, 4.6f}, 0, true}, {{0, 3, -8.2f}, {3.4f, 5, 3.4f}, 0, true}, {{0, 3, 7.6f}, {3.4f, 5, 3.4f}, 0, true}, {{11.5f, 3, -7.0f}, {2.6f, 5, 2.6f}}};
    o.see = 7000.0f, o.reach[0] = 90.0f, o.reach[1] = 520.0f;
    return o;
}

// The mill: its house on a stone foot, of boards, tapering; the sails are a piece of their own and turn about z at (0, 11.2, -3.05).
Model mill(int k) {
    Model o;
    const Vec3 wood = k ? kGreyWood : Vec3{0.215f, 0.165f, 0.115f};
    for (int l = 0; l < 3; ++l) {
        Mesh& m = o.lod[l];
        m.of(Masonry, {0.24f, 0.22f, 0.185f}), m.lathe({{4.2f, -1.5f}, {3.9f, 1.7f}, {0, 1.75f}}, 8, 1, 1, true, kPi / 8);
        m.of(Shingle, wood), m.lathe({{3.75f, 1.7f}, {2.55f, 9.4f}}, 8, 1, 1, true, kPi / 8);
        m.of(Wood, wood * 0.9f), m.lathe({{2.6f, 9.3f}, {3.0f, 9.45f}, {3.0f, 9.65f}, {2.5f, 9.7f}}, 8, 1, 1, true, kPi / 8);
        m.lathe({{4.6f, 2.5f}, {4.6f, 2.62f}, {3.4f, 2.62f}}, 8, 1, 1, true, kPi / 8);     // a gallery round it
        if (l < 2) for (int q = 0; q < 16; ++q) { const float a = kTau * (static_cast<float>(q) + 0.5f) / 16.0f, r = 4.5f * (q % 2 ? 1.0f : 0.985f); m.rod({r * std::cos(a), 2.6f, r * std::sin(a)}, {r * std::cos(a), 3.5f, r * std::sin(a)}, 0.04f, 4), m.beam({3.6f * std::cos(a), 1.5f, 3.6f * std::sin(a)}, {4.45f * std::cos(a), 2.5f, 4.45f * std::sin(a)}, 0.09f, 0.09f); const float b = a + kTau / 16.0f; m.rod({4.48f * std::cos(a), 3.5f, 4.48f * std::sin(a)}, {4.48f * std::cos(b), 3.5f, 4.48f * std::sin(b)}, 0.035f, 4); }
        // the cap, a small house of its own
        m.of(Wood, wood), m.box({-1.9f, 9.65f, -2.4f}, {1.9f, 11.3f, 2.4f});
        m.of(Shingle, wood * 0.85f);
        for (const float s : {-1.0f, 1.0f}) m.quad({s * 2.3f, 10.9f, -2.9f}, {s * 2.3f, 10.9f, 2.9f}, {0, 13.6f, 2.9f}, {0, 13.6f, -2.9f});
        m.of(Wood, wood);
        for (const float s : {-1.0f, 1.0f}) m.face({-1.9f, 11.3f, s * 2.4f}, {1.9f, 11.3f, s * 2.4f}, {0, 13.5f, s * 2.4f});
        m.rod({0, 11.2f, -3.3f}, {0, 11.2f, 0}, 0.26f, 8);
        m.beam({0, 10.0f, 2.4f}, {0, 0.9f, 8.6f}, 0.24f, 0.24f);                      // the tail one turns it by
        if (l < 2) { door_(m, {0, 1.75f, -3.35f}, 1.1f, 2.0f, wood * 0.7f, l); for (const float y : {4.7f, 7.4f}) window_(m, {0, y + 0.8f, -(3.75f - (y - 0.9f) * 0.156f) * 0.93f - 0.02f}, 0.55f, 0.7f, kLime, false, 2); }
    }
    o.solids = {{{0, 4, 0}, {3.9f, 6, 3.9f}, 0, true}};
    o.see = 6500.0f, o.reach[0] = 70.0f, o.reach[1] = 420.0f;
    return o;
}
Model sails(int k) {
    Model o;
    for (int l = 0; l < 3; ++l) {
        Mesh& m = o.lod[l];
        m.of(Wood, kIron * 2.0f), m.blob({0, 0, 0}, {0.4f, 0.4f, 0.35f}, 6, 10);
        for (int s = 0; s < 4; ++s) {
            const Xf was = m.at;
            m.at = was * turnZ(kPi * 0.5f * static_cast<float>(s)) * turnY(0.0f);
            const Vec3 wood = k ? kGreyWood : Vec3{0.205f, 0.155f, 0.110f};
            m.of(Wood, wood), m.beam({0, 0, 0}, {0, 8.4f, 0}, 0.22f, 0.20f);
            const Xf in = m.at;
            m.at = in * turnY(0.24f);
            const int bars = l == 0 ? 17 : l == 1 ? 9 : 0;
            for (int q = 0; q < bars; ++q) { const float y = 1.7f + 6.6f * static_cast<float>(q) / static_cast<float>(bars - 1); m.beam({-0.35f, y, -0.05f}, {1.55f, y, -0.05f}, 0.055f, 0.055f, {0, 0, 1}); }
            for (const float x : {-0.35f, 0.6f, 1.55f}) m.beam({x, 1.65f, -0.05f}, {x, 8.35f, -0.05f}, 0.065f, 0.065f, {0, 0, 1});
            m.of(Cloth, {0.46f, 0.40f, 0.31f});
            if ((s + k) % 2 == 0 || l == 2) m.quad({1.5f, 1.8f, 0.0f}, {0.05f, 1.8f, 0.0f}, {0.05f, 8.2f, 0.0f}, {1.5f, 8.2f, 0.0f});
            m.at = was;
        }
    }
    o.see = 6500.0f, o.reach[0] = 80.0f, o.reach[1] = 420.0f;
    return o;
}

}  // namespace

void makeVillage(Library& l) {
    l.khata = several(l, 8, khata);
    l.barn = several(l, 3, [](int n) { return outhouse(4.6f + 0.8f * static_cast<float>(n), 3.0f, 2.9f, false, n != 2, n == 1 ? kGreyWood : kOldWood, n); });
    l.shed = several(l, 3, [](int n) { return outhouse(2.0f + 0.4f * static_cast<float>(n), 1.5f, 2.05f, n == 1, n != 2, kGreyWood, n + 5); });
    l.smithy = several(l, 1, [](int) {
        Model o = outhouse(3.4f, 2.4f, 2.5f, true, false, {0.13f, 0.10f, 0.075f}, 12);
        for (int q = 0; q < 2; ++q) {
            Mesh& m = o.lod[q];
            m.of(Brick, {0.24f, 0.11f, 0.07f}), m.box({1.2f, 0, 0.8f}, {2.9f, 1.05f, 2.1f}), m.box({1.6f, 1.0f, 1.3f}, {2.6f, 5.3f, 2.1f});
            m.of(Glow, {1.0f, 0.36f, 0.08f}), m.box({1.5f, 1.05f, 0.95f}, {2.6f, 1.10f, 1.28f});
            m.of(Wood, kOldWood), m.rod({-0.3f, 0, -0.6f}, {-0.3f, 0.62f, -0.6f}, 0.24f, 10);
            m.of(Metal, kIron * 1.6f), m.box({-0.62f, 0.62f, -0.72f}, {0.08f, 0.86f, -0.48f}), m.face({-0.62f, 0.86f, -0.7f}, {-0.62f, 0.86f, -0.5f}, {-0.95f, 0.84f, -0.6f});
        }
        return o;
    });
    l.greenhouse = several(l, 1, [](int) {
        return small(900.0f, 60.0f, [](Mesh& m, int f) {
            m.of(Whitewash, kLime * 0.8f), m.box({-2.2f, -0.6f, -5.5f}, {2.2f, 0.7f, 5.5f});
            m.of(Leaf, {0.085f, 0.130f, 0.035f}), m.layer = LNettle;
            Rng r(5);
            for (int k = 0; k < (f ? 24 : 70); ++k) { const float a = r.range(0.0f, kPi); m.card({r.range(-1.7f, 1.7f), r.range(0.9f, 1.6f), r.range(-5.0f, 5.0f)}, Vec3{std::cos(a), 0, std::sin(a)} * 0.4f, {0, 0.45f, 0}, {0, 1, 0}, 0.8f); }
            std::vector<Vec3> arc;
            const int n = 8;
            for (int k = 0; k <= n; ++k) { const float a = kPi * static_cast<float>(k) / n; arc.push_back({2.1f * std::cos(a), 0.7f + 2.2f * std::sin(a), 0}); }
            m.of(Wood, kLime);
            for (int z = 0; z <= 8; ++z) for (int k = 0; k < n; ++k) m.beam(arc[static_cast<std::size_t>(k)] + Vec3{0, 0, -5.4f + 1.35f * static_cast<float>(z)}, arc[static_cast<std::size_t>(k) + 1] + Vec3{0, 0, -5.4f + 1.35f * static_cast<float>(z)}, 0.05f, 0.05f);
            for (int k = 0; k <= n; k += 2) m.beam(arc[static_cast<std::size_t>(k)] + Vec3{0, 0, -5.4f}, arc[static_cast<std::size_t>(k)] + Vec3{0, 0, 5.4f}, 0.04f, 0.04f);
        }, {{{0, 1.2f, 0}, {2.2f, 1.6f, 5.5f}}});
    });
    l.church = several(l, 1, church), l.millBody = several(l, 2, mill), l.millSails = several(l, 2, sails);
    l.well = several(l, 2, [](int n) {
        return small(420.0f, 35.0f, [n](Mesh& m, int f) {
            if (n == 0) { m.of(Masonry, {0.26f, 0.24f, 0.205f}), m.lathe({{0.78f, -0.5f}, {0.74f, 0.85f}, {0.56f, 0.85f}, {0.56f, 0.2f}}, 14); }
            else { m.of(Wood, kGreyWood); for (int k = 0; k < 6; ++k) for (int s = 0; s < 4; ++s) { const Xf w = m.at; m.at = w * turnY(kPi * 0.5f * static_cast<float>(s)); m.beam({-0.92f, 0.08f + 0.16f * static_cast<float>(k) + (s % 2 ? 0.08f : 0.0f), -0.7f}, {0.92f, 0.08f + 0.16f * static_cast<float>(k) + (s % 2 ? 0.08f : 0.0f), -0.7f}, 0.13f, 0.15f); m.at = w; } }
            m.of(Plain, {0.01f, 0.015f, 0.02f}), m.lathe({{0.57f, 0.22f}, {0.0f, 0.22f}}, 10);
            m.of(Wood, kOldWood);
            for (const float s : {-1.0f, 1.0f}) m.beam({s * 0.95f, -0.3f, 0}, {s * 0.95f, 2.1f, 0}, 0.13f, 0.13f);
            m.rod({-1.05f, 1.35f, 0}, {1.25f, 1.35f, 0}, 0.09f, 8);
            m.of(Shingle, kGreyWood);
            for (const float s : {-1.0f, 1.0f}) m.quad({-1.3f, 1.95f, s * 0.95f}, {1.3f, 1.95f, s * 0.95f}, {1.3f, 2.65f, 0}, {-1.3f, 2.65f, 0});
            if (!f) {
                m.of(Metal, kIron * 2.0f), m.rod({1.25f, 1.35f, 0}, {1.25f, 1.02f, 0}, 0.018f, 5), m.rod({1.25f, 1.02f, 0}, {1.48f, 1.02f, 0}, 0.018f, 5), m.rod({0.1f, 1.3f, 0.08f}, {0.1f, 1.06f, 0.08f}, 0.008f, 4);
                m.of(Wood, kNewWood), m.at = move(0.1f, 0.78f, 0.08f), m.lathe({{0.10f, 0.0f}, {0.135f, 0.26f}, {0.12f, 0.26f}}, 10), m.at = Xf{};
                m.of(Metal, {0.60f, 0.57f, 0.50f}), m.box({-0.99f, 1.0f, -0.11f}, {-0.88f, 1.22f, 0.11f}), m.of(Glow, {0.55f, 0.75f, 0.60f}), m.box({-0.875f, 1.09f, -0.015f}, {-0.872f, 1.12f, 0.015f});   // it keeps the water clean
            }
        }, {{{0, 0.4f, 0}, {0.85f, 0.7f, 0.85f}, 0, true}});
    });
    l.crane = several(l, 1, [](int) {      // the well-sweep, "zhuravel"
        return small(1500.0f, 60.0f, [](Mesh& m, int f) {
            m.of(Wood, kGreyWood);
            for (int k = 0; k < 5; ++k) for (int s = 0; s < 4; ++s) { const Xf w = m.at; m.at = w * turnY(kPi * 0.5f * static_cast<float>(s)); m.beam({-0.92f, 0.08f + 0.17f * static_cast<float>(k), -0.72f}, {0.92f, 0.08f + 0.17f * static_cast<float>(k), -0.72f}, 0.14f, 0.15f); m.at = w; }
            m.of(Plain, {0.01f, 0.015f, 0.02f}), m.lathe({{0.7f, 0.2f}, {0.0f, 0.2f}}, 4);
            m.of(Wood, kOldWood), m.beam({3.6f, -0.4f, 0}, {3.6f, 4.1f, 0}, 0.24f, 0.24f), m.beam({3.6f, 3.0f, 0}, {3.95f, 4.6f, 0}, 0.14f, 0.14f);
            m.tube({{7.6f, 1.6f, 0}, {3.7f, 4.0f, 0}, {0.0f, 6.3f, 0}}, {0.15f, 0.11f, 0.05f}, f ? 5 : 8);
            m.of(Masonry, {0.2f, 0.185f, 0.16f}), m.blob({7.4f, 1.5f, 0}, {0.35f, 0.3f, 0.3f}, 5, 8);
            m.of(Wood, kGreyWood), m.rod({0, 6.3f, 0}, {0, 1.5f, 0}, 0.025f, 4), m.of(Wood, kNewWood), m.at = move(0, 1.2f, 0), m.lathe({{0.11f, 0.0f}, {0.15f, 0.3f}, {0.13f, 0.3f}}, 10), m.at = Xf{};
        }, {{{0, 0.4f, 0}, {0.95f, 0.6f, 0.95f}}, {{3.6f, 1.5f, 0}, {0.2f, 2.0f, 0.2f}, 0, true}});
    });
    l.wattle = several(l, 3, [](int n) {      // 2.4 m of it, along x
        return small(420.0f, 26.0f, [n](Mesh& m, int f) {
            Rng r(1300u + static_cast<unsigned>(n));
            m.of(Wood, {0.205f, 0.155f, 0.105f});
            for (int k = 0; k < 5; ++k) { const float x = -1.2f + 0.6f * static_cast<float>(k); if (k < 4) m.rod({x, -0.3f, 0}, {x + r.range(-0.03f, 0.03f), r.range(1.2f, 1.45f), 0}, 0.034f, f ? 3 : 6, true); }
            const int rows = f ? 6 : 17;
            for (int q = 0; q < rows; ++q) {
                const float y = 0.06f + 1.05f * static_cast<float>(q) / static_cast<float>(rows);
                m.tint = Vec3{0.225f, 0.165f, 0.108f} * r.range(0.7f, 1.25f);
                std::vector<Vec3> p;
                std::vector<float> w;
                for (int k = 0; k <= (f ? 4 : 8); ++k) p.push_back({-1.22f + 2.44f * static_cast<float>(k) / (f ? 4.0f : 8.0f), y + r.range(-0.018f, 0.018f), ((f ? k : k) % 2 ? 0.0f : ((k / 2 + q) % 2 ? 0.055f : -0.055f))}), w.push_back(f ? 0.085f : 0.031f);
                m.tube(p, w, f ? 3 : 4, false);
            }
            if (n == 1 && !f) { m.of(Plain, {0.33f, 0.145f, 0.070f}), m.at = move(-0.6f, 1.28f, 0) * turnX(kPi); m.lathe({{0.07f, -0.2f}, {0.12f, -0.1f}, {0.10f, 0.0f}, {0.08f, 0.03f}, {0.10f, 0.07f}}, 9), m.at = Xf{}; }   // a pot, drying
        }, {{{0, 0.5f, 0}, {1.2f, 0.75f, 0.09f}}});
    });
    l.picket = several(l, 2, [](int n) {
        return small(420.0f, 30.0f, [n](Mesh& m, int f) {
            Rng r(1340u + static_cast<unsigned>(n));
            const Vec3 c = n ? kGreyWood : Vec3{0.115f, 0.190f, 0.225f};
            m.of(Wood, c);
            m.beam({-1.2f, 0.32f, 0.03f}, {1.2f, 0.32f, 0.03f}, 0.05f, 0.08f), m.beam({-1.2f, 0.88f, 0.03f}, {1.2f, 0.88f, 0.03f}, 0.05f, 0.08f), m.beam({-1.18f, -0.3f, 0.09f}, {-1.18f, 1.15f, 0.09f}, 0.1f, 0.1f);
            const int k_ = f ? 7 : 15;
            for (int k = 0; k < k_; ++k) { const float x = -1.12f + 2.24f * static_cast<float>(k) / static_cast<float>(k_ - 1), t = r.range(1.08f, 1.18f), w = f ? 0.07f : 0.042f; m.tint = c * r.range(0.8f, 1.15f); m.box({x - w, 0.08f, -0.02f}, {x + w, t, 0.0f}), m.face({x + w, t, -0.02f}, {x - w, t, -0.02f}, {x, t + 0.09f, -0.02f}); }
        }, {{{0, 0.5f, 0}, {1.2f, 0.75f, 0.09f}}});
    });
    l.gate = several(l, 1, [](int) {
        return small(500.0f, 40.0f, [](Mesh& m, int) {
            m.of(Wood, kOldWood);
            for (const float s : {-1.0f, 1.0f}) m.beam({s * 1.35f, -0.4f, 0}, {s * 1.35f, 2.3f, 0}, 0.2f, 0.2f);
            m.beam({-1.7f, 2.32f, 0}, {1.7f, 2.32f, 0}, 0.16f, 0.16f);
            m.of(Shingle, kGreyWood);
            for (const float s : {-1.0f, 1.0f}) m.quad({-1.8f, 2.4f, s * 0.55f}, {1.8f, 2.4f, s * 0.55f}, {1.8f, 2.8f, 0}, {-1.8f, 2.8f, 0});
        }, {{{-1.35f, 1, 0}, {0.14f, 1.3f, 0.14f}, 0, true}, {{1.35f, 1, 0}, {0.14f, 1.3f, 0.14f}, 0, true}});
    });
    l.bench = several(l, 1, [](int) { return small(180.0f, 999.0f, [](Mesh& m, int) { m.of(Wood, kGreyWood), m.box({-0.85f, 0.41f, -0.17f}, {0.85f, 0.47f, 0.17f}, true); for (const float s : {-0.65f, 0.65f}) m.box({s - 0.05f, -0.2f, -0.14f}, {s + 0.05f, 0.41f, 0.14f}); }, {{{0, 0.22f, 0}, {0.85f, 0.25f, 0.17f}}}, 1); });
    l.haystack = several(l, 3, [](int n) {
        return small(3200.0f, 60.0f, [n](Mesh& m, int f) {
            m.of(Straw, n == 1 ? Vec3{0.265f, 0.245f, 0.118f} : Vec3{0.385f, 0.285f, 0.130f});
            const float s = 1.0f + 0.22f * static_cast<float>(n);
            m.lathe({{1.65f * s, -0.4f}, {1.85f * s, 0.5f * s}, {1.75f * s, 1.3f * s}, {1.25f * s, 2.3f * s}, {0.55f * s, 3.1f * s}, {0.08f, 3.45f * s}}, f ? 9 : 22, 1.0f, 0.94f);
            m.of(Wood, kGreyWood), m.rod({0, 3.3f * s, 0}, {0.05f, 4.0f * s, 0}, 0.04f, 5);
        }, {{{0, 1.2f, 0}, {1.8f + 0.3f * static_cast<float>(n), 2.0f, 1.7f + 0.3f * static_cast<float>(n)}, 0, true}});
    });
    l.woodpile = several(l, 1, [](int) {
        return small(260.0f, 30.0f, [](Mesh& m, int f) {
            Rng r(9);
            if (f) { m.of(Bark, {0.2f, 0.15f, 0.1f}), m.box({-1.3f, 0, -0.3f}, {1.3f, 1.05f, 0.3f}); return; }
            for (int y = 0; y < 7; ++y) for (int k = 0; k < 16; ++k) { const float w = r.range(0.065f, 0.088f), x = -1.25f + 0.165f * static_cast<float>(k) + (y % 2 ? 0.08f : 0.0f), h = 0.08f + 0.145f * static_cast<float>(y); m.of(Bark, Vec3{0.15f, 0.11f, 0.075f} * r.range(0.8f, 1.2f)), m.tube({{x, h, -0.3f + r.range(-0.03f, 0.03f)}, {x, h, 0.3f + r.range(-0.03f, 0.03f)}}, {w, w}, 6, false); m.of(Wood, {0.40f, 0.27f, 0.15f}); const Xf t = m.at; for (const float z : {-0.32f, 0.32f}) m.at = t * move(x, h, z) * turnX(kPi * 0.5f), m.lathe({{w, 0}, {0, 0.001f}}, 6); m.at = t; }
        }, {{{0, 0.5f, 0}, {1.3f, 0.65f, 0.35f}}});
    });
    const auto cart = [](Mesh& m, int f, bool self) {
        const Vec3 wood = self ? Vec3{0.27f, 0.185f, 0.115f} : kGreyWood;
        for (const float z : {-1.15f, 1.15f}) for (const float x : {-0.86f, 0.86f}) wheel(m, {x, z < 0 ? 0.46f : 0.55f, z}, z < 0 ? 0.46f : 0.55f, f, wood * 0.9f);
        m.of(Wood, wood), m.beam({-0.8f, 0.46f, -1.15f}, {0.8f, 0.46f, -1.15f}, 0.09f, 0.10f), m.beam({-0.8f, 0.55f, 1.15f}, {0.8f, 0.55f, 1.15f}, 0.09f, 0.10f), m.beam({0, 0.62f, -1.6f}, {0, 0.68f, 1.6f}, 0.12f, 0.12f);
        m.box({-0.52f, 0.72f, -1.65f}, {0.52f, 0.78f, 1.65f}, true);
        for (const float s : {-1.0f, 1.0f}) {
            m.quad({s * 0.52f, 0.76f, -1.7f}, {s * 0.52f, 0.76f, 1.7f}, {s * 0.80f, 1.32f, 1.85f}, {s * 0.80f, 1.32f, -1.85f});
            for (int k = 0; k < (f ? 3 : 8); ++k) { const float z = -1.6f + 3.2f * static_cast<float>(k) / (f ? 2.0f : 7.0f); m.beam({s * 0.54f, 0.72f, z}, {s * 0.83f, 1.38f, z * 1.08f}, 0.05f, 0.05f); }
            m.beam({s * 0.83f, 1.36f, -1.95f}, {s * 0.83f, 1.36f, 1.95f}, 0.07f, 0.06f);
        }
        if (!self) m.beam({0, 0.55f, -1.3f}, {0, 0.12f, -4.0f}, 0.09f, 0.09f);
        else {     // it goes by itself: a round thing at its nose, worn white
            m.of(Metal, {0.50f, 0.46f, 0.39f}), m.blob({0, 0.80f, -1.85f}, {0.34f, 0.26f, 0.26f}, 9, 14), m.of(Copper, {0.30f, 0.17f, 0.08f}), m.at = move(0, 0.80f, -2.06f) * turnX(kPi * 0.5f), m.lathe({{0.12f, -0.02f}, {0.13f, 0.04f}, {0.09f, 0.05f}}, 12), m.at = Xf{};
            m.of(Glow, {0.95f, 0.62f, 0.26f}), m.blob({0, 0.80f, -2.1f}, {0.055f, 0.055f, 0.02f}, 4, 8);
            m.of(Straw, {0.375f, 0.275f, 0.125f}), m.blob({0, 1.0f, 0.1f}, {0.72f, 0.75f, 1.55f}, 8, 14, [](Vec3 d) { return 1.0f + 0.10f * lump(d); });
        }
    };
    l.cart = several(l, 1, [&](int) { return small(700.0f, 40.0f, [&](Mesh& m, int f) { cart(m, f, false); }, {{{0, 0.8f, 0}, {0.95f, 0.75f, 1.9f}}}); });
    l.autocart = several(l, 1, [&](int) { return small(700.0f, 40.0f, [&](Mesh& m, int f) { cart(m, f, true); }); });
    l.laundry = several(l, 2, [](int n) {
        return small(420.0f, 999.0f, [n](Mesh& m, int) {
            m.of(Wood, kGreyWood), m.beam({-3.2f, -0.3f, 0}, {-3.2f, 2.0f, 0}, 0.09f, 0.09f), m.beam({3.2f, -0.3f, 0}, {3.2f, 2.0f, 0}, 0.09f, 0.09f);
            m.of(Cloth, {0.5f, 0.45f, 0.36f}), m.tube({{-3.2f, 1.95f, 0}, {0, 1.78f, 0}, {3.2f, 1.95f, 0}}, {0.008f, 0.008f, 0.008f}, 3, false);
            Rng r(60u + static_cast<unsigned>(n));
            float x = -2.8f;
            while (x < 2.4f) {
                const float w = r.range(0.45f, 1.0f), h = r.range(0.6f, 1.15f), y = 1.80f + 0.014f * x * x;
                const Vec3 c = r.unit() < 0.7f ? Vec3{0.62f, 0.60f, 0.54f} : r.unit() < 0.5f ? Vec3{0.36f, 0.055f, 0.045f} : Vec3{0.13f, 0.19f, 0.27f};
                m.of(r.unit() < 0.4f ? Embroidery : Cloth, c);
                std::vector<std::vector<Vec3>> rows;
                for (int k = 0; k < 5; ++k) { std::vector<Vec3> p; for (int q = 0; q < 7; ++q) p.push_back({x + w * static_cast<float>(q) / 6.0f, y - h * static_cast<float>(k) / 4.0f, 0.035f * std::sin(static_cast<float>(q) * 1.6f + x) * static_cast<float>(k) / 2.0f}); rows.push_back(p); }
                const std::size_t from = m.v.size();
                m.sheet(rows, false);
                for (std::size_t k = from; k < m.v.size(); ++k) m.v[k].sway = static_cast<std::uint8_t>(130.0f * saturate((y - m.v[k].at.y) / 1.2f));
                x += w + r.range(0.08f, 0.35f);
            }
        }, {}, 1);
    });
    l.hive = several(l, 2, [](int n) { return small(260.0f, 40.0f, [n](Mesh& m, int f) { const Vec3 c = n ? Vec3{0.145f, 0.240f, 0.300f} : Vec3{0.46f, 0.36f, 0.16f}; m.of(Wood, c); for (const float x : {-0.2f, 0.2f}) for (const float z : {-0.2f, 0.2f}) m.box({x - 0.03f, -0.2f, z - 0.03f}, {x + 0.03f, 0.3f, z + 0.03f}); m.box({-0.27f, 0.28f, -0.27f}, {0.27f, 0.95f, 0.27f}, true); m.of(Shingle, kGreyWood); for (const float s : {-1.0f, 1.0f}) m.quad({-0.36f, 0.92f, s * 0.36f}, {0.36f, 0.92f, s * 0.36f}, {0.36f, 1.12f, 0}, {-0.36f, 1.12f, 0}); if (!f) m.of(Plain, {0.01f, 0.01f, 0.01f}), m.box({-0.10f, 0.40f, -0.275f}, {0.10f, 0.43f, -0.26f}); }, {{{0, 0.5f, 0}, {0.3f, 0.5f, 0.3f}}}); });
    l.lantern = several(l, 1, [](int) {
        return small(1600.0f, 45.0f, [](Mesh& m, int f) {
            m.of(Wood, kOldWood), m.beam({0, -0.5f, 0}, {0, 3.6f, 0}, 0.16f, 0.16f), m.beam({0, 3.35f, 0.1f}, {0, 3.35f, -0.85f}, 0.10f, 0.10f), m.beam({0, 2.75f, 0}, {0, 3.3f, -0.5f}, 0.07f, 0.07f);
            m.of(Metal, kIron), m.rod({0, 3.32f, -0.74f}, {0, 3.18f, -0.74f}, 0.012f, 4);
            m.at = move(0, 2.62f, -0.74f);
            m.lathe({{0.16f, 0.36f}, {0.21f, 0.38f}, {0.07f, 0.52f}, {0.03f, 0.58f}}, 6, 1, 1, true), m.lathe({{0.10f, -0.02f}, {0.12f, 0.02f}}, 6, 1, 1, true);
            if (!f) for (int k = 0; k < 6; ++k) { const float a = kTau * static_cast<float>(k) / 6.0f; m.rod({0.115f * std::cos(a), 0.0f, 0.115f * std::sin(a)}, {0.165f * std::cos(a), 0.38f, 0.165f * std::sin(a)}, 0.009f, 4); }
            m.of(Glow, {1.0f, 0.62f, 0.25f}), m.lathe({{0.0f, 0.02f}, {0.09f, 0.03f}, {0.135f, 0.35f}, {0.0f, 0.36f}}, 6, 1, 1, true);
            m.at = Xf{};
        }, {{{0, 1.5f, 0}, {0.12f, 2.0f, 0.12f}, 0, true}});
    });
    l.stoneWall = several(l, 3, [](int n) {     // dry stone, 3 m of it along x
        return small(700.0f, 35.0f, [n](Mesh& m, int f) {
            Rng r(1500u + static_cast<unsigned>(n));
            if (f) { m.of(Masonry, {0.225f, 0.210f, 0.178f}), m.box({-1.55f, -0.3f, -0.3f}, {1.55f, 0.82f, 0.3f}); return; }
            for (int y = 0; y < 5; ++y) for (int k = 0; k < 8 - y % 2; ++k) for (const float z : {-0.14f, 0.16f}) {
                if (y == 4 && r.chance(0.4f)) continue;
                const float s = r.range(0.0f, 30.0f);
                m.of(Rock, Vec3{0.215f, 0.200f, 0.168f} * r.range(0.72f, 1.22f)), m.ao = 0.55f + 0.11f * static_cast<float>(y);
                m.blob({-1.35f + 0.39f * static_cast<float>(k) + (y % 2 ? 0.19f : 0.0f), 0.05f + 0.19f * static_cast<float>(y), z}, {r.range(0.19f, 0.25f), r.range(0.105f, 0.135f), r.range(0.16f, 0.21f)}, 5, 8, [s](Vec3 d) { return 1.0f + 0.16f * std::sin(d.x * 4.0f + s) * std::sin(d.y * 4.0f + s * 2.0f) - 0.12f * std::abs(d.x * d.z); });
            }
        }, {{{0, 0.3f, 0}, {1.55f, 0.65f, 0.3f}}});
    });
    l.bridge = several(l, 1, [](int) {     // of stone, one arch; from z = -1 to z = 1, stretched to what is wanted; 0 is the level of its ends
        Model o;
        for (int q = 0; q < 2; ++q) {
            Mesh& m = o.lod[q];
            const int n = q ? 10 : 24;
            const auto deck = [](float z) { return 1.25f * (1.0f - z * z) + 0.04f; };
            const auto vault = [](float z) { return std::abs(z) > 0.74f ? -3.0f : 0.72f * std::sqrt(std::max(1.0f - z * z / (0.74f * 0.74f), 0.0f)) * 1.25f - 1.0f + 0.25f; };
            for (int k = 0; k < n; ++k) {
                const float a = -1.0f + 2.0f * static_cast<float>(k) / static_cast<float>(n), b = -1.0f + 2.0f * static_cast<float>(k + 1) / static_cast<float>(n);
                m.of(Masonry, {0.215f, 0.180f, 0.135f}), m.quad({-2.0f, deck(a), a}, {2.0f, deck(a), a}, {2.0f, deck(b), b}, {-2.0f, deck(b), b});
                m.of(Masonry, {0.270f, 0.245f, 0.205f});
                for (const float s : {-1.0f, 1.0f}) {
                    m.quad({s * 2.0f, vault(a), a}, {s * 2.0f, vault(b), b}, {s * 2.0f, deck(b) + 0.75f, b}, {s * 2.0f, deck(a) + 0.75f, a}, 0.8f, 0.8f, 1, 1);
                    m.quad({s * 2.4f, vault(b), b}, {s * 2.4f, vault(a), a}, {s * 2.4f, deck(a) + 0.75f, a}, {s * 2.4f, deck(b) + 0.75f, b}, 0.8f, 0.8f, 1, 1);
                    m.quad({s * 2.0f, deck(a) + 0.75f, a}, {s * 2.0f, deck(b) + 0.75f, b}, {s * 2.4f, deck(b) + 0.75f, b}, {s * 2.4f, deck(a) + 0.75f, a});
                }
                m.ao = 0.4f, m.quad({-2.4f, vault(a), a}, {2.4f, vault(a), a}, {2.4f, vault(b), b}, {-2.4f, vault(b), b}), m.ao = 1.0f;
            }
        }
        o.see = 2600.0f, o.reach[0] = 80.0f, o.reach[1] = 1e9f;
        return o;
    });
    // What can be pushed, picked up and thrown: each about its own middle.
    l.barrel = several(l, 1, [](int) { return small(220.0f, 25.0f, [](Mesh& m, int f) { m.of(Wood, kNewWood * 0.8f), m.lathe({{0.0f, -0.41f}, {0.235f, -0.42f}, {0.285f, -0.2f}, {0.30f, 0.0f}, {0.285f, 0.2f}, {0.235f, 0.42f}, {0.225f, 0.42f}, {0.225f, 0.39f}, {0.0f, 0.385f}}, f ? 8 : 16); m.of(Metal, kIron); for (const float y : {-0.3f, -0.13f, 0.13f, 0.3f}) { const float w = 0.301f - 0.42f * y * y; m.lathe({{w - 0.002f, y - 0.022f}, {w + 0.007f, y - 0.018f}, {w + 0.007f, y + 0.018f}, {w - 0.002f, y + 0.022f}}, f ? 8 : 16); } }); });
    l.crate = several(l, 1, [](int) { return small(220.0f, 25.0f, [](Mesh& m, int f) { m.of(Wood, kGreyWood); m.crate({0, 0, 0}, {0.68f, 0.44f, 0.46f}); if (!f) { m.tint = kGreyWood * 1.2f; for (const float y : {-0.15f, 0.0f, 0.15f}) for (const float z : {-0.235f, 0.235f}) m.crate({0, y, z}, {0.70f, 0.115f, 0.02f}); for (const float x : {-0.31f, 0.31f}) for (const float z : {-0.25f, 0.25f}) m.crate({x, 0, z}, {0.07f, 0.45f, 0.02f}); } }); });
    l.pumpkin = several(l, 2, [](int n) { return small(200.0f, 20.0f, [n](Mesh& m, int f) { m.of(Plain, n ? Vec3{0.30f, 0.245f, 0.100f} : Vec3{0.50f, 0.175f, 0.028f}); m.blob({0, 0, 0}, {0.22f, 0.165f, 0.22f}, f ? 5 : 12, f ? 8 : 30, [](Vec3 d) { return (0.93f + 0.07f * std::abs(std::cos(std::atan2(d.z, d.x) * 5.0f))) * (1.0f - 0.22f * std::pow(std::abs(d.y), 8.0f)); }); m.of(Wood, {0.12f, 0.13f, 0.05f}), m.tube({{0, 0.12f, 0}, {0.01f, 0.18f, 0}, {0.04f, 0.23f, 0.01f}}, {0.026f, 0.018f, 0.02f}, 5); }); });
    l.basket = several(l, 1, [](int) { return small(200.0f, 22.0f, [](Mesh& m, int f) { m.of(Straw, {0.30f, 0.195f, 0.095f}), m.lathe({{0.0f, -0.13f}, {0.17f, -0.14f}, {0.235f, 0.0f}, {0.245f, 0.13f}, {0.225f, 0.13f}, {0.215f, 0.02f}, {0.0f, 0.0f}}, f ? 8 : 16); std::vector<Vec3> h; std::vector<float> w; for (int k = 0; k <= 8; ++k) { const float a = kPi * static_cast<float>(k) / 8.0f; h.push_back({0.23f * std::cos(a), 0.11f + 0.24f * std::sin(a), 0}), w.push_back(0.013f); } m.tube(h, w, 5, false); if (!f) { Rng r(3); for (int k = 0; k < 12; ++k) { const float a = r.range(0.0f, kTau), d = r.range(0.0f, 0.15f); m.of(Plain, r.unit() < 0.6f ? Vec3{0.42f, 0.055f, 0.025f} : Vec3{0.40f, 0.36f, 0.08f}), m.blob({d * std::cos(a), 0.07f + 0.04f * r.unit(), d * std::sin(a)}, {0.043f, 0.040f, 0.043f}, 4, 7); } } }); });
    l.can = several(l, 1, [](int) { return small(200.0f, 22.0f, [](Mesh& m, int f) { m.of(Metal, {0.36f, 0.345f, 0.315f}), m.lathe({{0.0f, -0.27f}, {0.155f, -0.27f}, {0.16f, 0.06f}, {0.10f, 0.17f}, {0.10f, 0.23f}, {0.125f, 0.25f}, {0.0f, 0.275f}}, f ? 7 : 14); }); });
    l.hayroll = several(l, 1, [](int) { return small(900.0f, 50.0f, [](Mesh& m, int f) { m.of(Straw, {0.375f, 0.280f, 0.130f}), m.at = turnZ(kPi * 0.5f), m.lathe({{0.0f, -0.6f}, {0.60f, -0.6f}, {0.66f, -0.5f}, {0.67f, 0.5f}, {0.60f, 0.6f}, {0.0f, 0.6f}}, f ? 10 : 20), m.at = Xf{}; }); });
}

}  // namespace lany
