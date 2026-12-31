// What grows, and stones.
#include <thread>

#include "world/library.hpp"

using namespace mc;

namespace lany {
namespace {

float lump(Vec3 d, float seed, float f) {   // slow bumps over a ball
    return std::sin(d.x * f + seed) * std::sin(d.y * f * 1.13f + seed * 1.7f) * std::cos(d.z * f * 0.91f + seed * 0.6f);
}

struct Kin {                       // how one kind of tree grows
    float tall, trunk;             // metres; the trunk's half width at the foot
    float bare, wide;              // how much of the trunk has no branches; the crown's half width by the tree's height
    int shape;                     // 0 broad, 1 a column, 2 a pine's flat clouds, 3 hanging, 4 light and oval
    int buds, sprays;              // how many places in the crown want a branch; sprays of leaves at each end
    float card, droop;             // half a spray's length; how the ends hang
    int leaf; Vec3 green, bark;
    int fruit; Vec3 fruitTint;
};

// A crown is a heap of clouds of leaves, and the branches are those that reach them: every place in the crown that wants one draws the nearest branch its way,
// until it is there (after A. Runions and others, "space colonization"). What a branch carries makes its thickness.
Model tree(const Kin& k, std::uint64_t seed) {
    Model m;
    Rng r(seed);
    const float tall = k.tall * r.range(0.90f, 1.12f), wide = k.wide * tall * r.range(0.92f, 1.10f), low = k.bare * tall, half = 0.5f * (tall - low);
    struct Cloud { Vec3 at, half; };
    std::vector<Cloud> clouds;
    float turn = r.range(0.0f, kTau);
    const auto round_ = [&] { turn += 2.39996f + r.range(-0.35f, 0.35f); return Vec3{std::cos(turn), 0, std::sin(turn)}; };
    if (k.shape == 1) for (int q = 0; q < 9; ++q) { const float t = (static_cast<float>(q) + 0.5f) / 9.0f, w = wide * (0.55f + 0.75f * std::sin(kPi * std::pow(t, 0.62f)) * (1.0f - 0.45f * t)); clouds.push_back({round_() * (w * 0.28f) + Vec3{0, low + t * (tall - low) * 0.95f, 0}, {w * 0.85f, tall * 0.085f, w * 0.85f}}); }
    else if (k.shape == 2) for (int q = 0; q < 10; ++q) { const float t = static_cast<float>(q) / 9.0f, w = wide * (0.62f - 0.20f * t); clouds.push_back({round_() * (q == 9 ? 0.0f : wide * r.range(0.50f, 0.85f) * (1.0f - 0.45f * t)) + Vec3{0, low + (0.05f + 0.86f * t) * (tall - low), 0}, {w, w * 0.42f, w}}); }
    else if (k.shape == 4) for (int q = 0; q < 11; ++q) { const float t = (static_cast<float>(q) + 0.3f) / 11.0f, w = wide * (0.50f + 0.55f * std::sin(kPi * std::pow(t, 0.75f))); clouds.push_back({round_() * (w * 0.62f * (1.0f - 0.6f * t)) + Vec3{0, low + t * (tall - low) * 0.92f, 0}, {w * 0.68f, w * 0.60f, w * 0.68f}}); }
    else {
        clouds.push_back({{r.range(-0.1f, 0.1f) * wide, tall - half * 0.52f, r.range(-0.1f, 0.1f) * wide}, {wide * 0.56f, half * 0.50f, wide * 0.56f}});
        clouds.push_back({{0, low + half * 0.95f, 0}, {wide * 0.55f, half * 0.55f, wide * 0.55f}});
        for (int q = 0; q < 11; ++q) { const float t = (static_cast<float>(q) + r.unit()) / 11.0f, ring = std::sqrt(std::max(1.0f - std::pow(1.75f * t - 0.72f, 2.0f), 0.1f)), s = r.range(0.34f, 0.50f); clouds.push_back({round_() * (wide * 0.66f * ring) + Vec3{0, low + half * (0.30f + 1.32f * t), 0}, {wide * s, half * s * 0.86f, wide * s}}); }
    }
    const auto in = [&](Vec3 p, const Cloud& c) { const Vec3 d = p - c.at; return length(Vec3{d.x / c.half.x, d.y / c.half.y, d.z / c.half.z}); };

    struct Node { Vec3 at, way; int from; float load = 0.0f; int ends = 0, best = -1; };
    std::vector<Node> n;
    const float step = std::max(tall * (k.shape == 1 ? 0.0125f : 0.024f), 0.10f);      // (a column's branches are short)
    {   // the trunk, as far as it goes alone
        const float up = tall * (k.shape == 1 ? 0.84f : k.shape == 2 ? 0.90f : k.shape == 4 ? 0.86f : k.bare + 0.16f);
        Vec3 p{0, -0.3f, 0}, d{r.range(-0.07f, 0.07f), 1, r.range(-0.07f, 0.07f)};
        const float loose = k.shape == 1 || k.shape == 2 ? 0.05f : 0.14f;
        while (p.y < up) { n.push_back({p, normalize(d), static_cast<int>(n.size()) - 1}); d = normalize(normalize(d) + Vec3{r.range(-loose, loose), 0.10f, r.range(-loose, loose)}); p = p + d * step; }
    }
    struct Bud { Vec3 at; int near_ = 0; float d = 1e9f; bool there = false; };
    std::vector<Bud> buds;
    for (int q = 0; q < k.buds; ++q) {
        const Cloud& c = clouds[static_cast<std::size_t>(r.unit() * 0.9999f * static_cast<float>(clouds.size()))];
        const Vec3 d = normalize(Vec3{r.signedUnit(), r.signedUnit(), r.signedUnit()} + Vec3{0, 0.12f, 0});
        const float f = std::pow(r.unit(), 0.40f);
        Bud b{c.at + Vec3{d.x * c.half.x, d.y * c.half.y, d.z * c.half.z} * f};
        for (std::size_t s = 0; s < n.size(); ++s) if (n[s].at.y > low * 0.86f) if (const float e = length(n[s].at - b.at) + 0.35f * std::max(n[s].at.y - b.at.y, 0.0f); e < b.d) b.d = e, b.near_ = static_cast<int>(s);
        buds.push_back(b);
    }
    const float kill = step * 1.35f;
    std::vector<Vec3> pull;
    std::vector<int> many;
    for (int round = 0; round < 90 && n.size() < 4200; ++round) {
        pull.assign(n.size(), Vec3{0, 0, 0}), many.assign(n.size(), 0);
        bool any = false;
        for (const Bud& b : buds) if (!b.there) pull[static_cast<std::size_t>(b.near_)] += normalize(b.at - n[static_cast<std::size_t>(b.near_)].at), ++many[static_cast<std::size_t>(b.near_)], any = true;
        if (!any) break;
        const std::size_t was = n.size();
        for (std::size_t s = 0; s < was; ++s) if (many[s]) {
            const Vec3 d = normalize(normalize(pull[s]) + n[s].way * 0.55f + Vec3{r.range(-0.22f, 0.22f), r.range(-0.12f, 0.20f), r.range(-0.22f, 0.22f)});
            n.push_back({n[s].at + d * step, d, static_cast<int>(s)});
        }
        for (Bud& b : buds) if (!b.there) {
            for (std::size_t s = was; s < n.size(); ++s) if (const float e = length(n[s].at - b.at); e < b.d) b.d = e, b.near_ = static_cast<int>(s);
            if (b.d < kill) b.there = true;
        }
    }
    // what each carries, from the ends down; and its thickest child goes on as itself
    for (std::size_t s = n.size(); s-- > 0;) {
        if (n[s].load == 0.0f) n[s].load = 1.0f, n[s].ends = 1;
        if (n[s].from >= 0) { Node& f = n[static_cast<std::size_t>(n[s].from)]; f.load += n[s].load + 0.02f, f.ends += n[s].ends; if (f.best < 0 || n[static_cast<std::size_t>(f.best)].load < n[s].load) f.best = static_cast<int>(s); }
    }
    const float all = n[0].load;
    const auto thick = [&](const Node& q) { return std::max(k.trunk * std::pow(q.load / all, 0.44f), 0.0065f); };
    struct Limb { std::vector<Vec3> p; std::vector<float> w, bend; float most; };
    std::vector<Limb> limbs;
    for (std::size_t s = 0; s < n.size(); ++s) {
        if (n[s].from >= 0 && n[static_cast<std::size_t>(n[s].from)].best == static_cast<int>(s)) continue;
        Limb l;
        const auto bend = [&](float w) { return clampf(0.42f - 2.6f * w, 0.0f, 0.42f); };
        const float w0 = thick(n[s]);
        if (n[s].from >= 0) { const Node& f = n[static_cast<std::size_t>(n[s].from)]; l.p.push_back(f.at), l.w.push_back(std::min(w0 * 1.25f, thick(f) * 0.9f)), l.bend.push_back(bend(thick(f))); }
        for (int q = static_cast<int>(s); q >= 0; q = n[static_cast<std::size_t>(q)].best) { const Node& e = n[static_cast<std::size_t>(q)]; const float w = thick(e); l.p.push_back(e.at), l.w.push_back(w * (s == 0 && e.at.y < 0.05f ? 1.6f : s == 0 && e.at.y < 0.5f ? 1.18f : 1.0f)), l.bend.push_back(e.at.y < 1.5f ? 0.0f : bend(w)); }
        if (l.p.size() < 2) continue;
        l.most = s == 0 ? 9.0f : w0;
        limbs.push_back(std::move(l));
    }
    // sprays of leaves on whatever is thin
    struct Card { Vec3 at, right, up, n; float ao; };
    std::vector<Card> cards;
    std::vector<Vec3> fruits;
    const Vec3 mid{0, low + half, 0};
    for (const Node& q : n) {
        if (q.ends > 3 || q.at.y < low * 0.9f || q.from < 0) continue;
        const int here = q.ends == 1 ? k.sprays : q.ends == 2 ? (k.sprays + 1) / 2 : 1;
        const Cloud* c = &clouds[0]; float d = 1e9f;
        for (const Cloud& e : clouds) if (const float f = in(q.at, e); f < d) d = f, c = &e;
        for (int g = 0; g < here; ++g) {
            const Vec3 any = Vec3{r.signedUnit(), r.signedUnit(), r.signedUnit()};
            const Vec3 out = normalize(q.at - c->at + any * 0.05f);
            Vec3 up = normalize(q.way * 0.65f + out * 0.45f + any * 0.85f + Vec3{0, -k.droop, 0});
            const float size = k.card * r.range(0.72f, 1.22f);
            if (k.shape == 3) up = normalize(Vec3{any.x * 0.10f, 1.0f, any.z * 0.10f});
            const Vec3 side = normalize(cross(up, normalize(Vec3{r.signedUnit(), r.signedUnit(), r.signedUnit()} + Vec3{0.01f, 0, 0})));
            const float tallCard = k.shape == 3 ? size * r.range(1.3f, 2.1f) : size;
            const Vec3 at_ = k.shape == 3 ? q.at - up * (tallCard * 0.94f) + Vec3{any.x, 0.2f, any.z} * 0.15f : q.at + up * (size * 0.90f);
            const Vec3 e = at_ - c->at, u = at_ - mid;
            const float deep = std::min(in(at_, *c), 1.15f), whole = std::min(length(Vec3{u.x / wide, u.y / half, u.z / wide}), 1.0f), under = saturate(0.5f + 0.5f * e.y / c->half.y);
            Vec3 nn = normalize(normalize(Vec3{e.x / c->half.x, e.y / c->half.y + 0.25f, e.z / c->half.z}) + normalize(Vec3{u.x / wide, u.y / half + 0.2f, u.z / wide}) * 0.6f + any * 0.22f);
            cards.push_back({at_, side * (k.shape == 3 ? size * 0.62f : size * 0.92f), up * tallCard, nn, clampf(lerp(0.52f, 1.0f, deep * deep) * lerp(0.70f, 1.0f, whole) * lerp(0.74f, 1.0f, under), 0.30f, 1.0f)});
            if (k.fruit && deep > 0.6f && r.chance(0.22f)) fruits.push_back(at_ + Vec3{any.x * 0.12f, -size * 0.35f, any.z * 0.12f});
        }
    }
    for (std::size_t c = cards.size(); c > 1; --c) std::swap(cards[c - 1], cards[static_cast<std::size_t>(r.unit() * 0.9999f * static_cast<float>(c))]);      // (whatever part of them is shown is spread over the whole crown)
    for (int l = 0; l < 4; ++l) {
        Mesh& o = m.lod[l];
        o.of(Bark, k.bark);
        for (const Limb& b : limbs) {
            if (b.most < (l == 0 ? 0.0f : l == 1 ? std::max(k.trunk * 0.20f, 0.030f) : k.trunk * (l == 2 ? 0.60f : 0.75f))) continue;
            o.ao = b.most > 8.0f ? 0.92f : 0.70f;
            const int sides = b.most > 8.0f ? (l == 0 ? 14 : l == 1 ? 7 : 3) : l == 0 ? (b.most > 0.05f ? 8 : b.most > 0.018f ? 5 : 3) : 3;
            const std::size_t skip = l == 0 ? (b.most > 0.018f ? 1 : 2) : l == 1 ? 3 : l == 2 ? 9 : 24;
            std::vector<Vec3> p; std::vector<float> w, e;
            for (std::size_t q = 0; q < b.p.size(); ++q) if (q % skip == 0 || q + 1 == b.p.size() || (q == 1 && b.most > 8.0f)) p.push_back(b.p[q]), w.push_back(b.w[q]), e.push_back(b.bend[q]);
            if (p.size() > 1) o.tube(p, w, sides, false, 1.0f, &e);
        }
        const std::size_t want = l == 0 ? cards.size() : std::min(cards.size(), l == 1 ? std::max<std::size_t>(cards.size() * 10 / 36, 60) : l == 2 ? std::max<std::size_t>(cards.size() / 17, 30) : std::max<std::size_t>(cards.size() / 55, 11));
        const float big = l == 0 ? 1.0f : std::sqrt(static_cast<float>(cards.size()) / static_cast<float>(want)) * (l == 1 ? 1.0f : l == 2 ? 0.90f : 0.80f);
        o.of(Leaf, k.green), o.layer = k.leaf;
        Rng tone(seed ^ 99);
        for (std::size_t c = 0; c < want; ++c) {
            const Card& a = cards[c];
            const float old = tone.unit();
            o.tint = Vec3{k.green.x * (0.80f + 0.46f * old), k.green.y * (0.88f + 0.24f * old), k.green.z * (1.08f - 0.25f * old)} * tone.range(0.86f, 1.14f);
            const float s0 = 0.30f, s1 = k.shape == 3 ? 0.95f : 0.62f;
            if (k.shape == 3) o.card(a.at, a.right * big, a.up, a.n, a.ao, s1, s0); else o.card(a.at, a.right * big, a.up * big, a.n, a.ao, s0, s1);
        }
        if (l < 2 && k.fruit) {
            o.of(Plain, k.fruitTint), o.sway = 0.45f;
            for (std::size_t c = 0; c < fruits.size(); c += l ? 3 : 1) o.blob(fruits[c], Vec3{1, 1, 1} * (k.fruit == 1 ? 0.017f : 0.036f) * (l ? 1.6f : 1.0f), l ? 3 : 5, l ? 4 : 8);
            o.sway = 0.0f;
        }
    }
    m.solids.push_back({{0, 1.5f, 0}, {k.trunk * 1.1f, 2.0f, k.trunk * 1.1f}, 0.0f, true});
    m.see = 3400.0f, m.reach[0] = 13.0f + 0.9f * tall, m.reach[1] = 52.0f + 3.2f * tall, m.leafy = true;
    return m;
}

Model bushOf(int leaf, Vec3 green, float size, int cards, std::uint64_t seed, Vec3 berries, bool has) {
    Model m;
    Rng r(seed);
    // many stems from one foot, each forked, each fork with its sprays
    struct Card { Vec3 at, right, up, n; float ao; };
    struct Stem { Vec3 a, b, c; float w; };
    std::vector<Card> c;
    std::vector<Stem> stems;
    const int shoots = 9 + cards / 14;
    for (int k = 0; k < shoots; ++k) {
        const float a = static_cast<float>(k) * 2.39996f + r.range(-0.4f, 0.4f), lean = std::pow((static_cast<float>(k) + 0.6f) / static_cast<float>(shoots), 0.7f) * 1.15f, l = size * r.range(0.78f, 1.12f) * (1.0f - 0.18f * lean);
        const Vec3 d{std::cos(a) * std::sin(lean), std::cos(lean), std::sin(a) * std::sin(lean)}, foot{d.x * 0.12f * size, -0.08f, d.z * 0.12f * size}, knee = foot + normalize(d + Vec3{0, 0.55f, 0}) * (l * 0.5f), tip = knee + normalize(d + Vec3{0, 0.05f, 0}) * (l * 0.5f);
        stems.push_back({foot, knee, tip, 0.011f + 0.006f * size});
        for (int f = 0; f < 5; ++f) {
            const float t = 0.30f + 0.70f * static_cast<float>(f) / 4.0f;
            const Vec3 s = t < 0.5f ? lerp(foot, knee, t * 2.0f) : lerp(knee, tip, t * 2.0f - 1.0f), any{r.signedUnit(), r.signedUnit(), r.signedUnit()}, w = normalize(d + any * 0.9f + Vec3{0, 0.25f, 0});
            const float off = size * r.range(0.10f, 0.26f);
            const Vec3 e = s + w * off;
            if (f < 4) stems.push_back({s, lerp(s, e, 0.5f) + Vec3{0, 0.02f, 0}, e, 0.006f});
            for (int g = 0; g < 4; ++g) {
                const Vec3 o{r.signedUnit(), r.signedUnit(), r.signedUnit()}, up = normalize(w * 0.8f + o * 0.75f + Vec3{0, 0.12f, 0}), side = normalize(cross(up, normalize(Vec3{r.signedUnit(), r.signedUnit(), r.signedUnit()} + Vec3{0.01f, 0, 0})));
                const float z = (0.17f + 0.125f * size) * r.range(0.8f, 1.25f);
                const Vec3 p = e + up * (z * 0.8f), u{p.x / size, (p.y - 0.35f * size) / size, p.z / size};
                const float out = std::min(length(u) * 1.15f, 1.0f);
                c.push_back({p, side * z * 0.95f, up * z, normalize(normalize(u + Vec3{0, 0.25f, 0}) + o * 0.30f), clampf(lerp(0.45f, 1.0f, out * out) * lerp(0.62f, 1.0f, saturate(p.y / size)), 0.26f, 1.0f)});
            }
        }
    }
    for (std::size_t k = c.size(); k > 1; --k) std::swap(c[k - 1], c[static_cast<std::size_t>(r.unit() * 0.9999f * static_cast<float>(k))]);
    for (int l = 0; l < 4; ++l) {
        Mesh& o = m.lod[l];
        if (l < 2) { o.of(Bark, {0.12f, 0.09f, 0.06f}), o.ao = 0.6f; for (std::size_t k = 0; k < stems.size(); ++k) if (l == 0 || stems[k].w > 0.01f) { const std::vector<float> b{0.0f, 0.15f, 0.3f}; o.tube({stems[k].a, stems[k].b, stems[k].c}, {stems[k].w, stems[k].w * 0.75f, stems[k].w * 0.4f}, l ? 3 : 5, false, 1.0f, &b); } o.ao = 1.0f; }
        const std::size_t want = l == 0 ? c.size() : l == 1 ? c.size() * 2 / 5 : l == 2 ? std::max<std::size_t>(c.size() / 9, 9) : std::max<std::size_t>(c.size() / 26, 4);
        const float big = l == 0 ? 1.0f : l == 1 ? 1.45f : l == 2 ? 2.25f : 3.3f;
        o.of(Leaf, green), o.layer = leaf;
        for (std::size_t k = 0; k < want; ++k) {
            const Card& a = c[k];
            const float old = r.unit();
            o.tint = Vec3{green.x * (0.80f + 0.46f * old), green.y * (0.88f + 0.24f * old), green.z} * r.range(0.86f, 1.14f);
            o.card(a.at, a.right * big, a.up * big, a.n, a.ao, 0.22f, 0.48f);
        }
        if (has && l < 2) { o.of(Plain, berries), o.sway = 0.35f; for (std::size_t k = 0; k < c.size(); k += 4) if (c[k].ao > 0.5f) { const Vec3 q = c[k].at + Vec3{0, -0.05f, 0}; for (int b = 0; b < (l ? 1 : 11); ++b) o.blob(q + Vec3{r.signedUnit(), r.signedUnit() * 0.4f, r.signedUnit()} * 0.045f, Vec3{1, 1, 1} * (l ? 0.042f : 0.0065f), 3, 5); } o.sway = 0.0f; }
    }
    m.see = 900.0f, m.reach[0] = 17.0f, m.reach[1] = 55.0f, m.solids.clear(), m.leafy = true;
    return m;
}

Model stone(Vec3 size, std::uint64_t seed, int fine, float rough, Vec3 tint, float see) {
    Model m;
    Rng r(seed);
    const float s = r.range(0.0f, 50.0f), a = r.range(0.8f, 1.2f), b = r.range(0.8f, 1.2f);
    std::vector<std::pair<Vec3, float>> cuts;   // split along flat faces
    for (int k = 0; k < 9; ++k) cuts.push_back({normalize(Vec3{r.signedUnit(), r.signedUnit() * 0.8f, r.signedUnit()}), r.range(0.62f, 0.92f)});
    const auto bump = [=](Vec3 d) {
        float g = 1.0f + rough * (0.5f * lump(d, s, 2.3f) + 0.25f * lump(d, s * 1.3f, 5.1f) + 0.10f * lump(d, s * 0.7f, 11.0f));
        for (const auto& c : cuts) if (const float q = dot(d, c.first); q > 0.05f) g = std::min(g, c.second / q);
        return g;
    };
    for (int l = 0; l < 3; ++l) m.lod[l].of(Rock, tint).blob({0, size.y * 0.32f, 0}, {size.x * a, size.y, size.z * b}, std::max(fine >> l, 5), std::max((fine * 3 / 2) >> l, 7), bump);
    m.solids.push_back({{0, size.y * 0.32f, 0}, {size.x * 0.80f * a, size.y * 0.88f, size.z * 0.80f * b}, 0.0f, size.x < 1.2f});
    m.see = see, m.reach[0] = see * 0.08f, m.reach[1] = see * 0.3f;
    return m;
}

}  // namespace

void makeNature(Library& l) {
    const Vec3 bark{0.115f, 0.088f, 0.064f};
    const Kin oak{13.5f, 0.42f, 0.20f, 0.46f, 0, 560, 4, 0.50f, 0.02f, LOak, {0.074f, 0.106f, 0.028f}, bark, 0, {}};
    const Kin birch{13.5f, 0.15f, 0.20f, 0.20f, 4, 620, 5, 0.33f, 0.55f, LBirch, {0.112f, 0.142f, 0.038f}, {0.52f, 0.49f, 0.43f}, 0, {}};
    const Kin poplar{21.0f, 0.27f, 0.05f, 0.094f, 1, 900, 3, 0.60f, -0.90f, LBirch, {0.066f, 0.100f, 0.029f}, {0.16f, 0.14f, 0.11f}, 0, {}};
    const Kin willow{10.5f, 0.42f, 0.22f, 0.44f, 3, 380, 4, 0.72f, 0.0f, LWillow, {0.112f, 0.138f, 0.052f}, bark, 0, {}};
    const Kin apple{4.8f, 0.13f, 0.24f, 0.50f, 0, 330, 4, 0.25f, 0.05f, LApple, {0.084f, 0.118f, 0.034f}, {0.14f, 0.115f, 0.09f}, 2, {0.42f, 0.060f, 0.028f}};
    const Kin cherry{5.8f, 0.13f, 0.26f, 0.40f, 0, 330, 4, 0.27f, 0.02f, LApple, {0.070f, 0.104f, 0.032f}, {0.12f, 0.075f, 0.055f}, 1, {0.30f, 0.018f, 0.018f}};
    const Kin pine{19.0f, 0.27f, 0.46f, 0.20f, 2, 480, 4, 0.40f, -0.30f, LPine, {0.042f, 0.070f, 0.032f}, {0.20f, 0.115f, 0.068f}, 0, {}};
    const auto grove = [&](const Kin& k, int many, std::uint64_t s) {
        std::vector<Model> made(static_cast<std::size_t>(many));
        std::vector<std::thread> t;
        for (int n = 0; n < many; ++n) t.emplace_back([&, n] { made[static_cast<std::size_t>(n)] = tree(k, mix64(s * 131u + static_cast<std::uint64_t>(n))); });
        for (auto& x : t) x.join();
        return several(l, many, [&](int n) { return std::move(made[static_cast<std::size_t>(n)]); });
    };
    l.oak = grove(oak, 4, 1), l.birch = grove(birch, 3, 2), l.poplar = grove(poplar, 3, 3), l.willow = grove(willow, 3, 4), l.apple = grove(apple, 3, 5), l.cherry = grove(cherry, 2, 6), l.pine = grove(pine, 3, 7);
    l.bush = several(l, 4, [](int n) { return bushOf(n % 2 ? LOak : LBirch, n % 2 ? Vec3{0.075f, 0.105f, 0.032f} : Vec3{0.105f, 0.128f, 0.042f}, 0.85f + 0.25f * static_cast<float>(n), 60 + n * 22, 700u + static_cast<unsigned>(n), {}, false); });
    l.kalyna = several(l, 2, [](int n) { return bushOf(LOak, {0.085f, 0.112f, 0.034f}, 1.3f + 0.3f * static_cast<float>(n), 95, 760u + static_cast<unsigned>(n), {0.46f, 0.024f, 0.018f}, true); });
    l.hollyhock = several(l, 4, [](int n) {
        Model m;
        Rng r(800u + static_cast<unsigned>(n));
        const Vec3 petals[4] = {{0.42f, 0.055f, 0.085f}, {0.58f, 0.30f, 0.30f}, {0.24f, 0.022f, 0.042f}, {0.62f, 0.56f, 0.46f}};
        for (int q = 0; q < 2; ++q) {
            Mesh& o = m.lod[q];
            r.reseed(800u + static_cast<unsigned>(n));
            for (int s = 0; s < 5; ++s) {
                const Vec3 f{r.range(-0.4f, 0.4f), 0, r.range(-0.4f, 0.4f)};
                const float tall = r.range(1.5f, 2.3f);
                const Vec3 t = f + Vec3{r.range(-0.12f, 0.12f), tall, r.range(-0.12f, 0.12f)};
                o.of(Plain, {0.10f, 0.14f, 0.045f}), o.sway = 0.2f, o.rod(f, t, 0.014f, 4, false);
                o.of(Leaf, {0.090f, 0.130f, 0.040f}), o.layer = LNettle;
                for (int k = 0; k < (q ? 3 : 7); ++k) { const float a = r.range(0.0f, kTau), h = r.range(0.05f, 0.5f); const Vec3 d{std::cos(a), 0.15f, std::sin(a)}; o.card(lerp(f, t, h) + d * 0.16f, cross(normalize(d), {0, 1, 0}) * 0.17f, normalize(d + Vec3{0, 0.8f, 0}) * 0.17f, {0, 1, 0}, 0.8f, 0.1f, 0.2f); }
                o.of(Leaf, petals[(n + s) % 4]), o.layer = LHolly;
                for (int k = 0; k < (q ? 5 : 11); ++k) { const float a = static_cast<float>(k) * 2.4f, h = 0.40f + 0.58f * static_cast<float>(k) / (q ? 5.0f : 11.0f), z = (1.15f - 0.55f * h) * 0.075f * (q ? 1.5f : 1.0f); const Vec3 d = normalize(Vec3{std::cos(a), 0.25f, std::sin(a)}), x = normalize(cross(d, {0, 1, 0})); o.card(lerp(f, t, h) + d * 0.05f, x * z, cross(x, d) * z, d, 1.0f, 0.2f, 0.25f); }
            }
        }
        m.see = 160.0f, m.reach[0] = 22.0f, m.reach[1] = 400.0f, m.shadow = true;
        return m;
    });
    l.sunflower = several(l, 5, [](int n) {
        Model m;
        for (int q = 0; q < 3; ++q) {
            Mesh& o = m.lod[q];
            Rng r(850u + static_cast<unsigned>(n));
            const float tall = r.range(1.45f, 1.95f);
            const Vec3 t{r.range(-0.07f, 0.07f), tall, r.range(-0.07f, 0.07f)};
            if (q < 2) o.of(Plain, {0.115f, 0.150f, 0.050f}), o.sway = 0.25f, o.tube({{0, 0, 0}, t * 0.55f, t}, {0.017f, 0.015f, 0.011f}, q ? 3 : 5, false);
            o.of(Leaf, {0.082f, 0.122f, 0.034f}), o.layer = LSunflower;
            const int leaves = q == 0 ? 8 : q == 1 ? 5 : 2;
            for (int k = 0; k < leaves; ++k) {
                const float a = static_cast<float>(k) * 2.4f + static_cast<float>(n), h = 0.22f + 0.60f * static_cast<float>(k) / static_cast<float>(leaves), z = (q == 2 ? 0.30f : 0.19f) * (1.2f - 0.4f * h);
                const Vec3 d = normalize(Vec3{std::cos(a), 0.0f, std::sin(a)}), x = cross(d, {0, 1, 0});
                o.card(t * h + d * (z * 0.95f), x * z, normalize(d + Vec3{0, 0.15f, 0}) * z, normalize(Vec3{d.x * 0.3f, 1.0f, d.z * 0.3f}), 0.45f + 0.5f * h, 0.15f, 0.3f);
            }
            // The head looks to the east (they face where the sun came up), and a little down.
            const Vec3 look = normalize(Vec3{0.85f + r.range(-0.2f, 0.2f), 0.18f, r.range(-0.35f, 0.35f)}), x = normalize(cross(look, {0, 1, 0})), y = cross(x, look);
            const float z = r.range(0.135f, 0.185f) * (q == 2 ? 1.25f : 1.0f);
            o.of(Leaf, {1.0f, 1.0f, 1.0f}), o.layer = LSunHead;
            o.card(t + look * 0.05f, x * z, y * z, normalize(look + Vec3{0, 0.4f, 0}), 1.0f, 0.3f, 0.3f);
            if (q == 0) o.of(Plain, {0.105f, 0.135f, 0.045f}), o.sway = 0.3f, o.blob(t + look * 0.015f, {z * 0.5f, z * 0.5f, z * 0.5f}, 4, 7);
        }
        m.see = 330.0f, m.reach[0] = 14.0f, m.reach[1] = 55.0f;
        return m;
    });
    l.reeds = several(l, 3, [](int n) {
        Model m;
        for (int q = 0; q < 2; ++q) {
            Rng r(870u + static_cast<unsigned>(n));
            Mesh& o = m.lod[q];
            o.of(Leaf, {0.155f, 0.165f, 0.070f}), o.layer = LReed;
            for (int k = 0; k < (q ? 5 : 13); ++k) { const float a = r.range(0.0f, kPi), z = r.range(0.75f, 1.15f), w = (q ? 0.8f : 0.5f); o.card({r.range(-0.7f, 0.7f), z - 0.15f, r.range(-0.7f, 0.7f)}, Vec3{std::cos(a), 0, std::sin(a)} * w, {0, z, 0}, {0, 1, 0}, 0.9f, 0.0f, 0.55f); }
        }
        m.see = 420.0f, m.reach[0] = 40.0f, m.reach[1] = 999.0f;
        return m;
    });
    l.boulder = several(l, 6, [](int n) { const float s = 0.35f + 0.22f * static_cast<float>(n); return stone({s * 1.25f, s * 0.8f, s}, 900u + static_cast<unsigned>(n), 18, 0.42f, {0.205f, 0.190f, 0.160f}, 260.0f + 160.0f * static_cast<float>(n)); });
    l.crag = several(l, 4, [](int n) { const float s = 3.2f + 1.4f * static_cast<float>(n); return stone({s * 1.1f, s * 1.25f, s * 0.9f}, 930u + static_cast<unsigned>(n), 30, 0.55f, {0.215f, 0.195f, 0.158f}, 2600.0f); });
    l.standing = several(l, 2, [](int n) { return stone({1.35f, 2.7f + 0.8f * static_cast<float>(n), 1.05f}, 950u + static_cast<unsigned>(n), 32, 0.32f, {0.190f, 0.180f, 0.158f}, 1200.0f); });
    l.stump = several(l, 2, [](int n) {
        Model m;
        m.lod[0].of(Bark, {0.13f, 0.10f, 0.07f}).tube({{0, -0.1f, 0}, {0, 0.12f, 0}, {0.02f, 0.45f, 0}}, {0.36f, 0.27f, 0.24f}, 11);
        if (n) m.lod[0].tube({{-1.6f, 0.2f, 0.7f}, {1.8f, 0.24f, 1.0f}}, {0.22f, 0.18f}, 10);
        m.see = 180.0f, m.reach[0] = m.reach[1] = 999.0f, m.solids.push_back({{0, 0.2f, 0}, {0.27f, 0.25f, 0.27f}, 0, true});
        return m;
    });
}

}  // namespace lany
