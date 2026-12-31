// The old city that hangs over the sea: a rock two kilometres across, broken off below, and on it terraces, halls and towers, tower upon tower.
#include "core/jobs.hpp"
#include "core/log.hpp"
#include <chrono>

#include "core/log.hpp"
#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

const Vec3 kWall{0.235f, 0.220f, 0.190f}, kRoof{0.130f, 0.135f, 0.135f};

void spire(Mesh& m, Vec3 at, float w, float h, int f, Rng& r) {      // one tower: storeys that step back, buttresses, a lantern, a needle
    const Xf was = m.at;
    const int sides = r.chance(0.5f) ? 8 : r.chance(0.5f) ? 6 : 4;
    m.at = was * move(at) * turnY(r.range(0.0f, kPi));
    const int tiers = f == 2 ? 3 : 4 + static_cast<int>(r.unit() * 3.0f);
    float y = -h * 0.16f, k = w;
    for (int t = 0; t < tiers; ++t) {
        const float u = static_cast<float>(t) / static_cast<float>(tiers), rise = h * 0.70f * (t ? 1.0f - 0.45f * u : 1.5f) / static_cast<float>(tiers) * 1.25f;
        m.of(Haze, kWall * r.range(0.85f, 1.1f)), m.lathe({{k, y}, {k * 0.965f, y + rise * 0.93f}}, sides, 1, 1, true);
        m.tint = kWall * 1.12f, m.lathe({{k * 0.97f, y + rise * 0.90f}, {k * 1.09f, y + rise * 0.95f}, {k * 1.09f, y + rise}, {k * 0.7f, y + rise * 1.02f}}, sides, 1, 1, true);
        if (f == 0) for (int s = 0; s < sides; ++s) {
            const float a = kTau * static_cast<float>(s) / static_cast<float>(sides), q = k * 1.02f;
            m.of(Haze, kWall * 0.95f), m.at = was * move(at) * move(q * std::cos(a), 0, q * std::sin(a));
            m.lathe({{k * 0.13f, y}, {k * 0.10f, y + rise * 1.05f}, {k * 0.115f, y + rise * 1.08f}, {0.0f, y + rise * 1.42f}}, 4, 1, 1, true, a);
            m.at = was * move(at);
        }
        y += rise, k *= r.range(0.66f, 0.80f);
    }
    m.of(Haze, kRoof), m.lathe({{k * 1.10f, y}, {k * 0.98f, y + k * 0.7f}, {k * 0.55f, y + k * 1.5f}, {k * 0.36f, y + k * 2.4f}, {k * 0.40f, y + k * 2.7f}, {k * 0.17f, y + k * 3.4f}, {k * 0.10f, std::max(y + k * 5.2f, h * 0.94f)}, {0.0f, std::max(y + k * 6.0f, h * 1.02f)}}, f == 0 ? 12 : 7);
    m.at = was;
}
void hall(Mesh& m, Vec3 at, Vec3 half, float yaw, int f, Rng& r) {
    const Xf was = m.at;
    m.at = was * move(at) * turnY(yaw);
    m.of(Haze, kWall * r.range(0.82f, 1.12f)), m.box({-half.x, -half.y * 0.8f, -half.z}, {half.x, half.y, half.z});
    if (r.chance(0.45f)) { m.of(Haze, kRoof); for (const float s : {-1.0f, 1.0f}) m.quad({-half.x * 1.04f, half.y, s * half.z * 1.08f}, {half.x * 1.04f, half.y, s * half.z * 1.08f}, {half.x * 1.04f, half.y + half.z * 0.9f, 0}, {-half.x * 1.04f, half.y + half.z * 0.9f, 0}); m.of(Haze, kWall); for (const float s : {-1.0f, 1.0f}) m.face({s * half.x, half.y, -half.z}, {s * half.x, half.y, half.z}, {s * half.x, half.y + half.z * 0.85f, 0}); }
    else m.box({-half.x * 1.05f, half.y * 0.93f, -half.z * 1.05f}, {half.x * 1.05f, half.y * 1.0f, half.z * 1.05f}, true);
    if (f == 0) { const int n = static_cast<int>(half.x / 9.0f) + 2; for (int k = 0; k < n; ++k) for (const float s : {-1.0f, 1.0f}) { const float x = lerp(-half.x, half.x, static_cast<float>(k) / static_cast<float>(n - 1)); m.box({x - 1.8f, -half.y * 0.8f, s * half.z - 2.2f}, {x + 1.8f, half.y * 1.12f, s * half.z + 2.2f}); } }
    m.at = was;
}

Model fortress(int n) {
    Model o;
    parallelFor(3, [&](int f) {
        Mesh& m = o.lod[f];
        Rng r(5000u + static_cast<unsigned>(n) * 31u);
        const float A = n == 0 ? 1150.0f : 860.0f, B = A * 0.62f, s = 3.1f * static_cast<float>(n + 1);
        const int na = f == 0 ? 220 : f == 1 ? 90 : 40, nr = f == 0 ? 80 : f == 1 ? 34 : 14;
        const auto edge = [=](float a) { return 1.0f + 0.10f * std::sin(a * 3.0f + s) + 0.07f * std::sin(a * 5.0f + 2.0f * s) + 0.035f * std::sin(a * 11.0f + s) + 0.018f * std::sin(a * 23.0f + 3.0f * s) + 0.008f * std::sin(a * 57.0f); };
        const auto ground = [=](float x, float z) { const float q = std::hypot(x / A, z / B); return 250.0f * std::pow(std::max(1.0f - std::hypot((x + 0.18f * A) / A, z / B), 0.0f), 1.25f) + 14.0f * std::sin(x * 0.017f + s) * std::sin(z * 0.019f) - 60.0f * smoothstep(0.88f, 1.05f, q); };
        // The table it stands on: its top, then the cliff, then legs and hanging rock below. Bored through by two great arches.
        std::vector<std::vector<Vec3>> top, side;
        for (int k = 0; k <= nr / 2; ++k) { const float q = std::max(static_cast<float>(k) / static_cast<float>(nr / 2), 0.002f); std::vector<Vec3> p; for (int j = 0; j < na; ++j) { const float a = kTau * static_cast<float>(j) / static_cast<float>(na), x = A * q * edge(a) * std::cos(a), z = B * q * edge(a) * std::sin(a); p.push_back({x, ground(x, z), z}); } top.push_back(p); }
        const auto deep = [=](float a) {      // how far down the rock goes there
            const float c = std::cos(a);
            const float leg = std::max({std::exp(-std::pow(angleDelta(a, 0.15f) / 0.75f, 4.0f)), std::exp(-std::pow(angleDelta(a, kPi - 0.05f) / 0.42f, 4.0f)), 0.95f * std::exp(-std::pow(angleDelta(a, 1.18f) / 0.34f, 4.0f)), 0.95f * std::exp(-std::pow(angleDelta(a, -1.12f) / 0.36f, 4.0f)), 0.75f * std::exp(-std::pow(angleDelta(a, 2.32f) / 0.10f, 4.0f))});
            return 170.0f + 640.0f * leg + 45.0f * std::sin(a * 9.0f + s) + 22.0f * std::sin(a * 27.0f + s) + 40.0f * c;
        };
        for (int k = 0; k <= nr; ++k) {
            const float t = static_cast<float>(k) / static_cast<float>(nr);
            std::vector<Vec3> p;
            for (int j = 0; j < na; ++j) {
                const float a = kTau * static_cast<float>(j) / static_cast<float>(na), d = deep(a), y = -52.0f - d * t, in = t < 0.9f ? 1.0f - 0.10f * std::pow(t, 0.7f) + 0.03f * std::sin(t * 17.0f + a * 4.0f + s) + 0.018f * std::sin(t * 41.0f + a * 9.0f) + 0.012f * std::sin(a * 71.0f + t * 5.0f) : lerp(0.90f, 0.62f, (t - 0.9f) / 0.1f);
                p.push_back({A * edge(a) * in * std::cos(a), k ? y : ground(A * edge(a) * std::cos(a), B * edge(a) * std::sin(a)), B * edge(a) * in * std::sin(a)});
            }
            side.push_back(p);
        }
        m.of(Haze, {0.110f, 0.122f, 0.070f}), m.layer = 1, m.sheet(top, true, true);
        m.of(Haze, {0.205f, 0.190f, 0.158f}), m.layer = 2, m.sheet(side, true, false);
        std::vector<std::vector<Vec3>> in = side;             // the hollow behind it, seen through the arches
        for (std::size_t k = 0; k < in.size(); ++k) for (Vec3& p : in[k]) p.x *= 0.80f, p.z *= 0.72f, p.y = std::min(p.y, -120.0f);
        m.ao = 0.45f, m.sheet(in, true, true), m.ao = 1.0f, m.layer = 0;
        // What is built on it: thickest round the high place, thinner toward the edge.
        const int halls = f == 0 ? 520 : f == 1 ? 260 : 70, towers = f == 0 ? 74 : f == 1 ? 40 : 18;
        const Vec3 heart{-0.18f * A, 0, 0};
        for (int k = 0; k < halls; ++k) {
            const float a = r.range(0.0f, kTau), q = std::pow(r.unit(), 0.85f) * 0.88f;
            const Vec3 at{heart.x * (1.0f - q) + A * q * std::cos(a) * 0.95f, 0, B * q * std::sin(a) * 0.95f};
            const float big = 1.0f - 0.55f * q;
            hall(m, at + Vec3{0, ground(at.x, at.z) + 10.0f, 0}, {r.range(16.0f, 52.0f) * big, r.range(14.0f, 62.0f) * big, r.range(11.0f, 24.0f) * big}, std::atan2(at.z, at.x) + (r.chance(0.5f) ? 0.0f : kPi * 0.5f) + r.range(-0.1f, 0.1f), f, r);
        }
        // The great house in the middle, tower upon tower.
        for (int k = 0; k < 5; ++k) { const float w = 210.0f - 38.0f * static_cast<float>(k), y = ground(heart.x, 0) - 40.0f + 88.0f * static_cast<float>(k); m.of(Haze, kWall * (0.9f + 0.04f * static_cast<float>(k))), m.at = move(heart.x, y, 0), m.lathe({{w, -60.0f}, {w * 0.985f, 84.0f}, {w * 1.03f, 88.0f}, {w * 1.03f, 96.0f}, {w * 0.8f, 97.0f}}, 8, 1.0f, 0.8f, true, kPi / 8), m.at = Xf{}; }
        const float base = ground(heart.x, 0);
        spire(m, heart + Vec3{0, base + 360.0f, 0}, 78.0f, 660.0f * (n == 0 ? 1.0f : 0.8f), f, r);
        for (int k = 0; k < 8; ++k) { const float a = kTau * (static_cast<float>(k) + 0.5f) / 8.0f; spire(m, heart + Vec3{165.0f * std::cos(a), base + 150.0f + 60.0f * static_cast<float>(k % 3), 125.0f * std::sin(a)}, 31.0f, r.range(250.0f, 400.0f), f, r); }
        for (int k = 0; k < towers; ++k) {
            const float a = r.range(0.0f, kTau), q = 0.18f + 0.70f * std::pow(r.unit(), 1.1f), big = 1.15f - 0.75f * q;
            const Vec3 at{heart.x * (1.0f - q) + A * q * std::cos(a) * 0.95f, 0, B * q * std::sin(a) * 0.95f};
            spire(m, at + Vec3{0, ground(at.x, at.z), 0}, r.range(16.0f, 34.0f) * big, r.range(170.0f, 420.0f) * big, f, r);
        }
        spire(m, {A * 0.66f, ground(A * 0.66f, 0), -20.0f}, 34.0f, 300.0f, f, r), spire(m, {-A * 0.80f, ground(-A * 0.80f, 0), 40.0f}, 30.0f, 330.0f, f, r);
    });
    o.see = 60000.0f, o.reach[0] = 7500.0f, o.reach[1] = 16000.0f, o.shadow = false;
    return o;
}

}  // namespace

void makeFortress(Library& l) {
    l.fortress = several(l, 2, fortress);
}

void Library::make() {
    // Each file makes a library of its own, side by side; then they are put one after another.
    Library part[6];
    void (*const makers[6])(Library&) = {makeVillage, makeNature, makeShore, makeLife, makeAtlas, makeBeasts};
    const auto t0 = std::chrono::steady_clock::now();
    const auto since = [t0] { return std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(); };
    parallelFor(6, [&](int k) { makers[k](part[k]); mc::logMessage("made: part %d in %.2f s, %.2f million triangles", k, since(), part[k].millions()); });
    *this = Library{};
    // (the numbers of the later ones are moved on by how many there were before)
    const auto shift = [](Library& p, int by) {
        Set* const sets[] = {&p.khata, &p.barn, &p.shed, &p.well, &p.crane, &p.wattle, &p.picket, &p.gate, &p.bench, &p.haystack, &p.woodpile, &p.cart, &p.autocart, &p.laundry, &p.hive, &p.lantern, &p.church, &p.millBody, &p.millSails, &p.greenhouse, &p.smithy, &p.barrel, &p.basket, &p.crate, &p.pumpkin, &p.can, &p.hayroll,
                             &p.lighthouse, &p.pier, &p.rowboat, &p.fisher, &p.nets, &p.stack, &p.pillar, &p.boathouse, &p.ruinArch, &p.ruinWall, &p.ruinTower, &p.stoneWall, &p.bridge, &p.standing, &p.harvester, &p.reel, &p.drone, &p.airship, &p.fortress, &p.spider,
                             &p.oak, &p.birch, &p.poplar, &p.willow, &p.apple, &p.cherry, &p.pine, &p.bush, &p.kalyna, &p.hollyhock, &p.sunflower, &p.boulder, &p.crag, &p.stump, &p.reeds, &p.sheep, &p.wader,
                             &p.whiteChurch, &p.shrine, &p.stoneGate, &p.wagon, &p.oven, &p.outhouse, &p.table, &p.armWell, &p.stall, &p.duck, &p.lilies, &p.signpost, &p.rail, &p.woodBridge, &p.solar, &p.halt, &p.storehouse};
        for (Set* s : sets) if (s->many) s->first += by;
        int* const ones[] = {&p.walkerCane, &p.hoe, &p.rake, &p.sheaf, &p.rod, &p.bucket, &p.hammer, &p.basketHeld, &p.dogBody, &p.dogThigh, &p.dogShin, &p.carrierBody, &p.gullBody, &p.gullArm, &p.gullHand, &p.songBody, &p.songWing, &p.grazerBody, &p.grazerNeck, &p.grazerThigh, &p.grazerShin};
        for (int* k : ones) if (*k >= 0) *k += by;
        if (p.headModel >= 0) p.headModel += by;
        for (int& k : p.prop) if (k >= 0) k += by;
        for (auto* v : {&p.cats, &p.birds}) for (Creature& c : *v) c.model += by;
        for (Creature* c : {&p.ironDog, &p.oxen}) if (c->model >= 0) c->model += by;
        const auto folk = [by](Folk& f) { for (int* k : {&f.body, &f.head, &f.arm, &f.fore, &f.thigh, &f.shin, &f.skirt, &f.whole}) if (*k >= 0) *k += by; };
        for (auto* v : {&p.men, &p.women, &p.hands, &p.plain}) for (Folk& f : *v) folk(f);
        folk(p.walker);
    };
    std::vector<Model> together;
    for (Library& p : part) {
        shift(p, static_cast<int>(together.size()));
        for (Model& m : p.all) together.push_back(std::move(m));
        p.all.clear();
    }
    Library& v = part[0]; const Library &g = part[1], &s = part[2], &a = part[3];
    v.oak = g.oak, v.birch = g.birch, v.poplar = g.poplar, v.willow = g.willow, v.apple = g.apple, v.cherry = g.cherry, v.pine = g.pine, v.bush = g.bush, v.kalyna = g.kalyna, v.hollyhock = g.hollyhock, v.sunflower = g.sunflower, v.boulder = g.boulder, v.crag = g.crag, v.stump = g.stump, v.reeds = g.reeds, v.standing = g.standing;
    v.lighthouse = s.lighthouse, v.pier = s.pier, v.rowboat = s.rowboat, v.fisher = s.fisher, v.nets = s.nets, v.stack = s.stack, v.pillar = s.pillar, v.boathouse = s.boathouse, v.ruinArch = s.ruinArch, v.ruinWall = s.ruinWall, v.ruinTower = s.ruinTower, v.harvester = s.harvester, v.reel = s.reel, v.drone = s.drone, v.airship = s.airship, v.spider = s.spider;
    v.prop = a.prop, v.men = a.men, v.women = a.women, v.hands = a.hands, v.plain = a.plain, v.walker = a.walker, v.ornaments = std::move(a.ornaments), v.head = a.head, v.headModel = a.headModel, v.walkerCane = a.walkerCane, v.hoe = a.hoe, v.rake = a.rake, v.sheaf = a.sheaf, v.rod = a.rod, v.bucket = a.bucket, v.hammer = a.hammer, v.basketHeld = a.basketHeld;
    v.dogBody = a.dogBody, v.dogThigh = a.dogThigh, v.dogShin = a.dogShin, v.carrierBody = a.carrierBody, v.sheep = a.sheep, v.wader = a.wader, v.gullBody = a.gullBody, v.gullArm = a.gullArm, v.gullHand = a.gullHand, v.songBody = a.songBody, v.songWing = a.songWing, v.grazerBody = a.grazerBody, v.grazerNeck = a.grazerNeck, v.grazerThigh = a.grazerThigh, v.grazerShin = a.grazerShin;
    const Library& t = part[4];
    v.whiteChurch = t.whiteChurch, v.shrine = t.shrine, v.stoneGate = t.stoneGate, v.wagon = t.wagon, v.oven = t.oven, v.outhouse = t.outhouse, v.table = t.table, v.armWell = t.armWell, v.stall = t.stall, v.duck = t.duck, v.lilies = t.lilies, v.signpost = t.signpost, v.rail = t.rail, v.woodBridge = t.woodBridge, v.solar = t.solar, v.halt = t.halt, v.storehouse = t.storehouse;
    v.cats = part[5].cats, v.birds = part[5].birds, v.ironDog = part[5].ironDog, v.oxen = part[5].oxen;
    v.all = std::move(together);
    v.fortress = several(v, 2, lany::fortress);
    *this = std::move(part[0]);
    for (Model& m : all) {
        m.low = 1e9f, m.high = -1e9f, m.radius = 0.0f;
        for (const Vertex& q : m.lod[0].v) m.low = std::min(m.low, q.at.y), m.high = std::max(m.high, q.at.y), m.radius = std::max(m.radius, length(q.at));
    }
}
double Library::millions() const { double n = 0; for (const Model& m : all) for (const Mesh& q : m.lod) n += static_cast<double>(q.i.size()) / 3e6; return n; }

}  // namespace lany
