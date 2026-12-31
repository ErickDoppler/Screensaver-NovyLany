#include "world/place.hpp"

#include <algorithm>
#include <cmath>

using namespace mc;

namespace lany {

void turnTo(Thing& t, const Basis& b) {
    const Quat q = quatFromBasis(b);
    const auto s = [](float v) { return static_cast<std::int16_t>(std::lround(clampf(v, -1.0f, 1.0f) * 32767.0f)); };
    t.turn[0] = s(q.x), t.turn[1] = s(q.y), t.turn[2] = s(q.z), t.turn[3] = s(q.w);
}

namespace {
D2 go(D2 p, float yaw, float ahead, float right = 0.0f) {
    const double s = std::sin(yaw), c = std::cos(yaw);
    return {p.x + s * static_cast<double>(ahead) + c * static_cast<double>(right), p.z - c * static_cast<double>(ahead) + s * static_cast<double>(right)};
}
float apart(D2 a, D2 b) { return static_cast<float>(std::hypot(a.x - b.x, a.z - b.z)); }
float yawTo(D2 from, D2 to) { return std::atan2(static_cast<float>(to.x - from.x), static_cast<float>(from.z - to.z)); }
const Vec3 kHenDyes[4] = {{0.42f, 0.20f, 0.09f}, {0.62f, 0.60f, 0.55f}, {0.13f, 0.12f, 0.12f}, {0.50f, 0.36f, 0.16f}};
const Vec3 kBlooms[6] = {{0.62f, 0.16f, 0.24f}, {0.70f, 0.62f, 0.58f}, {0.38f, 0.05f, 0.10f}, {0.72f, 0.42f, 0.45f}, {0.55f, 0.10f, 0.08f}, {0.70f, 0.58f, 0.28f}};
}  // namespace

// Lays one place out: what is put down keeps its room, and nothing else comes there.
struct Places::Maker {
    const Land& land;
    const Library& lib;
    Plan& plan;
    Land::Near near;
    Rng dice;

    float ground(D2 p) const { return land.height(near, p.x, p.z); }
    float verge(D2 p) const { const RoadNear r = land.road(near, p.x, p.z); return r.d - r.half; }
    bool dry(D2 p, float over = 0.9f) const { return ground(p) > over && std::abs(land.river(p.x, p.z)) > 16.0; }
    bool free(D2 p, float r) const {
        for (const Taken& t : plan.taken) { const float d = r + t.r; const double x = p.x - t.at.x, z = p.z - t.at.z; if (x * x + z * z < static_cast<double>(d * d)) return false; }
        return true;
    }
    float slope(D2 p, float r) const { const float a = ground({p.x - static_cast<double>(r), p.z}), b = ground({p.x + static_cast<double>(r), p.z}), c = ground({p.x, p.z - static_cast<double>(r)}), d = ground({p.x, p.z + static_cast<double>(r)}); return std::max(std::abs(a - b), std::abs(c - d)) / (2.0f * r); }
    void take(D2 p, float r) { plan.taken.push_back({p, r}); }

    Thing& lay(int model, D2 p, float y, float yaw, Vec3 grow = {1, 1, 1}) {
        Laid l;
        l.at = p, l.t.at.y = y, l.t.grow = grow, l.t.model = static_cast<std::uint16_t>(model), l.t.seed = static_cast<std::uint8_t>(dice.next() & 255u);
        turnTo(l.t, basisFromYawPitch(yaw, 0.0f));
        plan.things.push_back(l);
        return plan.things.back().t;
    }
    Thing& put(const Set& s, D2 p, float yaw, float size = 1.0f, float sink = 0.0f) { return lay(s.pick(dice.next()), p, ground(p) - sink, yaw, Vec3(size)); }
    void dye(Thing& t, Vec3 c) { for (int k = 0; k < 3; ++k) t.dye[k] = static_cast<std::uint8_t>(255.0f * std::sqrt(saturate(k == 0 ? c.x : k == 1 ? c.y : c.z))); }
    // The lowest of the ground under something so big: it stands on its foot, and is not hung in the air at a corner.
    float foot(D2 p, float yaw, float x, float z) const { float low = ground(p); for (const float a : {-x, x}) for (const float b : {-z, z}) low = std::min(low, ground(go(p, yaw, b, a))); return low; }

    // A place clear of roads and everything, not far from `about`.
    bool open(D2 about, float least, float most, float r, D2& out, float steep = 0.22f, float road = 2.0f) {
        for (int k = 0; k < 40; ++k) {
            const D2 p = go(about, dice.range(0.0f, kTau), lerp(least, most, std::sqrt(dice.unit())));
            if (verge(p) < r + road || !dry(p, 1.4f) || land.inland(p.x, p.z) < r + 6.0f || !free(p, r) || slope(p, std::max(r, 2.0f)) > steep) continue;
            out = p;
            return true;
        }
        return false;
    }
    void soul(D2 p, float yaw, Does does, float room = 0.0f, int machine = 0) {
        Soul s;
        s.at = p, s.yaw = yaw, s.does = does, s.room = room, s.seed = (static_cast<std::uint64_t>(dice.next()) << 32) | dice.next(), s.machine = machine != 0, s.she = !s.machine && dice.chance(0.48f), s.who = static_cast<std::uint8_t>(machine ? (machine - 1) % 3 : static_cast<int>(dice.below(4)));
        plan.souls.push_back(s);
    }
    void beast(D2 p, Kin_ k, float room) { plan.beasts.push_back({p, room, k, (static_cast<std::uint64_t>(dice.next()) << 32) | dice.next()}); }
    void loose(const Set& s, D2 p, float half, float up = 0.0f) { plan.loose.push_back({p, ground(p) + half + up, dice.range(0.0f, kTau), static_cast<std::uint16_t>(s.pick(dice.next()))}); }

    // A row of something `step` metres long, from a to b, following the ground.
    void row(const Set& s, D2 a, D2 b, float step, float road = 0.35f, float drop = 0.0f, float room = 0.4f) {
        const float whole = apart(a, b), yaw = yawTo(a, b);
        const int n = std::max(static_cast<int>(std::lround(whole / step)), 1);
        const float fit = whole / (static_cast<float>(n) * step);
        for (int k = 0; k < n; ++k) {
            const D2 p = go(a, yaw, (static_cast<float>(k) + 0.5f) * step * fit);
            if (verge(p) < road || !dry(p, 0.7f) || dice.chance(drop) || !free(p, room)) continue;
            const float h0 = ground(go(p, yaw, -0.5f * step)), h1 = ground(go(p, yaw, 0.5f * step));
            if (std::abs(h1 - h0) > step * 0.8f) continue;
            Thing& t = lay(s.pick(dice.next()), p, 0.5f * (h0 + h1), 0.0f, {fit * std::sqrt(1.0f + (h1 - h0) * (h1 - h0) / (step * step)), 1.0f, 1.0f});
            // its x along the row, its y kept near upright: sheared a little by a turn
            const Vec3 x = normalize(Vec3{static_cast<float>(b.x - a.x) / whole, (h1 - h0) / step, static_cast<float>(b.z - a.z) / whole});
            Basis m;
            m.x = x, m.z = normalize(cross(x, Vec3{0, 1, 0})), m.y = cross(m.z, m.x);
            turnTo(t, m);
        }
    }
    void lantern(D2 p, float toward) { if (!free(p, 0.4f) || !dry(p)) return; put(lib.lantern, p, toward, dice.range(0.95f, 1.05f)).lit = 255; const D2 l = go(p, toward, 0.74f); plan.lamps.push_back({l, ground(p) + 2.8f, false}); take(p, 0.5f); }
    void tree(D2 p, const Set& s, float size, float r = 1.6f) { if (!free(p, r) || !dry(p, 1.2f)) return; put(s, p, dice.range(0.0f, kTau), size, 0.05f); take(p, r); }

    // A house and its yard, beside a road at `p` (on the road's middle), to its right (side 1) or left (-1).
    bool homestead(D2 p, float yaw, float half, float side, bool coast) {
        const float lot = dice.range(21.0f, 29.0f), back = half + dice.range(8.5f, 14.0f), face = yaw - side * kPi * 0.5f + dice.range(-0.14f, 0.14f);
        const auto at = [&](float along, float away) { return go(p, yaw, along, side * away); };
        const D2 h = at(dice.range(-2.0f, 2.0f), back);
        if (!free(h, 8.0f) || !dry(h, 1.7f) || slope(h, 6.0f) > 0.24f || verge(h) < 5.8f || land.inland(h.x, h.z) < 13.0f) return false;
        const int plan_ = lib.khata.pick(dice.next());
        const Model& m = lib.all[static_cast<std::size_t>(plan_)];
        const Vec3 half_ = m.solids[0].half;
        const float y = foot(h, face, half_.x, half_.z) + 0.10f;
        lay(plan_, h, y, face).lit = static_cast<std::uint8_t>(dice.range(40, 250));
        take(h, 7.2f);
        const D2 mouth = go(h, face, -m.chimney.z, m.chimney.x);
        plan.smokes.push_back({mouth, y + m.chimney.y, dice.next()});
        plan.lamps.push_back({go(h, face, half_.z + 0.8f, half_.x * -0.3f), y + 1.5f, true});
        // flowers under its windows
        for (int k = 0; k < 9; ++k) { const D2 q = go(h, face, half_.z + dice.range(0.75f, 1.5f), dice.range(-half_.x, half_.x)); if (verge(q) > 0.6f) dye(put(lib.hollyhock, q, dice.range(0.0f, kTau), dice.range(0.75f, 1.1f)), kBlooms[dice.below(6)]); }
        // its fence on the road, with a way in
        const float line = half + dice.range(1.9f, 2.7f), gap = dice.range(-0.28f, 0.28f) * lot;
        const Set& fence = coast && dice.chance(0.4f) ? lib.stoneWall : dice.chance(0.62f) ? lib.wattle : lib.picket;
        const float piece = &fence == &lib.stoneWall ? 3.0f : 2.4f;
        const D2 a = at(-0.5f * lot, line), g0 = at(gap - 1.5f, line), g1 = at(gap + 1.5f, line), b = at(0.5f * lot, line);
        if (apart(a, g0) > 1.5f) row(fence, a, g0, piece);
        if (apart(g1, b) > 1.5f) row(fence, g1, b, piece);
        if (dice.chance(0.35f)) { const D2 q = at(gap, line); if (free(q, 1.0f)) put(lib.gate, q, face); }
        const float deep = dice.range(26.0f, 38.0f);
        row(lib.wattle, a, at(-0.5f * lot - dice.range(-1.0f, 1.5f), deep), 2.4f, 0.4f, 0.06f), row(lib.wattle, b, at(0.5f * lot + dice.range(-1.5f, 1.0f), deep), 2.4f, 0.4f, 0.06f);
        // sunflowers look over the fence
        if (dice.chance(0.75f)) { const float from = dice.range(-0.45f, 0.1f) * lot, n = dice.range(6.0f, 15.0f); for (float k = 0; k < n; ++k) { const D2 q = at(from + k * 0.62f, line + dice.range(0.6f, 1.6f)); if (free(q, 0.2f) && verge(q) > 0.5f && dry(q)) put(lib.sunflower, q, dice.range(-0.7f, 0.7f) + kPi, dice.range(0.8f, 1.15f)); } }
        // behind: a barn or a shed, fruit trees, a kitchen garden, wood
        const float s1 = dice.chance(0.5f) ? 1.0f : -1.0f;
        const D2 out = at(s1 * lot * 0.27f, back + dice.range(11.0f, 15.0f));
        if (free(out, 4.6f) && dry(out, 1.6f) && verge(out) > 6.0f && slope(out, 4.0f) < 0.26f) {
            const float f = face + (dice.chance(0.5f) ? 0.0f : s1 * kPi * 0.5f);
            const bool barn = dice.chance(0.45f);
            lay((barn ? lib.barn : lib.shed).pick(dice.next()), out, foot(out, f, 3.0f, 2.5f) + 0.05f, f), take(out, barn ? 5.6f : 3.2f);
            for (int k = 0, n = dice.range(1, 4); k < n; ++k) { const D2 q = go(out, f, barn ? 4.2f : 2.6f, dice.range(-2.6f, 2.6f)); if (free(q, 0.0f) || true) loose(k % 3 == 0 ? lib.barrel : k % 3 == 1 ? lib.crate : lib.can, q, k % 3 == 0 ? 0.42f : k % 3 == 1 ? 0.23f : 0.27f); }
        }
        { const D2 q = go(h, face, dice.range(-1.0f, 1.0f), s1 * (half_.x + 0.9f)); put(lib.woodpile, q, face + kPi * 0.5f); }
        for (int k = 0, n = dice.range(2, 5); k < n; ++k) { const D2 q = at(dice.range(-0.45f, 0.45f) * lot, back + dice.range(6.0f, 24.0f)); if (verge(q) > 3.0f) tree(q, dice.chance(0.6f) ? lib.apple : lib.cherry, dice.range(0.8f, 1.15f), 2.2f); }
        if (dice.chance(0.45f)) { const D2 q = at(-s1 * lot * dice.range(0.25f, 0.36f), dice.range(half + 5.0f, back)); if (free(q, 1.4f) && verge(q) > 1.8f) put(dice.chance(0.4f) ? lib.armWell : lib.well, q, face), take(q, 1.9f); }
        { const D2 q = go(h, face, dice.range(1.0f, 3.0f), -s1 * (half_.x + 2.3f)); if (dice.chance(0.6f) && free(q, 0.0f) == false && verge(q) > 2.4f) { put(lib.oven, q, face), take(q, 1.0f); plan.smokes.push_back({go(q, face, 0.0f), ground(q) + 2.5f, dice.next()}); const D2 e = go(q, face, 2.3f, s1 * 0.3f); if (verge(e) > 1.4f) put(lib.table, e, face + dice.range(-0.2f, 0.2f)), take(e, 1.2f); if (dice.chance(0.5f)) soul(go(q, face, 1.5f), face + kPi, Does::Tend); } }
        { const D2 q = at(s1 * lot * dice.range(0.36f, 0.42f), back + dice.range(4.0f, 8.0f)); if (free(q, 0.9f) && verge(q) > 5.0f && dry(q)) lay(lib.outhouse.first, q, foot(q, face, 0.6f, 0.6f), face + dice.range(-0.3f, 0.3f)), take(q, 1.0f); }
        if (dice.chance(0.40f)) { const D2 q = at(-s1 * lot * 0.33f, back + dice.range(7.0f, 12.0f)); if (free(q, 2.6f) && verge(q) > 4.0f && dry(q, 1.3f)) put(lib.haystack, q, dice.range(0.0f, kTau)), take(q, 2.6f); }
        if (dice.chance(0.35f)) { const D2 q = at(-s1 * lot * 0.30f, back + dice.range(3.0f, 6.0f)); if (free(q, 2.4f) && verge(q) > 4.0f) put(lib.laundry, q, face + dice.range(-0.4f, 0.4f)), take(q, 2.4f); }
        if (dice.chance(0.40f)) { const D2 q = at(dice.range(-0.35f, 0.35f) * lot, half + 1.25f); if (free(q, 1.0f) && verge(q) > 0.4f) { const float f = yaw - side * kPi * 0.5f; put(lib.bench, q, f), take(q, 1.0f); if (dice.chance(0.6f)) soul(go(q, f, 0.05f), f, Does::Sit); } }
        for (int k = 0, n = dice.range(0, 5); k < n; ++k) { const D2 q = go(h, face, half_.z + dice.range(1.2f, 3.4f), dice.range(-half_.x, half_.x)); if (verge(q) > 1.0f) loose(k % 2 ? lib.basket : lib.pumpkin, q, k % 2 ? 0.14f : 0.165f); }
        const D2 yard = at(-s1 * lot * 0.15f, back + 9.5f);
        for (int k = 0, n = dice.range(0, 6); k < n; ++k) beast(go(yard, dice.range(0.0f, kTau), dice.range(0.5f, 4.0f)), k == 1 ? Kin_::Cock : Kin_::Hen, 5.0f);
        if (dice.chance(0.35f)) { const D2 q = go(yard, dice.range(0.0f, kTau), 2.0f); for (int k = 0, n = dice.range(3, 7); k < n; ++k) beast(go(q, dice.range(0.0f, kTau), dice.range(0.2f, 0.9f)), Kin_::Chick, 1.1f); }
        if (dice.chance(0.45f)) beast(at(s1 * lot * 0.2f, half + 0.9f), Kin_::Cat, 4.0f);
        if (dice.chance(0.16f)) beast(at(gap, line - 3.2f), Kin_::Dog, 3.5f);
        const D2 bed = at(s1 * lot * 0.1f, back + dice.range(16.0f, 21.0f));
        if (dice.chance(0.55f) && free(bed, 1.0f) && verge(bed) > 3.0f && dry(bed)) soul(bed, dice.range(0.0f, kTau), dice.chance(0.5f) ? Does::Hoe : Does::Rake, 3.0f, dice.chance(0.25f) ? 1 + dice.range(0, 2) : 0);
        if (dice.chance(0.3f)) soul(at(gap + 0.4f, line - 0.7f), yaw + side * dice.range(0.8f, 1.6f), dice.chance(0.5f) ? Does::Lean : Does::Stand);
        if (dice.chance(0.4f)) { const D2 q = at(dice.range(-0.4f, 0.4f) * lot, back + 5.0f); if (free(q, 0.8f)) put(lib.kalyna, q, dice.range(0.0f, kTau)), take(q, 1.2f); }
        return true;
    }
    void along(const Road& r, bool fromEnd, float metres, float every, bool coast) {
        float s = 26.0f + dice.range(0.0f, 8.0f);
        int side = dice.chance(0.5f) ? 1 : -1;
        while (s < std::min(metres, r.length() - 4.0f)) {
            float yaw;
            const D2 p = r.at(fromEnd ? r.length() - s : s, &yaw);
            const bool ok = homestead(p, yaw, r.half, static_cast<float>(side), coast);
            if (dice.chance(ok ? 0.8f : 0.5f)) side = -side;
            s += ok ? every * dice.range(0.42f, 0.75f) : 7.0f;
        }
    }
    void lanterns(const Road& r, bool fromEnd, float metres) {
        for (float s = 16.0f; s < std::min(metres, r.length()); s += dice.range(34.0f, 52.0f)) { float yaw; const float side = dice.chance(0.5f) ? 1.0f : -1.0f; const D2 p = r.at(fromEnd ? r.length() - s : s, &yaw); lantern(go(p, yaw, 0.0f, side * (r.half + 0.95f)), yaw - side * kPi * 0.5f); }
    }
    void pier(D2 shore, int many, bool lamps, bool boats) {      // out to sea from where the land ends, its boards 1.25 m over the water
        const float yaw = kPi + dice.range(-0.12f, 0.12f), deck = 1.25f;
        D2 p = shore;
        for (int k = 0; k < 40 && ground(p) > 0.9f; ++k) p = go(p, yaw, 1.0f);
        p = go(p, yaw, -4.0f);
        for (int k = 0; k < many; ++k) {
            const D2 q = go(p, yaw, 3.0f + 6.0f * static_cast<float>(k));
            lay(lib.pier.first, q, deck, yaw), take(q, 1.4f);
            if (lamps && k % 3 == 1) { const D2 e = go(q, yaw, 0.0f, 1.0f); lay(lib.lantern.first, e, deck, yaw - kPi * 0.5f).lit = 255; plan.lamps.push_back({go(q, yaw, 0.0f, 0.25f), deck + 2.8f, false}); }
            if (boats && k > 1 && dice.chance(0.6f)) { const float side = dice.chance(0.5f) ? 1.0f : -1.0f; const D2 b = go(q, yaw, dice.range(-1.0f, 1.0f), side * (k > 3 && dice.chance(0.6f) ? 3.3f : 2.3f)); const bool big = apart(b, q) > 3.0f; if (free(b, big ? 2.0f : 1.0f)) { Thing& t = lay((big ? lib.fisher : lib.rowboat).pick(dice.next()), b, big ? -0.52f : -0.20f, yaw + dice.range(-0.1f, 0.1f)); t.how = kSwims; take(b, big ? 4.0f : 2.0f); } }
        }
        const D2 end = go(p, yaw, 6.0f * static_cast<float>(many) - 0.8f);
        for (int k = 0; k < 3; ++k) { const D2 q = go(end, yaw, dice.range(-4.0f, -1.0f), dice.range(-0.8f, 0.8f)); const bool c = k != 1; plan.loose.push_back({q, deck + (c ? 0.24f : 0.42f), dice.range(0.0f, kTau), static_cast<std::uint16_t>((c ? lib.crate : lib.barrel).first)}); }
        soul(go(end, yaw, 0.2f), yaw, Does::Fish), plan.souls.back().up = deck - 1000.0f;
    }
    void boat(D2 about) {   // drawn up on the grass
        D2 p;
        for (int k = 0; k < 30; ++k) { p = go(about, dice.range(0.0f, kTau), dice.range(0.0f, 45.0f)); const float h = ground(p), s = land.inland(p.x, p.z); if (h > 0.9f && s > 4.0f && s < 45.0f && verge(p) > 1.6f && free(p, 2.4f)) { Thing& t = lay(lib.rowboat.pick(dice.next()), p, h - 0.02f, 0.0f); const float yaw = dice.range(0.0f, kTau); turnTo(t, basisFromYawPitchRoll(yaw, 0.03f, 0.20f)); take(p, 2.4f); return; } }
    }
    void flock(D2 about, float room) { D2 p; if (!open(about, 0.0f, 130.0f, 7.0f, p, 0.35f)) return; for (int k = 0, n = dice.range(7, 14); k < n; ++k) beast(go(p, dice.range(0.0f, kTau), room * std::sqrt(dice.unit())), Kin_::Sheep, room); }
    void stones(D2 about, const Set& s, int many, float most) { for (int k = 0; k < many; ++k) { D2 p; if (open(about, 6.0f, most, 2.0f, p, 0.6f, 1.0f)) put(s, p, dice.range(0.0f, kTau), dice.range(0.7f, 1.2f), 0.5f), take(p, 2.0f); } }
    void orchard(D2 about, float yaw, int nx, int nz) {
        for (int a = 0; a < nx; ++a) for (int b = 0; b < nz; ++b) { const D2 p = go(about, yaw, 6.2f * (static_cast<float>(b) - 0.5f * static_cast<float>(nz)) + dice.range(-0.35f, 0.35f), 6.8f * (static_cast<float>(a) - 0.5f * static_cast<float>(nx)) + dice.range(-0.35f, 0.35f)); if (verge(p) > 3.4f && !dice.chance(0.06f) && slope(p, 3.0f) < 0.35f) tree(p, a % 4 == 3 ? lib.cherry : lib.apple, dice.range(0.85f, 1.1f), 2.0f); }
    }
    void mill(D2 about, float most) {
        D2 best; float high = -1e9f;
        for (int k = 0; k < 8; ++k) { D2 p; if (open(about, 18.0f, most, 6.5f, p, 0.25f, 4.0f) && ground(p) > high) high = ground(p), best = p; }
        if (high < 0.0f) return;
        const int kind = dice.range(0, 1);
        const float yaw = -0.95f + dice.range(-0.25f, 0.25f), y = foot(best, yaw, 3.0f, 3.0f);   // they stand to the wind
        lay(lib.millBody.first + kind, best, y, yaw).lit = 200;
        const D2 hub = go(best, yaw, 3.05f);
        lay(lib.millSails.first + kind, hub, y + 11.2f, yaw).how = kTurns, take(best, 6.5f);
        for (int k = 0; k < 3; ++k) loose(k ? lib.barrel : lib.crate, go(best, yaw, 5.6f, dice.range(-2.5f, 2.5f)), k ? 0.42f : 0.23f);
    }

    // So many houses, dealt out along all the ways that meet there, the nearest places first.
    void houses(const std::vector<std::pair<std::shared_ptr<const Road>, bool>>& ways, int many, bool coast) {
        std::vector<float> at(ways.size());
        for (float& s : at) s = 26.0f + dice.range(0.0f, 9.0f);
        std::vector<int> side(ways.size(), 1);
        for (int guard = 0; many > 0 && guard < 900; ++guard) {
            std::size_t k = 0;
            for (std::size_t q = 1; q < ways.size(); ++q) if (at[q] < at[k]) k = q;
            const auto& [r, end] = ways[k];
            if (at[k] > 460.0f) break;
            if (at[k] > r->length() - 4.0f) { at[k] = 1e9f; continue; }
            float yaw;
            const D2 p = r->at(end ? r->length() - at[k] : at[k], &yaw);
            const bool ok = homestead(p, yaw, r->half, static_cast<float>(side[k]), coast);
            if (dice.chance(ok ? 0.85f : 0.5f)) side[k] = -side[k];
            at[k] += ok ? dice.range(13.0f, 25.0f) : 6.0f, many -= ok;
        }
    }
    void churchyard(D2 o, float most, const Set& kind) {
        D2 q;
        if (!open(o, 26.0f, most, 13.0f, q, 0.17f, 4.0f)) return;
        const float f = -kPi * 0.5f;                       // its door to the west
        lay(kind.pick(dice.next()), q, foot(q, f, 5.0f, 9.5f) + 0.4f, f).lit = 225;
        const D2 g = go(q, f, 17.5f);
        const bool gate = verge(g) > 1.4f && free(g, 2.0f);
        if (gate) lay(lib.stoneGate.first, g, ground(g), f), take(g, 2.6f);
        for (int k = 0; k < 20; ++k) { const float a = kTau * static_cast<float>(k) / 20.0f; row(lib.stoneWall, go(q, a, 17.5f), go(q, a + kTau / 20.0f, 17.5f), 3.0f, 0.8f, 0.05f, 0.2f); }
        for (int k = 0; k < 6; ++k) { const float a = kTau * (static_cast<float>(k) + 0.25f) / 6.0f; tree(go(q, a, 14.2f), k % 2 ? lib.birch : lib.oak, dice.range(0.7f, 0.9f), 1.2f); }
        take(q, 16.5f), soul(go(q, f, 13.4f, 2.0f), f + kPi, Does::Stand), soul(go(q, f, 13.8f, 3.2f), f + 2.2f, Does::Stand);
    }
    void market(D2 o, float most) {      // two rows of stalls that face each other, and everybody there
        D2 q;
        if (!open(o, 16.0f, most, 13.5f, q, 0.15f, 1.0f)) return;
        const float f = yawTo(q, o);
        const int n = 4 + dice.range(0, 1);
        for (int k = 0; k < n; ++k) for (const float s : {-1.0f, 1.0f}) {
            const D2 p = go(q, f, 4.3f * (static_cast<float>(k) - 0.5f * static_cast<float>(n - 1)), s * 4.4f);
            const float to = f - s * kPi * 0.5f;            // (toward the middle)
            lay(lib.stall.pick(dice.next()), p, ground(p), to + dice.range(-0.05f, 0.05f));
            soul(go(p, to, -0.35f, dice.range(-0.7f, 0.7f)), to, Does::Tend);
            if (dice.chance(0.75f)) soul(go(p, to, 1.65f, dice.range(-1.0f, 1.0f)), to + kPi, Does::Stand);
            for (int e = 0, m = dice.range(1, 3); e < m; ++e) loose(e % 2 ? lib.basket : dice.chance(0.6f) ? lib.barrel : lib.crate, go(p, to, dice.range(0.7f, 1.3f), dice.chance(0.5f) ? 2.0f : -2.0f), e % 2 ? 0.14f : 0.42f);
        }
        for (int k = 0; k < 7; ++k) soul(go(q, f, dice.range(-9.0f, 9.0f), dice.range(-1.3f, 1.3f)), f + (k % 2 ? kPi : 0.0f), k % 3 == 2 ? Does::Carry : Does::Walk, 9.0f, k == 5 ? 1 : 0);
        for (const float s : {-1.0f, 1.0f}) lantern(go(q, f, s * 11.5f, 2.6f), f + kPi * 0.5f);
        const D2 w = go(q, f, -13.0f, 0.0f);
        if (free(w, 2.0f) && verge(w) > 2.0f) put(lib.wagon, w, f + 1.2f), take(w, 3.4f);
        take(q, 13.0f);
    }
    void pond(const Pond& q) {
        const float turn = dice.range(0.0f, kTau);
        for (int k = 0; k < 26; ++k) {
            const float a = dice.range(0.0f, kTau); const D2 e = go(q.at, a, q.r + dice.range(-1.6f, 0.5f));
            if (k < 4) tree(go(q.at, a, q.r + 3.6f), k == 3 ? lib.oak : lib.willow, dice.range(0.8f, 1.0f), 1.5f);
            else if (std::abs(angleDelta(a, turn)) > 0.35f) lay(lib.reeds.pick(dice.next()), e, std::max(ground(e), q.level - 0.5f), a, Vec3(dice.range(0.7f, 1.0f)));
        }
        for (int k = 0; k < 9; ++k) lay(lib.lilies.pick(dice.next()), go(q.at, dice.range(0.0f, kTau), q.r * dice.range(0.5f, 0.86f)), q.level, dice.range(0.0f, kTau));
        // a landing of boards, a boat at it
        const D2 j = go(q.at, turn, q.r - 1.6f);
        lay(lib.pier.first, j, q.level + 0.38f, turn, {0.72f, 1.0f, 0.8f});
        lay(lib.rowboat.pick(dice.next()), go(q.at, turn, q.r - 3.4f, 2.1f), q.level - 0.20f, turn + 0.25f).how = kSwims;
        soul(go(q.at, turn, q.r - 3.6f), turn + kPi, Does::Fish), plan.souls.back().up = q.level + 0.38f - 1000.0f;
        for (int k = 0, n = dice.range(4, 7); k < n; ++k) beast(go(q.at, dice.range(0.0f, kTau), dice.range(0.0f, 0.6f) * q.r), Kin_::Duck, 0.62f * q.r);
        beast(go(q.at, turn + 2.0f, q.r + 2.0f), Kin_::Wader, 6.0f);
    }

    // Where roads part or bend sharply there is always a reason to stop: a place under a roof, a well, a post where the machines fill up, a storehouse, a shrine.
    void forks(const Site& s, const std::vector<std::pair<std::shared_ptr<const Road>, bool>>& ways, bool all) {
        std::vector<float> out;
        for (const auto& [r, end] : ways) if (!r->lane) { const D2 q = r->at(end ? r->length() - 24.0f : 24.0f); out.push_back(yawTo(s.at, q)); }
        std::sort(out.begin(), out.end());
        if (out.empty()) return;
        std::vector<std::pair<float, float>> gaps;      // how wide, and which way its middle lies
        for (std::size_t k = 0; k < out.size(); ++k) { float w = out[(k + 1) % out.size()] - out[k]; if (w <= 0.0f) w += kTau; gaps.push_back({w, out[k] + 0.5f * w}); }
        std::sort(gaps.begin(), gaps.end());
        int kind = static_cast<int>(s.seed >> 11) & 1023;
        for (std::size_t g = 0; g < gaps.size(); ++g) {
            if (g > 0 && (!all || gaps[g].first > 1.75f)) break;
            D2 p; float r = 0.0f; bool found = false;
            for (float m = 4.0f; m < 90.0f && !found; m += 1.0f) { p = go(s.at, gaps[g].second, m), r = verge(p); found = r > 5.2f && free(p, 3.4f) && dry(p, 1.2f) && slope(p, 3.0f) < 0.3f && inland(p) > 9.0f; }
            if (!found) continue;
            const float face = gaps[g].second + kPi, y = ground(p);      // (it looks at the fork)
            switch (kind++ % 6) {
                case 0: lay(lib.solar.pick(dice.next()), p, y + 0.05f, face), soul(go(p, face, 0.35f, 1.25f), face, Does::Stand, 0.0f, 1 + dice.range(0, 2)), plan.souls.back().up = 0.17f; if (dice.chance(0.5f)) beast(go(p, face, 6.0f, 2.0f), Kin_::Carrier, 9.0f); plan.lamps.push_back({p, y + 2.0f, false}); break;
                case 1: lay(lib.halt.pick(dice.next()), p, y, face), soul(go(p, face, -0.92f, dice.range(-1.0f, 1.0f)), face, Does::Sit); if (dice.chance(0.6f)) soul(go(p, face, 0.66f, dice.range(-0.6f, 0.6f)), face + kPi, Does::Sit); break;
                case 2: put(lib.armWell, p, face), soul(go(p, face, 2.0f, 0.5f), face + kPi, Does::Tend), put(lib.bench, go(p, face, 0.4f, -3.0f), face); break;
                case 3: lay(lib.storehouse.first, p, foot(p, face, 1.8f, 1.6f) + 0.12f, face); for (int k = 0; k < 4; ++k) loose(k % 2 ? lib.barrel : lib.crate, go(p, face, dice.range(2.6f, 3.6f), dice.range(-2.4f, 2.4f)), k % 2 ? 0.42f : 0.23f); break;
                case 4: put(lib.shrine, go(p, face, 1.5f), face), put(lib.bench, go(p, face, -0.6f, 1.9f), face), take(go(p, face, -0.6f, 1.9f), 1.0f), soul(go(p, face, 3.1f), face + kPi, Does::Stand); break;
                default: lay(lib.solar.pick(dice.next()), p, y + 0.05f, face), plan.lamps.push_back({p, y + 2.0f, false}); break;
            }
            take(p, 3.8f), lantern(go(p, face, 2.4f, 3.7f), face);
            const D2 shade = go(p, face, -3.6f, dice.chance(0.5f) ? 3.4f : -3.4f);      // and a tree over it
            if (verge(shade) > 2.6f) tree(shade, dice.chance(0.6f) ? lib.oak : lib.willow, dice.range(0.9f, 1.1f), 1.5f);
        }
    }
    float inland(D2 p) const { return land.inland(p.x, p.z); }

    void site(const Cell& c) {
        const Site& s = c.site;
        const D2 o = s.at;
        const bool coast = s.j == 0;
        const auto ways = land.ways(s.i, s.j);      // all the roads that meet there, and which end of each it is
        for (const Pond& p : c.ponds) take(p.at, p.r + 2.0f);
        if (ways.size() > 2) for (int k = 0; k < 24; ++k) { const D2 q = go(o, dice.range(0.0f, kTau), dice.range(3.5f, 8.0f)); if (verge(q) < 1.0f || !dry(q)) continue; put(lib.signpost, q, 0.0f), take(q, 0.6f); break; }      // where ways part
        forks(s, ways, true);
        D2 p;
        switch (s.kind) {
            case Kind::Village: case Kind::Harbour: {
                if (s.kind == Kind::Village) {
                    if (open(o, 14.0f, 46.0f, 2.6f, p)) put(lib.crane, p, dice.range(0.0f, kTau)), take(p, 4.5f);
                    if (s.stop > 0 || dice.chance(0.6f)) if (open(o, 14.0f, 70.0f, 4.2f, p)) { const float f = yawTo(p, o); lay(lib.smithy.first, p, foot(p, f, 3.0f, 2.4f) + 0.05f, f).lit = 230, take(p, 4.6f); plan.smokes.push_back({go(p, f, -1.7f, 2.1f), ground(p) + 5.4f, dice.next()}), plan.lamps.push_back({go(p, f, -0.9f, 2.0f), ground(p) + 1.4f, true}); soul(go(p, f, 1.15f, -0.3f), f + kPi, Does::Smith); }
                    churchyard(o, s.radius * 0.6f, dice.chance(0.35f) ? lib.church : lib.whiteChurch);
                    if (s.market) market(o, s.radius * 0.55f);
                }
                houses(ways, s.homes, coast);
                for (const auto& [r, end] : ways) lanterns(*r, end, s.radius * 0.9f);
                for (int k = 0; k < 7; ++k) { const auto& [r, end] = ways[dice.below(static_cast<std::uint32_t>(ways.size()))]; const float m = dice.range(8.0f, 0.8f * s.radius); float yaw; const D2 q = r->at(end ? r->length() - m : m, &yaw); soul(q, yaw + (dice.chance(0.5f) ? kPi : 0.0f), Does::Walk, 34.0f, dice.chance(0.2f) ? 1 + dice.range(0, 2) : 0); }
                beast(o, Kin_::Autocart, 60.0f), beast(go(o, 1.0f, 3.0f), Kin_::Carrier, 40.0f);
                if (open(o, 8.0f, 50.0f, 2.2f, p)) put(lib.cart, p, dice.range(0.0f, kTau)), take(p, 2.4f);
                if (open(o, 40.0f, 0.95f * s.radius, 5.0f, p)) tree(p, lib.oak, 1.15f, 3.0f), put(lib.bench, go(p, 2.0f, 1.9f), 2.0f);
                for (int k = 0; k < 10; ++k) if (open(o, 30.0f, 1.1f * s.radius, 3.0f, p)) tree(p, k % 3 == 0 ? lib.willow : k % 3 == 1 ? lib.poplar : lib.birch, dice.range(0.8f, 1.1f), 2.0f);
                for (const Pond& q : c.ponds) pond(q);
                if (coast) {
                    const D2 sh{o.x + static_cast<double>(dice.range(-70.0f, 70.0f)), land.coast(o.x) - 14.0};
                    if (s.kind == Kind::Harbour) {
                        for (int k = 0; k < 3; ++k) { const double x = o.x + (k - 1) * 46.0 + static_cast<double>(dice.range(-8.0f, 8.0f)); pier({x, land.coast(x) - 14.0}, 5 + dice.range(0, 4), true, true); }
                        for (int k = 0; k < 2; ++k) { const double x = o.x + (k ? 88.0 : -92.0), z = land.coast(x) - 9.0; const D2 q{x, z}; if (free(q, 5.0f) && verge(q) > 7.0f) lay(lib.boathouse.first, q, std::max(ground(q), 0.6f) + 0.75f, k ? 0.1f : -0.1f).lit = 210, take(q, 5.5f), plan.lamps.push_back({go(q, 0.0f, 3.3f), ground(q) + 2.9f, false}); }
                        for (int k = 0; k < 5; ++k) { const D2 q{o.x + static_cast<double>(dice.range(-100.0f, 100.0f)), land.coast(o.x) - static_cast<double>(dice.range(8.0f, 20.0f))}; if (free(q, 2.6f) && verge(q) > 1.5f && ground(q) > 0.8f) put(lib.nets, q, dice.range(-0.4f, 0.4f)), take(q, 2.6f), soul(go(q, 0.0f, 0.8f), kPi, Does::Tend); }
                        for (int k = 0; k < 9; ++k) { const D2 q{o.x + static_cast<double>(dice.range(-90.0f, 90.0f)), land.coast(o.x) - static_cast<double>(dice.range(12.0f, 24.0f))}; if (ground(q) > 0.9f) loose(k % 3 ? lib.crate : lib.barrel, q, k % 3 ? 0.23f : 0.42f); }
                        for (int k = 0; k < 4; ++k) { const D2 q{o.x + static_cast<double>(dice.range(-190.0f, 190.0f)), land.coast(o.x) + static_cast<double>(dice.range(55.0f, 170.0f))}; lay(lib.fisher.pick(dice.next()), q, -0.52f, dice.range(0.0f, kTau)).how = kSwims; }
                    } else pier(sh, 4, true, true);
                    for (int k = 0; k < (s.kind == Kind::Harbour ? 5 : 4); ++k) boat({o.x + static_cast<double>(dice.range(-120.0f, 120.0f)), land.coast(o.x) - 20.0});
                    for (int k = 0; k < 2; ++k) soul({o.x + static_cast<double>(dice.range(-90.0f, 90.0f)), land.coast(o.x) - 12.0}, kPi, Does::Stand);
                }
                break;
            }
            case Kind::Khutir:
                if (open(o, 9.0f, 26.0f, 2.2f, p)) put(dice.chance(0.5f) ? lib.armWell : lib.crane, p, dice.range(0.0f, kTau)), take(p, 3.4f);
                houses(ways, s.homes, coast);
                for (const auto& [r, end] : ways) lanterns(*r, end, 40.0f);
                for (const Pond& q : c.ponds) pond(q);
                if (open(o, 40.0f, 95.0f, 14.0f, p, 0.25f)) orchard(p, dice.range(0.0f, 1.5f), 4, 5);
                for (int k = 0; k < 4; ++k) if (open(o, 20.0f, 90.0f, 2.6f, p, 0.3f)) put(lib.haystack, p, dice.range(0.0f, kTau)), take(p, 2.7f);
                for (int k = 0; k < 3; ++k) soul(go(o, dice.range(0.0f, kTau), 9.0f), dice.range(0.0f, kTau), k ? Does::Walk : Does::Stand, 26.0f, k == 2 ? 2 : 0);
                flock(go(o, dice.range(0.0f, kTau), 70.0f), 16.0f);
                break;
            case Kind::Lighthouse: {
                D2 q{o.x + 6.0, land.coast(o.x) - 34.0};
                for (int k = 0; k < 30 && (verge(q) < 8.0f || ground(q) < 20.0f); ++k) q.z -= 2.0, q.x += 1.5;
                lay(lib.lighthouse.first, q, foot(q, 0.0f, 4.0f, 4.0f) + 0.4f, 0.0f).lit = 255, take(q, 6.0f);
                for (int k = 0; k < 14; ++k) { const float a = kTau * static_cast<float>(k) / 14.0f; if (k != 3 && k != 4) row(lib.stoneWall, go(q, a, 14.0f), go(q, a + kTau / 14.0f, 14.0f), 3.0f, 0.8f); }
                for (const auto& [r, end] : ways) { float yaw; const D2 w = r->at(end ? r->length() - 40.0f : 40.0f, &yaw); if (homestead(w, yaw, r->half, 1.0f, true)) break; }
                stones(o, lib.crag, 7, 130.0f), flock(o, 26.0f);
                if (open(q, 9.0f, 16.0f, 1.2f, p, 0.4f)) put(lib.bench, p, kPi), take(p, 1.0f), soul(p, kPi, Does::Sit);
                break;
            }
            case Kind::Cliffs:
                stones(o, lib.crag, 9, 170.0f), stones(o, lib.boulder, 18, 170.0f), flock(o, 24.0f);
                p = {o.x, land.coast(o.x) - 13.0}; if (verge(p) > 1.0f) put(lib.bench, p, kPi), take(p, 1.0f);
                soul({o.x + 14.0, land.coast(o.x + 14.0) - 14.0}, kPi, Does::Stand);
                for (int k = 0; k < 3; ++k) beast(go(o, dice.range(0.0f, kTau), 60.0f), Kin_::Wader, 14.0f);
                break;
            case Kind::Meadow:
                if (open(o, 12.0f, 40.0f, 2.5f, p)) put(lib.standing, p, dice.range(0.0f, kTau), 1.2f, 0.7f), take(p, 3.0f);
                stones(o, lib.standing, 4, 160.0f), stones(o, lib.boulder, 12, 190.0f);
                for (int k = 0; k < 7; ++k) if (open(o, 40.0f, 230.0f, 4.0f, p, 0.4f)) beast(p, Kin_::Grazer, 40.0f);
                for (int k = 0; k < 6; ++k) if (open(o, 10.0f, 110.0f, 2.0f, p, 0.4f)) beast(p, Kin_::Wader, 12.0f);
                if (open(o, 20.0f, 60.0f, 4.0f, p)) tree(p, lib.oak, 1.2f, 3.5f), put(lib.bench, go(p, 3.0f, 2.2f), 3.0f);
                soul(go(o, 1.0f, 12.0f), 1.0f, Does::Walk, 20.0f);
                break;
            case Kind::Farm: case Kind::Fields: {
                for (const auto& [r, end] : ways) along(*r, end, s.kind == Kind::Farm ? s.radius : 55.0f, 44.0f, false);
                for (int k = 0; k < 2; ++k) if (open(o, 24.0f, 90.0f, 6.5f, p)) { const float f = yawTo(p, o); lay(lib.barn.pick(dice.next()), p, foot(p, f, 5.0f, 3.0f), f), take(p, 6.5f); if (dice.chance(0.8f)) put(lib.autocart, go(p, f, 6.0f), f + 1.4f), take(go(p, f, 6.0f), 2.2f); }
                if (s.kind == Kind::Farm) {
                    if (open(o, 24.0f, 80.0f, 6.5f, p, 0.16f)) { const float f = dice.range(0.0f, kTau); lay(lib.greenhouse.first, p, foot(p, f, 2.0f, 5.0f) + 0.15f, f).lit = 200, take(p, 6.5f); soul(go(p, f, 7.0f), f + kPi, Does::Tend, 0.0f, 2); }
                    if (open(o, 25.0f, 90.0f, 8.0f, p, 0.2f)) { for (int k = 0; k < 15; ++k) put(lib.hive, go(p, 0.3f, 2.7f * static_cast<float>(k / 5) - 2.7f + dice.range(-0.3f, 0.3f), 2.4f * static_cast<float>(k % 5) - 4.8f + dice.range(-0.3f, 0.3f)), kPi + dice.range(-0.2f, 0.2f)); take(p, 7.0f), soul(go(p, 0.3f, 1.3f, 1.2f), 0.3f, Does::Tend); }
                    if (open(o, 60.0f, 130.0f, 18.0f, p, 0.25f)) orchard(p, dice.range(0.0f, 1.5f), 6, 7), beast(p, Kin_::Spider, 14.0f);
                }
                if (open(o, 12.0f, 60.0f, 2.6f, p)) put(lib.crane, p, dice.range(0.0f, kTau)), take(p, 4.5f);
                for (int k = 0; k < 6; ++k) if (open(o, 30.0f, 130.0f, 2.6f, p, 0.3f)) { if (k % 2) put(lib.haystack, p, dice.range(0.0f, kTau)); else loose(lib.hayroll, p, 0.67f); take(p, 2.7f); }
                for (int k = 0; k < 4; ++k) if (open(o, 40.0f, 140.0f, 1.0f, p, 0.4f)) soul(p, dice.range(0.0f, kTau), k % 2 ? Does::Hoe : Does::Rake, 8.0f, k == 0 ? 1 : k == 2 ? 3 : 0);
                for (int k = 0; k < 3; ++k) beast(go(o, dice.range(0.0f, kTau), dice.range(50.0f, 150.0f)), Kin_::Drone, 50.0f);
                flock(go(o, 2.0f, 110.0f), 18.0f);
                break;
            }
            case Kind::Harvest: {
                for (int k = 0; k < 16; ++k) if (open(o, 16.0f, 170.0f, 2.6f, p, 0.3f)) { if (k % 3 == 0) put(lib.haystack, p, dice.range(0.0f, kTau)); else loose(lib.hayroll, p, 0.67f); take(p, 3.0f); }
                for (int k = 0; k < 9; ++k) if (open(o, 9.0f, 60.0f, 1.6f, p, 0.3f)) { const float f = dice.range(0.0f, kTau); for (int q = 0; q < 4; ++q) lay(lib.sheaf, go(p, f + 1.57f * static_cast<float>(q), 0.42f), ground(p), f + 1.57f * static_cast<float>(q)); take(p, 1.2f); }
                for (int k = 0; k < 9; ++k) if (open(o, 8.0f, 55.0f, 1.0f, p, 0.4f)) soul(p, dice.range(0.0f, kTau), k % 3 == 0 ? Does::Rake : k % 3 == 1 ? Does::Reap : Does::Carry, 14.0f, k == 4 ? 1 : k == 7 ? 3 : 0);
                if (open(o, 8.0f, 40.0f, 2.2f, p)) put(lib.autocart, p, dice.range(0.0f, kTau)), take(p, 2.4f);
                for (int k = 0; k < 3; ++k) beast(go(o, dice.range(0.0f, kTau), dice.range(40.0f, 120.0f)), Kin_::Drone, 60.0f);
                plan.engines.push_back({go(o, 0.7f, 62.0f), dice.range(0.0f, kTau), s.seed});
                if (open(o, 90.0f, 140.0f, 6.0f, p)) { const float f = yawTo(p, o); lay(lib.barn.pick(1), p, foot(p, f, 5.0f, 3.0f), f), take(p, 6.0f); }
                break;
            }
            case Kind::Mills:
                for (int k = 0; k < 3; ++k) mill(o, 60.0f + 45.0f * static_cast<float>(k));
                for (const auto& [r, end] : ways) along(*r, end, 70.0f, 60.0f, false);
                flock(o, 22.0f), flock(go(o, 4.0f, 120.0f), 16.0f);
                for (int k = 0; k < 4; ++k) if (open(o, 30.0f, 120.0f, 2.6f, p, 0.3f)) put(lib.haystack, p, dice.range(0.0f, kTau)), take(p, 2.7f);
                soul(go(o, 0.5f, 10.0f), 0.5f, Does::Stand), soul(go(o, 3.0f, 14.0f), 3.0f, Does::Carry, 24.0f);
                break;
            case Kind::Ruins: {
                D2 q; if (!open(o, 20.0f, 30.0f, 13.0f, q, 0.4f, 1.0f)) q = go(o, 0.8f, 30.0f);
                const float f = dice.range(0.0f, kTau);
                for (int k = 0; k < 4; ++k) { const D2 e = go(q, f, 8.9f * (static_cast<float>(k) - 1.5f)); if (verge(e) > 1.6f) lay(lib.ruinArch.first + k % 2, e, foot(e, f + kPi * 0.5f, 4.0f, 0.6f), f + kPi * 0.5f), take(e, 3.6f); }
                for (int k = 0; k < 4; ++k) { const D2 e = go(go(q, f, 8.9f * (static_cast<float>(k) - 1.5f)), f, 0.0f, 12.0f); if (verge(e) > 1.6f) lay((k == 1 ? lib.ruinArch : lib.ruinWall).pick(dice.next()), e, foot(e, f + kPi * 0.5f, 4.0f, 0.6f), f + kPi * 0.5f), take(e, 3.6f); }
                { const D2 e = go(go(q, f, 21.0f), f, 0.0f, 6.0f); if (verge(e) > 4.0f) lay(lib.ruinTower.first, e, foot(e, f, 3.0f, 3.0f), f), take(e, 4.5f); }
                stones(o, lib.boulder, 26, 45.0f), stones(o, lib.standing, 2, 45.0f);
                for (int k = 0; k < 3; ++k) beast(go(o, dice.range(0.0f, kTau), 26.0f), k ? Kin_::Grazer : Kin_::Wader, 16.0f);
                break;
            }
            case Kind::Forest:
                stones(o, lib.standing, 3, 40.0f), stones(o, lib.boulder, 14, 90.0f);
                if (open(o, 4.0f, 16.0f, 1.2f, p, 0.4f, 0.6f)) put(lib.bench, p, yawTo(p, o)), take(p, 1.0f), soul(p, yawTo(p, o), Does::Sit);
                lantern(go(o, 0.4f, 0.0f, 3.2f), 0.4f - kPi * 0.5f);
                for (int k = 0; k < 4; ++k) beast(go(o, dice.range(0.0f, kTau), dice.range(35.0f, 120.0f)), Kin_::Grazer, 24.0f);
                break;
            case Kind::Church: {
                D2 q; if (!open(o, 22.0f, 48.0f, 12.0f, q, 0.18f)) q = go(o, 0.8f, 34.0f);
                const float f = -kPi * 0.5f;      // its door to the west
                { const D2 g = go(q, f, 23.0f); if (verge(g) > 1.0f) lay(lib.stoneGate.first, g, ground(g), f), take(g, 2.4f); }
                lay(lib.church.first, q, foot(q, f, 5.0f, 9.0f) + 0.45f, f).lit = 235, take(q, 14.0f);
                for (int k = 0; k < 22; ++k) { const float a = kTau * static_cast<float>(k) / 22.0f; if (verge(go(q, a, 23.0f)) > 1.0f) row(lib.stoneWall, go(q, a, 23.0f), go(q, a + kTau / 22.0f, 23.0f), 3.0f, 0.8f, 0.05f); }
                for (int k = 0; k < 8; ++k) { const float a = kTau * (static_cast<float>(k) + 0.5f) / 8.0f; tree(go(q, a, 19.0f), k % 2 ? lib.birch : lib.poplar, dice.range(0.85f, 1.05f), 1.4f); }
                for (const auto& [r, end] : ways) along(*r, end, s.radius, 40.0f, false), lanterns(*r, end, 80.0f);
                soul(go(q, f, 16.0f), f + kPi, Does::Stand), plan.souls.back().who = 8, plan.souls.back().she = false, soul(go(q, f, 17.0f, 1.4f), f + kPi, Does::Stand), soul(o, 0.4f, Does::Walk, 30.0f), soul(go(o, 1.0f, 9.0f), 2.0f, Does::Walk, 30.0f);
                break;
            }
            case Kind::Orchard: {
                for (const auto& [r, end] : ways) along(*r, end, 60.0f, 60.0f, false);
                for (int k = 0; k < 5; ++k) if (open(o, 34.0f, 135.0f, 14.0f, p, 0.3f)) { orchard(p, 0.35f, 6, 6), beast(p, Kin_::Spider, 16.0f); for (int q = 0; q < 5; ++q) loose(q % 2 ? lib.basket : lib.crate, go(p, dice.range(0.0f, kTau), dice.range(3.0f, 14.0f)), q % 2 ? 0.14f : 0.23f); soul(go(p, 1.0f, 3.2f), 1.0f, Does::Tend, 0.0f, k % 2 ? 1 : 0), soul(go(p, 4.0f, 6.0f), 2.0f, Does::Carry, 16.0f, k == 2 ? 3 : 0); }
                beast(o, Kin_::Carrier, 40.0f);
                break;
            }
            case Kind::Plateau:
                stones(o, lib.standing, 3, 90.0f), stones(o, lib.boulder, 16, 180.0f), flock(o, 26.0f);
                for (int k = 0; k < 4; ++k) if (open(o, 40.0f, 200.0f, 4.0f, p, 0.4f)) beast(p, Kin_::Grazer, 40.0f);
                if (open(o, 10.0f, 40.0f, 1.2f, p, 0.4f)) put(lib.bench, p, kPi), take(p, 1.0f);
                break;
        }
    }

    // Something every couple of hundred metres, and the trees, walls and stones between.
    void roadside(const Road& r, const Site& s) {
        const float whole = r.length();
        for (const Bridge& b : r.bridges) {
            const float y = 0.5f * (b.y0 + b.y1);
            const bool wood = hashUnit(s.seed ^ 31u ^ static_cast<std::uint64_t>(r.to[0] - r.from[0])) < 0.5f && !(r.from[0] == 2 && r.from[1] == 0);
            Thing& t = lay(wood ? lib.woodBridge.first : lib.bridge.first, b.at, y - 0.05f, b.yaw, {r.half + 0.35f > 1.95f ? 1.12f : 1.0f, 1.0f, b.half});
            Basis m = basisFromYawPitch(b.yaw, std::atan2(b.y1 - b.y0, 2.0f * b.half));
            turnTo(t, m), take(b.at, b.half + 1.0f);
            for (int k = 0; k < 4; ++k) { const D2 q = go(b.at, b.yaw, (k & 1 ? 1.0f : -1.0f) * (b.half + 4.0f), (k & 2 ? 1.0f : -1.0f) * dice.range(5.0f, 11.0f)); if (dry(q, 0.6f) || ground(q) > 0.5f) tree(q, lib.willow, dice.range(0.85f, 1.1f), 1.5f); }
            soul(go(b.at, b.yaw, 0.0f, 1.45f), b.yaw + kPi * 0.5f, Does::Lean), plan.souls.back().up = y + 1.22f - 1000.0f;
        }
        const float from = s.radius * 0.9f, to = whole - 110.0f;
        const auto beside = [&](float m, float away, float side, float* yaw) { const D2 p = r.at(m, yaw); return go(p, *yaw, 0.0f, side * (r.half + away)); };
        float yaw;
        for (float m = from; m < to;) {                      // avenues, in stretches
            const float n = landNoise(static_cast<double>(m) / 210.0, 0.5, s.seed ^ static_cast<std::uint64_t>(r.to[0] * 7 + r.to[1])), side = dice.chance(0.5f) ? 1.0f : -1.0f;
            const D2 p = beside(m, dice.range(1.9f, 2.8f), side, &yaw);
            const float s_ = land.inland(p.x, p.z);
            if (n > 0.10f && s_ > 60.0f && land.forest(near, p.x, p.z) < 0.2f) {
                const Set& kind = static_cast<int>((s.seed >> 7) + static_cast<std::uint64_t>(m / 210.0f)) % 3 == 0 ? lib.birch : static_cast<int>((s.seed >> 9)) % 2 ? lib.poplar : lib.cherry;
                for (const float d : {-1.0f, 1.0f}) { const D2 q = beside(m, dice.range(2.0f, 2.9f), d, &yaw); if (verge(q) > 1.4f && !dice.chance(0.12f)) tree(q, kind, dice.range(0.85f, 1.15f), 1.6f); }
                m += dice.range(8.5f, 11.5f);
            } else {
                const float d = dice.unit();
                const D2 q = beside(m, dice.range(1.2f, 5.5f), side, &yaw);
                if (verge(q) > 0.8f && dry(q)) {
                    if (d < 0.35f && free(q, 1.0f)) put(lib.bush, q, dice.range(0.0f, kTau), dice.range(0.7f, 1.2f)), take(q, 1.0f);
                    else if (d < 0.62f && free(q, 0.8f)) put(lib.boulder, q, dice.range(0.0f, kTau), dice.range(0.35f, 0.9f), 0.12f), take(q, 0.8f);
                    else if (d < 0.70f) tree(beside(m, dice.range(4.0f, 9.0f), side, &yaw), s_ > 150.0f ? lib.oak : lib.apple, dice.range(0.8f, 1.1f), 2.4f);
                    else if (d < 0.78f && free(q, 1.0f)) put(lib.kalyna, q, dice.range(0.0f, kTau)), take(q, 1.2f);
                }
                m += dice.range(9.0f, 24.0f);
            }
        }
        for (float m = from + 20.0f; m < to; m += dice.range(120.0f, 260.0f)) {      // walls of dry stone
            const float side = dice.chance(0.5f) ? 1.0f : -1.0f, long_ = dice.range(18.0f, 60.0f), off = dice.range(0.9f, 1.8f);
            if (dice.chance(r.from[1] + r.to[1] == 0 ? 0.25f : 0.62f)) continue;
            for (float q = 0.0f; q < long_ && m + q + 6.0f < to; q += 6.0f) row(lib.stoneWall, beside(m + q, off, side, &yaw), beside(m + q + 6.0f, off, side, &yaw), 3.0f, 0.5f, 0.08f);
        }
        for (float m = from - 20.0f; m < to; m += 6.0f) for (const float side : {-1.0f, 1.0f}) {      // where it goes through ripe wheat, not far from people: fences of poles
            const D2 in = beside(m + 3.0f, 9.0f, side, &yaw);
            const Parcel q = land.parcel(near, in.x, in.z);
            if ((q.crop != Crop::Wheat && q.crop != Crop::Rye && q.crop != Crop::Sunflower) || hashUnit(q.id ^ 21u) > (m < 700.0f || m > whole - 700.0f ? 0.72f : 0.25f)) continue;
            row(hashUnit(q.id ^ 22u) < 0.3f ? lib.wattle : lib.rail, beside(m, 1.9f, side, &yaw), beside(m + 6.0f, 1.9f, side, &yaw), hashUnit(q.id ^ 22u) < 0.3f ? 2.4f : 3.0f, 1.2f, 0.02f, 0.2f);
        }
        beast(r.at(dice.range(from, std::max(to, from + 1.0f))), Kin_::Oxen, 0.0f);
        for (float m = from + dice.range(20.0f, 90.0f); m < to; m += dice.range(130.0f, 240.0f)) {      // a thing to come upon
            const float side = dice.chance(0.5f) ? 1.0f : -1.0f;
            const D2 p = beside(m, dice.range(3.5f, 6.5f), side, &yaw);
            if (verge(p) < 2.0f || !dry(p, 1.3f) || slope(p, 3.0f) > 0.35f || land.inland(p.x, p.z) < 12.0f || !free(p, 2.4f)) continue;
            const float in = yaw - side * kPi * 0.5f;
            switch (dice.below(15)) {
                case 13: case 14: put(lib.shrine, go(p, in, 1.6f), in), take(p, 1.4f), stones(p, lib.boulder, 4, 9.0f); if (dice.chance(0.4f)) soul(go(p, in, 3.0f), in + kPi, Does::Stand); break;
                case 0: tree(go(p, in, -2.0f), lib.oak, 1.15f, 2.6f), put(lib.bench, go(p, in, 0.6f), in), soul(go(p, in, 0.62f), in, Does::Sit); break;
                case 1: put(lib.crane, p, dice.range(0.0f, kTau)), take(p, 4.0f); break;
                case 2: put(lib.cart, p, yaw + dice.range(-0.4f, 0.4f)), take(p, 2.4f); for (int k = 0; k < 5; ++k) loose(k % 2 ? lib.pumpkin : lib.crate, go(p, dice.range(0.0f, kTau), dice.range(2.0f, 3.2f)), k % 2 ? 0.17f : 0.23f); break;
                case 3: for (int k = 0; k < 4; ++k) { const D2 q = go(p, in, -4.0f - 3.0f * static_cast<float>(k), dice.range(-6.0f, 6.0f)); if (dry(q)) loose(lib.hayroll, q, 0.67f); } break;
                case 4: put(lib.standing, p, dice.range(0.0f, kTau), dice.range(0.6f, 1.0f), 0.5f), take(p, 2.0f); break;
                case 5: flock(go(p, in, -26.0f), 13.0f), soul(go(p, in, -2.0f), in + kPi, Does::Lean), plan.souls.back().who = 9, plan.souls.back().she = false; break;
                case 6: for (int k = 0; k < 6; ++k) put(lib.hive, go(p, in, -2.4f * static_cast<float>(k / 3), 2.2f * static_cast<float>(k % 3) - 2.2f), in + dice.range(-0.2f, 0.2f)); take(p, 4.0f); break;
                case 7: lay(lib.ruinWall.pick(dice.next()), go(p, in, -5.0f), foot(go(p, in, -5.0f), in, 4.0f, 1.0f), in + 0.3f), take(go(p, in, -5.0f), 5.0f), beast(p, Kin_::Wader, 9.0f); break;
                case 8: put(lib.haystack, p, dice.range(0.0f, kTau)), take(p, 2.6f), soul(go(p, in, 2.6f), in + kPi, Does::Rake, 2.0f); break;
                case 9: put(lib.stump, p, dice.range(0.0f, kTau)), put(lib.stump, go(p, 1.0f, 2.2f), dice.range(0.0f, kTau)), take(p, 3.0f), soul(go(p, in, 1.4f), in, Does::Stand); break;
                case 10: soul(p, dice.range(0.0f, kTau), Does::Hoe, 6.0f, 1 + dice.range(0, 2)), beast(go(p, in, -14.0f), Kin_::Drone, 26.0f); break;
                case 11: for (int k = 0; k < 3; ++k) beast(go(p, in, dice.range(-60.0f, -25.0f), dice.range(-14.0f, 14.0f)), Kin_::Grazer, 24.0f); break;
                default: { put(lib.well, p, in), take(p, 1.6f), loose(lib.can, go(p, in, 1.3f, 0.6f), 0.27f), soul(go(p, in, 1.2f, -0.4f), in + kPi, Does::Tend); break; }
            }
        }
        for (int k = 0; k < 3; ++k) { const float m = dice.range(from, std::max(to, from + 1.0f)); const D2 p = r.at(m, &yaw); soul(p, yaw + (k & 1 ? kPi : 0.0f), Does::Walk, 60.0f, k == 2 && dice.chance(0.5f) ? 1 + dice.range(0, 2) : 0); }
    }
};

std::shared_ptr<const Places::Plan> Places::plan(int i, int j) const {
    if (j < 0) return nullptr;
    {
        std::lock_guard<std::mutex> l(lock_);
        if (const auto f = plans_.find({i, j}); f != plans_.end()) return f->second;
    }
    const auto c = land_.cell(i, j);
    auto p = std::make_shared<Plan>();
    double x0 = c->site.at.x - 330.0, x1 = c->site.at.x + 330.0, z0 = c->site.at.z - 330.0, z1 = c->site.at.z + 330.0;
    for (const auto& r : c->roads) x0 = std::min(x0, r->x0 - 60.0), x1 = std::max(x1, r->x1 + 60.0), z0 = std::min(z0, r->z0 - 60.0), z1 = std::max(z1, r->z1 + 60.0);
    Maker m{land_, lib_, *p, land_.near(x0, z0, x1, z1), Rng(c->site.seed, 9)};
    if (!c->site.gone) m.site(*c);
    for (const auto& r : c->roads) if (!r->lane) m.roadside(*r, c->site);
    std::lock_guard<std::mutex> l(lock_);
    return plans_.emplace(std::pair{i, j}, std::move(p)).first->second;
}
void Places::forget(int i, int j, int far) const {
    std::lock_guard<std::mutex> l(lock_);
    std::erase_if(plans_, [&](const auto& e) { return std::abs(e.first.first - i) > far || std::abs(e.first.second - j) > far; });
}

std::shared_ptr<Block> Places::landmarks(int i, int j, float least) const {
    auto out = std::make_shared<Block>();
    out->i = i, out->j = j;
    if (j < 0) return out;
    out->x = land_.cell(i, j)->site.at.x, out->z = land_.cell(i, j)->site.at.z;
    for (const Laid& l : plan(i, j)->things) if (lib_.all[l.t.model].see >= least) { Thing t = l.t; t.at.x = static_cast<float>(l.at.x - out->x), t.at.z = static_cast<float>(l.at.z - out->z); out->things.push_back(t); }
    return out;
}

std::shared_ptr<Block> Places::block(int bi, int bj) const {
    auto out = std::make_shared<Block>();
    out->i = bi, out->j = bj, out->x = bi * kBlock, out->z = bj * kBlock;
    const double x0 = bi * kBlock, z0 = bj * kBlock, x1 = x0 + kBlock, z1 = z0 + kBlock;
    const auto in = [&](D2 p) { return p.x >= x0 && p.x < x1 && p.z >= z0 && p.z < z1; };
    const double shore = land_.coast(x0 + 0.5 * kBlock);
    if (z0 > shore + 260.0) return out;
    Plan own;
    std::vector<Taken> taken;
    const int ci = Land::cellI(x0 + 0.5 * kBlock), cj = land_.cellJ(x0, z0 + 0.5 * kBlock);
    for (int a = ci - 3; a <= ci + 3; ++a) for (int b = std::max(cj - 3, 0); b <= cj + 3; ++b) {
        const auto p = plan(a, b);
        for (const Laid& l : p->things) if (in(l.at)) own.things.push_back(l);
        for (const Taken& t : p->taken) if (t.at.x > x0 - 20.0 && t.at.x < x1 + 20.0 && t.at.z > z0 - 20.0 && t.at.z < z1 + 20.0) taken.push_back(t);
        const auto some = [&](const auto& from, auto& to) { for (const auto& e : from) if (in(e.at)) to.push_back(e); };
        some(p->souls, out->souls), some(p->beasts, out->beasts), some(p->lamps, out->lamps), some(p->loose, out->loose), some(p->smokes, out->smokes), some(p->engines, out->engines);
    }
    own.taken = std::move(taken);
    Maker m{land_, lib_, own, land_.near(x0, z0, x1, z1), Rng(hashCoord(0x51ED, bi, bj), 3)};
    const std::size_t laid = own.things.size();
    (void)laid;
    // The woods, and what grows by itself.
    constexpr int kN = 20;
    constexpr double kStep = kBlock / kN;
    for (int a = 0; a < kN; ++a) for (int b = 0; b < kN; ++b) {
        Rng r(hashCoord(0x7EEE, bi * kN + a, bj * kN + b), 2);
        const D2 p{x0 + (a + static_cast<double>(r.unit())) * kStep, z0 + (b + static_cast<double>(r.unit())) * kStep};
        const double s = land_.inland(p.x, p.z);
        if (s < 3.0) continue;
        const float wild = land_.wood(m.near, p.x, p.z), f = smoothstep(0.155f, 0.27f, wild), dice = r.unit(), water = static_cast<float>(std::abs(land_.river(p.x, p.z)));
        const float yaw = r.range(0.0f, kTau);
        m.dice = r;
        // thickets and gaps, a few to a hundred steps across, and pairs grown up side by side: no two of them stand as if planted
        const double u = 0.83 * p.x - 0.56 * p.z, w = 0.56 * p.x + 0.83 * p.z;
        const float crowd = clampf(0.62f + 0.75f * landNoise(u / 23.0, w / 23.0, 71) + 0.45f * landNoise(w / 9.0, u / 9.0, 72), 0.10f, 1.35f);
        // The wood's edge: guelder rose, thorn and young trees, thicker than the wood itself; and the same where a road goes through one.
        const float rim = std::max(smoothstep(0.075f, 0.12f, wild) * (1.0f - smoothstep(0.19f, 0.27f, wild)), f > 0.5f ? 0.65f * (1.0f - smoothstep(4.0f, 9.0f, m.verge(p))) : 0.0f);
        if (rim > 0.05f && r.unit() < 0.85f * rim) {
            for (int k = 0, many = r.range(1, 3); k < many; ++k) {
                const D2 q = go(p, r.range(0.0f, kTau), r.range(0.0f, 3.6f)); const float g = m.ground(q);
                if (m.verge(q) < 1.7f || !m.free(q, 0.9f) || g < 1.2f || land_.toWood(q.x, q.z) > 2.5f) continue;
                const float e = r.unit();
                if (e < 0.80f) m.lay((e < 0.58f ? lib_.bush : lib_.kalyna).pick(r.next()), q, g - 0.06f, r.range(0.0f, kTau), Vec3(r.range(0.55f, 1.35f)));
                else m.lay((e < 0.9f ? lib_.birch : lib_.oak).pick(r.next()), q, g - 0.06f, r.range(0.0f, kTau), Vec3(r.range(0.28f, 0.6f)));
            }
        }
        if (dice < f * 0.80f * crowd) {
            if (m.verge(p) < 2.6f || !m.free(p, 1.2f)) continue;
            const float kind = landNoise(p.x / 190.0, p.z / 190.0, 77) + 0.5f * r.signedUnit(), h = m.ground(p);
            if (h < 1.2f) continue;
            const Set& set = kind > 0.32f ? lib_.pine : kind < -0.25f ? lib_.birch : lib_.oak;
            m.lay(set.pick(r.next()), p, h - 0.08f, yaw, Vec3(r.range(0.75f, 1.12f)));
            for (int k = 0, more = crowd > 0.8f ? r.range(0, 2) : 0; k < more; ++k) { const D2 q = go(p, r.range(0.0f, kTau), r.range(1.7f, 4.6f)); const float g = m.ground(q); if (m.verge(q) > 2.6f && g > 1.2f && m.free(q, 1.0f)) m.lay(set.pick(r.next()), q, g - 0.08f, r.range(0.0f, kTau), Vec3(r.range(0.45f, 1.0f))); }
            if (r.chance(0.30f)) { const D2 q = go(p, yaw, r.range(1.5f, 3.0f)); if (m.verge(q) > 1.5f) m.lay((r.chance(0.8f) ? lib_.bush : lib_.stump).pick(r.next()), q, m.ground(q) - 0.05f, yaw, Vec3(r.range(0.45f, 0.95f))); }
            continue;
        }
        if (water < 26.0f && s > 20.0) {          // the river's banks
            const float h = m.ground(p);
            if (h > -0.65f && h < 0.55f && dice < 0.85f && m.verge(p) > 2.0f) { for (int k = 0; k < 3; ++k) { const D2 q = go(p, r.range(0.0f, kTau), r.range(0.0f, 2.2f)); const float g = m.ground(q); if (g > -0.75f && g < 0.5f && m.verge(q) > 2.0f) m.lay(lib_.reeds.pick(r.next()), q, std::max(g, -0.6f), yaw, Vec3(r.range(0.8f, 1.25f))); } }
            else if (h > 0.7f && dice < 0.12f && m.verge(p) > 3.0f && m.free(p, 2.0f)) m.lay(lib_.willow.pick(r.next()), p, h - 0.1f, yaw, Vec3(r.range(0.75f, 1.1f)));
            continue;
        }
        if (s < 120.0) {                          // the shore's own stones and thorn
            const float h = m.ground(p), st = m.slope(p, 2.0f);
            if (h > 0.6f && dice < (st > 0.7f ? 0.16f : 0.035f) && m.verge(p) > 1.6f && m.free(p, 1.2f)) m.lay((st > 0.7f && r.chance(0.4f) ? lib_.crag : lib_.boulder).pick(r.next()), p, h - 0.4f, yaw, Vec3(st > 0.7f ? r.range(0.35f, 0.8f) : r.range(0.5f, 1.1f)));
            else if (h > 2.5f && dice > 0.95f && m.verge(p) > 1.6f && m.free(p, 1.0f)) m.lay(lib_.bush.pick(r.next()), p, h - 0.05f, yaw, Vec3(r.range(0.5f, 0.9f)));
            continue;
        }
        const Parcel q = land_.parcel(m.near, p.x, p.z);
        if (q.blockEdge < 3.4f && dice < 0.30f) {   // hedges and trees on the balks
            const float h = m.ground(p);
            if (m.verge(p) < 2.5f || !m.free(p, 1.3f) || h < 1.4f) continue;
            const float n = landNoise(p.x / 120.0, p.z / 120.0, 78);
            if (n > 0.0f) m.lay((dice < 0.07f ? (n > 0.3f ? lib_.oak : lib_.poplar) : dice < 0.24f ? lib_.bush : lib_.kalyna).pick(r.next()), p, h - 0.06f, yaw, Vec3(r.range(0.65f, 1.1f)));
        } else if (q.crop == Crop::None && dice < 0.012f + 0.05f * smoothstep(0.15f, 0.5f, landNoise(p.x / 260.0, p.z / 260.0, 79))) {
            const float h = m.ground(p);
            if (m.verge(p) > 3.0f && m.free(p, 2.0f) && h > 1.4f && m.slope(p, 2.0f) < 0.5f) m.lay((dice < 0.004f ? lib_.oak : r.chance(0.35f) ? lib_.boulder : r.chance(0.7f) ? lib_.bush : lib_.birch).pick(r.next()), p, h - 0.1f, yaw, Vec3(r.range(0.5f, 1.0f)));
        }
    }
    // Rocks standing in the sea under the cliffs.
    { Rng r(hashCoord(0x5EA5, bi, bj), 2); const D2 p{x0 + static_cast<double>(r.unit()) * kBlock, z0 + static_cast<double>(r.unit()) * kBlock}; const float s = land_.inland(p.x, p.z), high = land_.cliff(p.x); if (s < -22.0f && s > -190.0f && high > 14.0f && r.chance(0.42f)) for (int k = 0, n = r.range(1, 3); k < n; ++k) { const D2 q = go(p, r.range(0.0f, kTau), 14.0f * static_cast<float>(k)); m.dice = r, m.lay(lib_.stack.pick(r.next()), q, -1.5f, r.range(0.0f, kTau), Vec3(r.range(0.45f, 1.15f))); } }
    // In order: what is seen from afar comes first.
    std::stable_partition(own.things.begin(), own.things.end(), [&](const Laid& l) { return lib_.all[l.t.model].see * l.t.grow.x > 700.0f; });
    out->low = 1e9f, out->high = -1e9f;
    for (Laid& l : own.things) {
        l.t.at.x = static_cast<float>(l.at.x - x0), l.t.at.z = static_cast<float>(l.at.z - z0);
        const Model& o = lib_.all[l.t.model];
        if (!o.solids.empty() || l.t.model == lib_.pier.first || l.t.model == lib_.bridge.first || l.t.model == lib_.woodBridge.first) out->hard.push_back(static_cast<std::uint16_t>(out->things.size()));
        if (o.see * l.t.grow.x > 700.0f) ++out->big;
        out->low = std::min(out->low, l.t.at.y + o.low * l.t.grow.y), out->high = std::max(out->high, l.t.at.y + o.high * l.t.grow.y);
        out->things.push_back(l.t);
    }
    return out;
}

}  // namespace lany
