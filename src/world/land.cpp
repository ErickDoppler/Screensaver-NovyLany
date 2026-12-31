#include "world/land.hpp"

#include <algorithm>
#include <array>
#include <cmath>

#include "core/rng.hpp"

using namespace mc;

namespace lany {
namespace {

float corner(std::int64_t x, std::int64_t z, std::uint64_t seed, float fx, float fz) {
    std::uint64_t h = (static_cast<std::uint64_t>(x) * 0x9E3779B97F4A7C15ull) ^ (static_cast<std::uint64_t>(z) * 0xC2B2AE3D27D4EB4Full) ^ seed;
    h ^= h >> 32, h *= 0xD6E8FEB86659FD93ull, h ^= h >> 32;
    static const auto kWays = [] {
        std::array<std::pair<float, float>, 64> w;
        for (int k = 0; k < 64; ++k) w[static_cast<std::size_t>(k)] = {std::cos(kTau * static_cast<float>(k) / 64.0f), std::sin(kTau * static_cast<float>(k) / 64.0f)};
        return w;
    }();
    const auto& g = kWays[h & 63];
    return g.first * fx + g.second * fz;
}
double pull(double from, double to, double t) { return from + (to - from) * t; }
float smin(float a, float b, float k) {
    const float h = std::max(k - std::abs(a - b), 0.0f) / k;
    return std::min(a, b) - h * h * k * 0.25f;
}
constexpr double kApart = 3100.0, kReach = 2600.0;      // the net the rivers hang on
constexpr double kAlong = 275.0;      // how far from a road the fields may lie that run down to it

const char* const kFirst[] = {"Stara", "Nova", "Velyka", "Mala", "Vysoka", "Zelena", "Chervona", "Bila", "Tykha", "Verkhnia", "Nyzhnia", "Kamiana"};
const char* const kLast[] = {"Balka", "Hreblia", "Dolyna", "Krynytsia", "Luka", "Hora", "Mohyla", "Hrusha", "Rosa", "Voda", "Kosa", "Dibrova", "Pasika", "Slobidka", "Verba", "Polyana"};

}  // namespace

float landNoise(double x, double z, std::uint64_t seed) {
    const double gx = std::floor(x), gz = std::floor(z);
    const auto ix = static_cast<std::int64_t>(gx), iz = static_cast<std::int64_t>(gz);
    const float fx = static_cast<float>(x - gx), fz = static_cast<float>(z - gz);
    const float u = fx * fx * fx * (fx * (fx * 6.0f - 15.0f) + 10.0f), v = fz * fz * fz * (fz * (fz * 6.0f - 15.0f) + 10.0f);
    const float a = corner(ix, iz, seed, fx, fz), b = corner(ix + 1, iz, seed, fx - 1.0f, fz), c = corner(ix, iz + 1, seed, fx, fz - 1.0f), d = corner(ix + 1, iz + 1, seed, fx - 1.0f, fz - 1.0f);
    return 1.45f * lerp(lerp(a, b, u), lerp(c, d, u), v);
}
float landFbm(double x, double z, std::uint64_t seed, int octaves) {
    float s = 0.0f, a = 0.5f, all = 0.0f;
    for (int k = 0; k < octaves; ++k) {
        s += a * landNoise(x, z, seed + static_cast<std::uint64_t>(k) * 7919u), all += a, a *= 0.5f;
        const double nx = (x * 0.80 - z * 0.60) * 2.03 + 11.3, nz = (x * 0.60 + z * 0.80) * 2.03 - 5.7;
        x = nx, z = nz;
    }
    return s / all;
}

const char* nameOf(Kind k) {
    static const char* const names[] = {"village", "harbour", "cliffs", "lighthouse", "meadow", "farm", "harvest", "mills", "ruins", "forest", "church", "orchard", "fields", "plateau", "khutir"};
    return names[static_cast<int>(k)];
}

D2 Road::at(float metres, float* yaw) const {
    if (p.size() < 2) return p.empty() ? D2{} : p[0];
    metres = clampf(metres, 0.0f, length());
    std::size_t k = static_cast<std::size_t>(std::upper_bound(s.begin(), s.end(), metres) - s.begin());
    k = std::clamp<std::size_t>(k, 1, p.size() - 1);
    const double t = static_cast<double>((metres - s[k - 1]) / std::max(s[k] - s[k - 1], 1e-4f));
    if (yaw) {   // smoothed over the bends
        const D2 &a = p[k >= 2 ? k - 2 : 0], &b = p[std::min(k + 1, p.size() - 1)];
        *yaw = std::atan2(static_cast<float>(b.x - a.x), static_cast<float>(a.z - b.z));
    }
    return {pull(p[k - 1].x, p[k].x, t), pull(p[k - 1].z, p[k].z, t)};
}

const std::vector<Land::Stop>& Land::loop() {
    static const std::vector<Stop> stops = {
        {0, 0, Kind::Village, "Novy Lany"},     {1, 0, Kind::Harbour, "Rybalska Harbour"}, {2, 0, Kind::Cliffs, "the White Cliffs"},  {3, 0, Kind::Lighthouse, "the Lighthouse"},
        {3, 1, Kind::Meadow, "Makova Meadow"},  {4, 1, Kind::Farm, "the beekeeper's farm"}, {4, 2, Kind::Harvest, "the harvest"},      {3, 2, Kind::Mills, "the windmills"},
        {3, 3, Kind::Village, "Tykhy Kut"},     {2, 3, Kind::Ruins, "the old walls"},      {1, 3, Kind::Forest, "the pilgrims' wood"}, {1, 2, Kind::Church, "the church on the hill"},
        {2, 2, Kind::Orchard, "the orchards"},  {2, 1, Kind::Village, "Verbivka"},         {1, 1, Kind::Fields, "the rye fields"},     {0, 1, Kind::Plateau, "the plateau"}};
    return stops;
}
// From the far edges of the loop six roads go into the mainland; two more, along the shore, go on both ways by themselves.
const std::vector<std::pair<std::pair<int, int>, std::pair<int, int>>>& Land::exits() {
    static const std::vector<std::pair<std::pair<int, int>, std::pair<int, int>>> ways = {{{-1, 1}, {0, 1}}, {{0, 1}, {0, 2}}, {{1, 3}, {1, 4}}, {{3, 3}, {3, 4}}, {{4, 2}, {5, 2}}, {{4, 1}, {5, 1}}};
    return ways;
}
bool Land::onLoop(int i, int j, int i2, int j2) {
    const auto& l = loop();
    for (std::size_t k = 0; k < l.size(); ++k) {
        const Stop &a = l[k], &b = l[(k + 1) % l.size()];
        if ((a.i == i && a.j == j && b.i == i2 && b.j == j2) || (b.i == i && b.j == j && a.i == i2 && a.j == j2)) return true;
    }
    return false;
}

Land::Land(std::uint64_t seed) : seed_(mix64(seed)) {}

Kind Land::kindOf(int i, int j) const {
    for (const Stop& s : loop()) if (s.i == i && s.j == j) return s.kind;
    const float r = hashUnit(hashCoord(seed_ ^ tag("KIND"), i, j));
    if (j <= 0) return r < 0.30f ? Kind::Harbour : r < 0.52f ? Kind::Village : r < 0.72f ? Kind::Cliffs : r < 0.86f ? Kind::Lighthouse : Kind::Plateau;
    if (hashUnit(hashCoord(seed_ ^ tag("TOWN"), i, j)) < 0.36f) return Kind::Village;
    if (r > 0.70f) return Kind::Khutir;
    return r < 0.09f ? Kind::Farm : r < 0.20f ? Kind::Harvest : r < 0.28f ? Kind::Mills : r < 0.42f ? Kind::Forest : r < 0.49f ? Kind::Ruins : r < 0.56f ? Kind::Orchard : r < 0.65f ? Kind::Meadow : Kind::Fields;
}
D2 Land::placeOf(int i, int j) const {
    // The loop's own places, by hand; the others fall where they will within their square, and more than a little beyond it.
    static constexpr struct { int i, j; double x, z; } kKnown[] = {{0, 0, 668, 0}, {1, 0, 2080, 0}, {2, 0, 3820, 0}, {3, 0, 5330, 0}, {3, 1, 5920, -1330}, {4, 1, 7180, -2010}, {4, 2, 6740, -3560}, {3, 2, 5390, -3020},
        {3, 3, 4900, -4760}, {2, 3, 3420, -5390}, {1, 3, 1850, -4700}, {1, 2, 2260, -3230}, {2, 2, 3720, -3530}, {2, 1, 3560, -2020}, {1, 1, 2230, -1580}, {0, 1, 760, -1930}};
    const std::uint64_t h = hashCoord(seed_ ^ tag("PLAC"), i, j);
    double x = (static_cast<double>(i) + 0.5 + 0.86 * (static_cast<double>(hashUnit(h)) - 0.5)) * kLattice, z = -static_cast<double>(j) * kLattice - 250.0 + 1290.0 * (static_cast<double>(hashUnit(h ^ 77)) - 0.5);
    bool set = false;
    for (const auto& k : kKnown) if (k.i == i && k.j == j) x = k.x, z = k.z, set = true;
    if (!set && j > 0) for (int e = 0; e < 7 && river(x, z) < 175.0; ++e) {      // by the water, not in it
        x = (static_cast<double>(i) + 0.5 + 0.9 * (static_cast<double>(hashUnit(h ^ static_cast<std::uint64_t>(e * 2 + 201))) - 0.5)) * kLattice, z = -static_cast<double>(j) * kLattice - 250.0 + 1290.0 * (static_cast<double>(hashUnit(h ^ static_cast<std::uint64_t>(e * 2 + 202))) - 0.5);
    }
    if (!set && j <= 0) { const int r = static_cast<int>(std::round(x / kApart)); for (int a = r - 1; a <= r + 1; ++a) if (const Mouth m = mouth(a); m.there && std::abs(x - m.x) < static_cast<double>(m.fan) + 230.0) { x = m.x + (x < m.x ? -1.0 : 1.0) * (static_cast<double>(m.fan) + 230.0); break; } }
    if (j <= 0) {
        const Kind k = kindOf(i, j);
        const double off = k == Kind::Harbour ? 62.0 : k == Kind::Village ? 120.0 : k == Kind::Cliffs ? 58.0 : k == Kind::Lighthouse ? 105.0 : 130.0;
        return {x, coast(x) - off};
    }
    return {x, z};
}
double Land::shoreline(double x) const { return 330.0 * static_cast<double>(landNoise(x / 3800.0, 0.37, seed_ ^ 11)) + 105.0 * static_cast<double>(landNoise(x / 1050.0, 3.71, seed_ ^ 12)); }
double Land::coast(double x) const {
    double z = shoreline(x);
    const int k = static_cast<int>(std::round(x / kApart));
    for (int a = k - 1; a <= k + 1; ++a) if (const Mouth m = mouth(a); m.there) { const double d = (x - m.x) / (1.05 * static_cast<double>(m.fan) + 60.0); if (d * d < 9.0) z += 0.42 * static_cast<double>(m.fan) * std::exp(-d * d * 1.6) * (1.0 + 0.35 * static_cast<double>(landNoise(x / 150.0, 1.3, seed_ ^ 15))); }      // what a river brings down it lays before its mouth
    return z;
}
namespace {
struct Known { int k, l; double x, z; int to, least; };      // about the loop they keep to where the walk was laid out for them: one great river, and one that joins it there
constexpr Known kKnownRivers[] = {{0, 0, -190, 0, 0, 4}, {1, 0, 4560, 0, 0, 7}, {2, 0, 8900, 0, 0, 0}, {-1, 1, -1500, -2700, 0, 3}, {0, 1, 0, 0, 0, -1}, {1, 1, 4640, -2700, 1, 6}, {2, 1, 8600, -2600, 2, 0}, {0, 2, -500, -5300, -1, 2}, {1, 2, 4180, -5450, 1, 3}, {2, 2, 6250, -5350, 1, 2}};
const Known* knownRiver(int k, int l) { for (const Known& n : kKnownRivers) if (n.k == k && n.l == l) return &n; return nullptr; }
}  // namespace
D2 Land::node(int k, int l) const {
    const std::uint64_t h = hashCoord(seed_ ^ tag("NODE"), k, l);
    D2 p{(k + ((l & 1) ? 0.5 : 0.0) + 0.46 * (static_cast<double>(hashUnit(h)) - 0.5)) * kApart, -l * kReach + 1000.0 * (static_cast<double>(hashUnit(h ^ 7)) - 0.5)};
    if (const Known* n = knownRiver(k, l)) p = {n->x, n->z};
    if (l == 0) p.z = shoreline(p.x) - (420.0 + 90.0 * std::min(static_cast<double>(drains(k, 0)), 6.0));
    return p;
}
int Land::below(int k, int l) const {
    if (const Known* n = knownRiver(k, l); n && n->least >= 0) return n->to;
    const int a = (l & 1) ? k : k - 1, pick = a + (hashUnit(hashCoord(seed_ ^ tag("FLOW"), k, l)) < 0.5f ? 0 : 1);
    if (const Known* n = knownRiver(pick, l - 1); n && n->least < 0) return 2 * a + 1 - pick;
    return pick;
}
int Land::drains(int k, int l, int deep) const {
    if (deep == 9) { std::lock_guard<std::mutex> g(riverLock_); if (const auto f = drains_.find({k, l}); f != drains_.end()) return f->second; }
    const Known* n = knownRiver(k, l);
    int sum = n && n->least < 0 ? 0 : 1;
    if (sum && deep > 0) { const int a = (l & 1) ? k : k - 1; for (int c = a; c <= a + 1; ++c) if (below(c, l + 1) == k) sum += drains(c, l + 1, deep - 1); }
    if (n && sum) sum = std::max(sum, n->least);
    if (deep == 9) { std::lock_guard<std::mutex> g(riverLock_); drains_[{k, l}] = sum; }
    return sum;
}
float Land::wide(int k, int l) const { return std::min(2.6f + 2.5f * std::sqrt(static_cast<float>(drains(k, l))), 15.0f); }
Land::Mouth Land::mouth(int k) const {
    thread_local const Land* who = nullptr; thread_local Mouth kept[8]; thread_local int is[8] = {1 << 30, 1 << 30, 1 << 30, 1 << 30, 1 << 30, 1 << 30, 1 << 30, 1 << 30};
    if (who != this) { who = this; for (int& a : is) a = 1 << 30; }
    const auto e = static_cast<std::size_t>(k & 7);
    if (is[e] == k) return kept[e];
    const int n = drains(k, 0);
    const D2 p = node(k, 0);
    kept[e] = {p.x, p.z, wide(k, 0), 150.0f + 38.0f * static_cast<float>(std::min(n, 7)), n < 3 ? 2 : n < 6 ? 3 : 5, n >= 2}, is[e] = k;
    return kept[e];
}
float Land::delta(double x, double z, float s) const {
    float w = 0.0f;
    if (s > 1100.0f || s < -420.0f) return w;
    const int k = static_cast<int>(std::round(x / kApart));
    for (int a = k - 1; a <= k + 1; ++a) if (const Mouth m = mouth(a); m.there) {
        const float deep = static_cast<float>(coast(m.x) - m.z), t = clampf(1.0f - s / deep, 0.0f, 1.4f), side = m.fan * (0.15f + 0.95f * std::min(t, 1.0f)) + 40.0f;
        w = std::max(w, (1.0f - smoothstep(0.8f * side, 1.25f * side, static_cast<float>(std::abs(x - m.x)))) * smoothstep(0.0f, 0.18f, t) * smoothstep(-330.0f, -60.0f, s));
    }
    return w;
}
std::shared_ptr<const std::vector<Land::Stream>> Land::streams(int k, int l) const {
    {
        std::lock_guard<std::mutex> g(riverLock_);
        if (const auto f = streams_.find({k, l}); f != streams_.end()) return f->second;
    }
    auto out = std::make_shared<std::vector<Stream>>();
    const auto flow = [&](int a, int b) -> Vec2 { if (b == 0) return {0.0f, 1.0f}; const D2 p = node(a, b), q = node(below(a, b), b - 1); return normalize(Vec2{static_cast<float>(q.x - p.x), static_cast<float>(q.z - p.z)}); };
    // from a to b, setting out and arriving along ta and tb, in loops as wide as the water asks for
    const auto run = [&](D2 a, D2 b, Vec2 ta, Vec2 tb, float h0, float h1, float grow, float loops, std::uint64_t own) {
        const double far_ = std::hypot(b.x - a.x, b.z - a.z);
        const int n = static_cast<int>(far_ / 11.0) + 4;
        const float length_ = static_cast<float>(far_) * 1.06f, wave = 270.0f + 24.0f * h1, reach = std::min(330.0f, 0.3f * length_);
        Stream r;
        r.x0 = r.z0 = 1e300, r.x1 = r.z1 = -1e300;
        for (int e = 0; e <= n; ++e) {
            const double t = static_cast<double>(e) / n, t2 = t * t, t3 = t2 * t, pull_ = 0.85 * far_;
            const double A = 2 * t3 - 3 * t2 + 1, B = (t3 - 2 * t2 + t) * pull_, C = 3 * t2 - 2 * t3, D = (t3 - t2) * pull_;
            const double dA = 6 * t2 - 6 * t, dB = (3 * t2 - 4 * t + 1) * pull_, dD = (3 * t2 - 2 * t) * pull_;
            double x = A * a.x + B * static_cast<double>(ta.x) + C * b.x + D * static_cast<double>(tb.x), z = A * a.z + B * static_cast<double>(ta.y) + C * b.z + D * static_cast<double>(tb.y);
            const double vx = dA * (a.x - b.x) + dB * static_cast<double>(ta.x) + dD * static_cast<double>(tb.x), vz = dA * (a.z - b.z) + dB * static_cast<double>(ta.y) + dD * static_cast<double>(tb.y), v = std::max(std::hypot(vx, vz), 1e-6);
            const float s = static_cast<float>(t) * length_, ends = smoothstep(0.0f, reach, s) * smoothstep(0.0f, reach, length_ - s);
            const float turn = kTau * s / wave + 1.9f * landNoise(static_cast<double>(s) / 640.0, 0.5, own) + 1.5f * landNoise(static_cast<double>(s) / 1500.0, 1.5, own), size = loops * wave * (0.25f + 0.24f * landNoise(static_cast<double>(s) / 520.0, 7.5, own)) * ends;
            const double side = static_cast<double>(size * std::sin(turn) + loops * ends * 230.0f * landNoise(static_cast<double>(s) / 1100.0, 3.5, own)), on = static_cast<double>(-0.42f * size * std::sin(2.0f * turn));
            x += -vz / v * side + vx / v * on, z += vx / v * side + vz / v * on;
            r.p.push_back({x, z}), r.half.push_back(lerp(h0, h1, smoothstep(0.0f, grow, s)) * (1.0f + 0.22f * landNoise(static_cast<double>(s) / 130.0, 9.5, own)));
            r.x0 = std::min(r.x0, x), r.x1 = std::max(r.x1, x), r.z0 = std::min(r.z0, z), r.z1 = std::max(r.z1, z);
        }
        out->push_back(std::move(r));
    };
    if (drains(k, l) >= 2) {
        const D2 a = node(k, l);
        const std::uint64_t own = hashCoord(seed_ ^ tag("BEND"), k, l);
        float from = 0.9f;                   // a spring, unless something comes down to it
        const int c0 = (l & 1) ? k : k - 1;
        for (int c = c0; c <= c0 + 1; ++c) if (below(c, l + 1) == k && drains(c, l + 1) >= 2) from = std::max(from, wide(c, l + 1));
        if (l > 0) { const int b = below(k, l); const D2 to = node(b, l - 1); const Vec2 f = flow(b, l - 1), d = normalize(Vec2{static_cast<float>(to.x - a.x), static_cast<float>(to.z - a.z)});      // (each from its own side, so that they meet at a point)
            run(a, to, flow(k, l), normalize(f * 0.55f + d * 0.8f - Vec2{f.y, -f.x} * (0.45f * ((node(k, l).x - to.x) > 0.0 ? 1.0f : -1.0f))), from, wide(k, l), from < 1.0f ? 1500.0f : 260.0f, 1.0f, own); }
        else {                               // its delta: arms that part, wind, and part again before the sea
            const Mouth m = mouth(k);
            for (int e = 0; e < m.arms; ++e) {
                const float u = 2.0f * static_cast<float>(e) / static_cast<float>(m.arms - 1) - 1.0f, r = hashUnit(own ^ static_cast<std::uint64_t>(e + 40)), w = m.half * (std::abs(u) < 0.6f && m.arms > 2 ? 0.62f : 0.46f) * (0.8f + 0.4f * r);
                const double x = m.x + static_cast<double>(m.fan * (u + 0.5f * (r - 0.5f) / static_cast<float>(m.arms)));
                D2 o = a;
                Vec2 way{0.75f * u, 0.8f};
                if (m.arms == 5 && (e == 1 || e == 3)) {      // these leave the middle one lower down
                    const D2 mid = (*out)[0].p[(*out)[0].p.size() * (e == 1 ? 30u : 42u) / 100u];
                    o = mid, way = {u < 0.0f ? -1.0f : 1.0f, 0.35f};
                }
                if (m.arms == 5 && e == 0) run(a, {m.x + 0.1 * static_cast<double>(m.fan), coast(m.x) + 190.0}, {0.0f, 1.0f}, {0.0f, 1.0f}, m.half, m.half * 0.72f, 200.0f, 0.42f, own ^ 2);
                if (m.arms == 5 && e == 2) continue;
                run(o, {x, coast(x) + 190.0}, normalize(way), normalize(Vec2{0.35f * u, 1.0f}), m.half * 0.8f, w, 160.0f, 0.34f, own ^ static_cast<std::uint64_t>(e + 3));
            }
        }
    }
    std::lock_guard<std::mutex> g(riverLock_);
    return streams_.emplace(std::pair{k, l}, out).first->second;
}
std::shared_ptr<const Land::Waters> Land::waters(int i, int j) const {
    {
        std::lock_guard<std::mutex> g(riverLock_);
        if (const auto f = waters_.find({i, j}); f != waters_.end()) return f->second;
    }
    constexpr double kBear = 760.0;
    auto out = std::make_shared<Waters>();
    const double x0 = i * 512.0, z0 = j * 512.0;
    const auto off = [](const Waters::Bit& b, double x, double z) { const double ux = b.b.x - b.a.x, uz = b.b.z - b.a.z, t = std::clamp(((x - b.a.x) * ux + (z - b.a.z) * uz) / std::max(ux * ux + uz * uz, 1e-9), 0.0, 1.0); return std::hypot(x - b.a.x - ux * t, z - b.a.z - uz * t) - static_cast<double>(lerp(b.h0, b.h1, static_cast<float>(t))); };
    const int k0 = static_cast<int>(std::floor(x0 / kApart)) - 2, l0 = std::max(static_cast<int>(std::floor(-(z0 + 512.0 + kBear) / kReach)) - 1, 0), l1 = static_cast<int>(std::floor(-(z0 - kBear) / kReach)) + 3;
    for (int l = l0; l <= l1; ++l) for (int k = k0; k <= k0 + 5; ++k) for (const Stream& r : *streams(k, l)) {
        if (r.x0 > x0 + 512.0 + kBear || r.x1 < x0 - kBear || r.z0 > z0 + 512.0 + kBear || r.z1 < z0 - kBear) continue;
        for (std::size_t e = 0; e + 1 < r.p.size(); ++e) { const Waters::Bit b{r.p[e], r.p[e + 1], r.half[e], r.half[e + 1]}; if (off(b, x0 + 256.0, z0 + 256.0) < 362.0 + kBear) out->bits.push_back(b); }
    }
    std::vector<double> d(out->bits.size());
    for (int q = 0; q < 64; ++q) {
        const double x = x0 + (q % 8) * 64.0 + 32.0, z = z0 + (q / 8) * 64.0 + 32.0;
        double least = 1e9;
        for (std::size_t e = 0; e < d.size(); ++e) d[e] = off(out->bits[e], x, z), least = std::min(least, d[e]);
        if (least > kBear + 46.0) continue;
        for (std::size_t e = 0; e < d.size(); ++e) if (d[e] <= least + 93.0) out->at[q].push_back(static_cast<std::uint16_t>(e));
    }
    std::lock_guard<std::mutex> g(riverLock_);
    if (waters_.size() > 40000) waters_.clear();
    return waters_.emplace(std::pair{i, j}, out).first->second;
}

float Land::cliff(double x) const {
    float k = lerp(2.0f, 36.0f, smoothstep(-0.25f, 0.45f, landNoise(x / 1500.0, 8.3, seed_ ^ 13)));
    const int i = cellI(x);
    for (int a = i - 1; a <= i + 1; ++a) {
        const Kind kind = kindOf(a, 0);
        const float d = static_cast<float>(std::abs(x - placeOf(a, 0).x)), w = 1.0f - smoothstep(220.0f, 640.0f, d);
        if (w <= 0.0f) continue;
        k = lerp(k, kind == Kind::Harbour ? 1.7f : kind == Kind::Village ? 3.2f : kind == Kind::Lighthouse ? 39.0f : kind == Kind::Cliffs ? 31.0f : k, w);
    }
    const int r = static_cast<int>(std::round(x / kApart));      // no cliff where a river comes out
    for (int a = r - 1; a <= r + 1; ++a) if (const Mouth m = mouth(a); m.there) k = lerp(k, 1.2f, 1.0f - smoothstep(m.fan + 20.0f, m.fan + 330.0f, static_cast<float>(std::abs(x - m.x))));
    return k;
}
double Land::river(double x, double z, float* half) const {
    const int i = static_cast<int>(std::floor(x / 512.0)), j = static_cast<int>(std::floor(z / 512.0));
    thread_local const Land* whose = nullptr;
    thread_local int li = 0, lj = 0;
    thread_local std::shared_ptr<const Waters> last;
    if (!last || whose != this || li != i || lj != j) { auto w = waters(i, j); last = std::move(w), whose = this, li = i, lj = j; }
    const int q = std::clamp(static_cast<int>((z - j * 512.0) / 64.0), 0, 7) * 8 + std::clamp(static_cast<int>((x - i * 512.0) / 64.0), 0, 7);
    float best = 1000.0f, wide_ = 8.0f;
    for (const std::uint16_t e : last->at[q]) {
        const Waters::Bit& b = last->bits[e];
        const float ux = static_cast<float>(b.b.x - b.a.x), uz = static_cast<float>(b.b.z - b.a.z), px = static_cast<float>(x - b.a.x), pz = static_cast<float>(z - b.a.z);
        const float t = clampf((px * ux + pz * uz) / std::max(ux * ux + uz * uz, 1e-6f), 0.0f, 1.0f), h = lerp(b.h0, b.h1, t), dx = px - ux * t, dz = pz - uz * t, a = std::sqrt(dx * dx + dz * dz) - h;
        if (a < best) best = a, wide_ = h;
    }
    if (half) *half = wide_;
    return static_cast<double>(best + wide_);
}

float Land::raw(double x, double z) const {
    thread_local const Land* who = nullptr;      // (a tile is made column by column: what hangs on x alone is worked out once)
    thread_local double wasX = 1e300, shore = 0.0;
    thread_local float high = 0.0f;
    if (who != this || wasX != x) who = this, wasX = x, shore = coast(x), high = cliff(x);
    double s_ = shore - z;
    if (std::abs(s_) < 90.0) s_ += static_cast<double>((13.0f * landNoise(x / 74.0, z / 74.0, seed_ ^ 21) + 5.0f * landNoise(x / 21.0, z / 21.0, seed_ ^ 22)) * smoothstep(2.0f, 22.0f, high) + 4.0f * landNoise(x / 60.0, z / 60.0, seed_ ^ 23));
    const float s = static_cast<float>(s_);
    float h;
    if (s < -2.0f) {
        h = -0.55f - std::min((-2.0f - s) * lerp(0.045f, 0.14f, smoothstep(4.0f, 20.0f, high)), 30.0f) + 0.35f * landNoise(x / 9.0, z / 9.0, seed_ ^ 24);
    } else {
        const float hills = 33.0f + 27.0f * landFbm(x / 1750.0, z / 1750.0, seed_ ^ 31, 2) + 13.0f * landFbm(x / 560.0, z / 560.0, seed_ ^ 32, 2) + 1.9f * landNoise(x / 130.0, z / 130.0, seed_ ^ 33);
        const float edge = high + 0.012f * s + 3.0f * landNoise(x / 170.0, z / 170.0, seed_ ^ 34) * smoothstep(20.0f, 120.0f, s) * smoothstep(1.0f, 12.0f, high) + 0.02f * std::max(s - 25.0f, 0.0f) * smoothstep(12.0f, 2.0f, high);
        const float land = lerp(edge, std::max(hills, 5.0f), smoothstep(90.0f, 950.0f, s));
        const float wide = lerp(34.0f, 5.0f + 0.26f * high, smoothstep(3.0f, 12.0f, high)), t = clampf((s + 2.0f) / wide, 0.0f, 1.0f);
        const float ledge = high > 8.0f ? 0.055f * std::sin(t * kPi * 3.0f + 2.0f * landNoise(x / 40.0, 1.7, seed_ ^ 35)) * std::sin(t * kPi) : 0.0f;
        h = lerp(-0.55f, land, clampf(t * t * (3.0f - 2.0f * t) + ledge, 0.0f, 1.0f));
    }
    if (const float w = delta(x, z, s); w > 0.0f) {      // flats of silt and reed, bars of sand before them
        const float flat = 0.62f + 0.85f * landNoise(x / 95.0, z / 70.0, seed_ ^ 36) + 0.30f * landNoise(x / 27.0, z / 27.0, seed_ ^ 37) + 0.003f * std::max(s, 0.0f), bar = -0.62f + 1.35f * landNoise((x + 0.3 * z) / 120.0, z / 48.0, seed_ ^ 38);
        h = lerp(h, s > 0.0f ? flat : lerp(flat, bar, smoothstep(0.0f, -70.0f, s)), w);
    }
    float half;
    const float a = static_cast<float>(river(x, z, &half)) - half;
    if (a < 700.0f) {
        const float v = a < 0.0f ? -0.25f - 1.5f * (1.0f - (1.0f + a / half) * (1.0f + a / half)) : -0.25f + std::min(1.55f, a * 0.24f) + std::max(a - 7.0f, 0.0f) * 0.055f + (a / 120.0f) * (a / 120.0f) * 6.0f;
        h = smin(h, v, 5.0f * smoothstep(0.0f, 40.0f, a) + 0.05f);
    }
    return h;
}

std::shared_ptr<const Site> Land::site(int i, int j) const {
    if (j < 0) return nullptr;
    {
        std::lock_guard<std::mutex> l(lock_);
        if (const auto f = sites_.find({i, j}); f != sites_.end()) return f->second;
    }
    auto s = std::make_shared<Site>();
    s->i = i, s->j = j, s->kind = kindOf(i, j), s->at = placeOf(i, j), s->seed = hashCoord(seed_ ^ tag("SITE"), i, j);
    static constexpr float kRadius[] = {210.0f, 150.0f, 80.0f, 80.0f, 60.0f, 85.0f, 60.0f, 130.0f, 90.0f, 60.0f, 90.0f, 120.0f, 60.0f, 60.0f, 75.0f};
    s->radius = kRadius[static_cast<int>(s->kind)];
    if (s->kind == Kind::Village) { const float big = i == 0 && j == 0 ? 0.62f : hashUnit(s->seed ^ 5); s->homes = 10 + static_cast<int>(30.99f * big), s->radius = lerp(150.0f, 275.0f, big), s->market = big > 0.35f; }
    else if (s->kind == Kind::Khutir) s->homes = 2 + static_cast<int>(3.99f * hashUnit(s->seed ^ 5));
    else if (s->kind == Kind::Harbour) s->homes = 12;
    s->level = std::max(raw(s->at.x, s->at.z), 2.0f);
    s->gone = lost(i, j);
    if (s->gone) s->kind = Kind::Fields, s->radius = 1.0f, s->homes = 0, s->market = false;
    const auto& l = loop();
    for (std::size_t k = 0; k < l.size(); ++k) if (l[k].i == i && l[k].j == j) s->stop = static_cast<int>(k), s->name = l[k].name;
    if (s->name.empty()) {
        const std::uint64_t h = mix64(s->seed);
        s->name = s->kind == Kind::Village || s->kind == Kind::Harbour || s->kind == Kind::Farm || s->kind == Kind::Khutir ? std::string(s->kind == Kind::Khutir ? "khutir " : "") + std::string(kFirst[h % 12]) + " " + kLast[(h >> 8) % 16] : std::string("the ") + nameOf(s->kind);
    }
    std::lock_guard<std::mutex> g(lock_);
    return sites_.emplace(std::pair{i, j}, std::move(s)).first->second;
}

float Land::settled(const std::vector<std::shared_ptr<const Site>>& near, double x, double z) const {
    float h = raw(x, z);
    for (const auto& s : near) {
        const float d = static_cast<float>(std::hypot(x - s->at.x, z - s->at.z)), r = s->radius;
        if (d >= r * 1.35f) continue;
        const float w = (1.0f - smoothstep(0.45f * r, 1.35f * r, d)) * smoothstep(12.0f, 55.0f, static_cast<float>(coast(x) - z)) * smoothstep(1.0f, 3.0f, h) * 0.72f;
        h = lerp(h, s->level + (h - s->level) * 0.18f, w);
    }
    return h;
}

namespace {
bool isStop(int i, int j) { for (const Land::Stop& s : Land::loop()) if (s.i == i && s.j == j) return true; return false; }
bool isExit(int i, int j, int i2, int j2) { for (const auto& [a, b] : Land::exits()) if ((a == std::pair{i, j} && b == std::pair{i2, j2}) || (b == std::pair{i, j} && a == std::pair{i2, j2})) return true; return false; }
bool cross(D2 a, D2 b, D2 c, D2 d) {
    const auto side = [](D2 p, D2 q, D2 r) { return (q.x - p.x) * (r.z - p.z) - (q.z - p.z) * (r.x - p.x); };
    return side(a, b, c) * side(a, b, d) < 0.0 && side(c, d, a) * side(c, d, b) < 0.0;
}
}  // namespace
// Two places too near each other: the lesser of them is not there. So they lie close here and far apart there.
bool Land::lost(int i, int j) const {
    const auto rank = [&](int a, int b) {
        if (isStop(a, b)) return 3.0f;
        if (b == 0) return 2.0f + 0.001f * static_cast<float>(((a % 97) + 97) % 97);
        for (const auto& [e, f] : exits()) if (f == std::pair{a, b} || e == std::pair{a, b}) return 1.5f;
        return hashUnit(hashCoord(seed_ ^ tag("RANK"), a, b));
    };
    const float own = rank(i, j);
    if (own >= 1.5f) return false;
    if (own < 0.10f) return true;
    const D2 p = placeOf(i, j);
    if (river(p.x, p.z) < 120.0) return true;
    for (int a = i - 2; a <= i + 2; ++a) for (int b = std::max(j - 2, 0); b <= j + 2; ++b) {
        if ((a == i && b == j) || rank(a, b) <= own) continue;
        const D2 q = placeOf(a, b);
        if (std::hypot(p.x - q.x, p.z - q.z) < 930.0) return true;
    }
    return false;
}
// A road goes from one place to another when no third lies nearer to both: so they fork and wander, meet aslant, seldom cross, and there is always a way on.
bool Land::joined(int i, int j, int i2, int j2) const {
    if (j < 0 || j2 < 0 || (i == i2 && j == j2) || std::abs(i - i2) > 2 || std::abs(j - j2) > 2) return false;
    if (onLoop(i, j, i2, j2) || isExit(i, j, i2, j2)) return true;
    if (j == 0 && j2 == 0) return std::abs(i - i2) == 1;   // the road along the shore goes on for ever
    if (isStop(i, j) || isStop(i2, j2)) return false;
    const auto sa = site(i, j), sb = site(i2, j2);
    if (sa->gone || sb->gone) return false;
    const D2 a = sa->at, b = sb->at;
    const double d = std::hypot(a.x - b.x, a.z - b.z);
    if (d > 3300.0) return false;
    bool round_ = true;                                    // Gabriel's rule, for the few roads more than there need be
    const bool more = hashUnit(hashCoord(seed_ ^ tag("MORE"), std::min(i, i2) * 5 + std::abs(i - i2), std::min(j, j2) * 5 + std::abs(j - j2))) < 0.16f && d < 2300.0;
    bool lune = true;
    for (int p = std::min(i, i2) - 2; p <= std::max(i, i2) + 2 && (lune || round_); ++p) for (int q = std::max(std::min(j, j2) - 2, 0); q <= std::max(j, j2) + 2; ++q) {
        if ((p == i && q == j) || (p == i2 && q == j2)) continue;
        const auto c = site(p, q);
        if (c->gone) continue;
        const double e = std::hypot(c->at.x - a.x, c->at.z - a.z), f = std::hypot(c->at.x - b.x, c->at.z - b.z);
        if (std::max(e, f) < d) lune = false;
        if (e * e + f * f < d * d) round_ = false;
    }
    if (!lune && !(round_ && more)) return false;
    const auto& l = loop();
    if (std::min(i, i2) <= 7 && std::max(i, i2) >= -3 && std::min(j, j2) <= 6) {
        for (std::size_t k = 0; k < l.size(); ++k) if (cross(a, b, placeOf(l[k].i, l[k].j), placeOf(l[(k + 1) % l.size()].i, l[(k + 1) % l.size()].j))) return false;
        for (const auto& [e, f] : exits()) if (cross(a, b, placeOf(e.first, e.second), placeOf(f.first, f.second))) return false;
    }
    return true;
}
std::vector<std::pair<int, int>> Land::neighbours(int i, int j) const {
    std::vector<std::pair<int, int>> v;
    for (int a = i - 2; a <= i + 2; ++a) for (int b = std::max(j - 2, 0); b <= j + 2; ++b) if (joined(i, j, a, b)) v.push_back({a, b});
    return v;
}
std::vector<std::pair<std::shared_ptr<const Road>, bool>> Land::ways(int i, int j) const {
    std::vector<std::pair<std::shared_ptr<const Road>, bool>> v;
    for (const auto& r : cell(i, j)->roads) v.push_back({r, false});
    for (const auto& [a, b] : neighbours(i, j)) if (std::pair{a, b} < std::pair{i, j}) if (auto r = between(a, b, i, j)) v.push_back({std::move(r), true});
    return v;
}

void Land::finish(Road& r) const {
    std::vector<std::shared_ptr<const Site>> about;
    for (int a = std::min(r.from[0], r.to[0]) - 1; a <= std::max(r.from[0], r.to[0]) + 1; ++a) for (int b = std::min(r.from[1], r.to[1]) - 1; b <= std::max(r.from[1], r.to[1]) + 1; ++b) if (auto s = site(a, b)) about.push_back(std::move(s));
    r.x0 = r.z0 = 1e300, r.x1 = r.z1 = -1e300, r.s.clear(), r.y.clear();
    float s = 0.0f;
    for (std::size_t k = 0; k < r.p.size(); ++k) {
        const D2 p = r.p[k];
        if (k) s += static_cast<float>(std::hypot(p.x - r.p[k - 1].x, p.z - r.p[k - 1].z));
        r.s.push_back(s), r.y.push_back(settled(about, p.x, p.z));
        if (float w; river(p.x, p.z, &w) > static_cast<double>(w) + 5.0) r.y.back() = std::max(r.y.back(), 0.95f);      // (a causeway through the flats)
        r.x0 = std::min(r.x0, p.x), r.x1 = std::max(r.x1, p.x), r.z0 = std::min(r.z0, p.z), r.z1 = std::max(r.z1, p.z);
    }
    // Where it meets a river: a bridge.
    float in = -1.0f, half = 8.0f;
    for (float m = 0.0f; m < s; m += 1.0f) {
        const D2 p = r.at(m);
        const bool wet = river(p.x, p.z, &half) < static_cast<double>(half);
        if (wet && in < 0.0f) in = m;
        if (wet || in < 0.0f) continue;
        float yaw;
        const D2 c = r.at(0.5f * (in + m), &yaw), e = r.at(in);
        const float h = 0.5f * static_cast<float>(std::hypot(p.x - e.x, p.z - e.z)) + 5.5f;
        if (h > 6.2f) {
            yaw = std::atan2(static_cast<float>(p.x - e.x), static_cast<float>(e.z - p.z));
            const D2 a{c.x - std::sin(yaw) * h, c.z + std::cos(yaw) * h}, b{c.x + std::sin(yaw) * h, c.z - std::cos(yaw) * h};
            r.bridges.push_back({{0.5 * (p.x + e.x), 0.5 * (p.z + e.z)}, yaw, h, std::max(raw(a.x, a.z), 0.9f), std::max(raw(b.x, b.z), 0.9f)});
        }
        in = -1.0f;
    }
    // Its own ground is evener than the land's.
    for (int pass = 0; pass < 3; ++pass) {
        std::vector<float> y = r.y;
        for (std::size_t k = 1; k + 1 < y.size(); ++k) r.y[k] = 0.5f * y[k] + 0.25f * (y[k - 1] + y[k + 1]);
    }
}

std::shared_ptr<Road> Land::lay(int i, int j, int i2, int j2) const {
    auto r = std::make_shared<Road>();
    r->from[0] = i, r->from[1] = j, r->to[0] = i2, r->to[1] = j2, r->loop = onLoop(i, j, i2, j2), r->half = r->loop || j + j2 == 0 ? 1.9f : 1.55f;
    const D2 a = placeOf(i, j), b = placeOf(i2, j2);
    const double whole = std::hypot(b.x - a.x, b.z - a.z);
    const int n = static_cast<int>(whole / 11.0) + 2;
    if (j == 0 && j2 == 0) {       // beside the sea, nearer to it and further from it
        const double offA = coast(a.x) - a.z, offB = coast(b.x) - b.z;
        for (int k = 0; k <= n; ++k) {
            const double t = static_cast<double>(k) / n, w = std::pow(std::max(std::sin(kPi * static_cast<float>(t)), 0.0f), 0.75f);
            D2 p{pull(a.x, b.x, t), pull(a.z, b.z, t)};
            const double off = pull(offA, offB, t) + w * (55.0 + 95.0 * static_cast<double>(landNoise(p.x / 430.0, 5.5, seed_ ^ 41)) + 26.0 * static_cast<double>(landNoise(p.x / 140.0, 6.5, seed_ ^ 42)));
            p.z = coast(p.x) - std::max(off, 34.0), r->p.push_back(p);
        }
    } else {
        // Inland it takes the way feet would: round the hills and along the valleys, over the river where that is short. Of all ways through a net of places
        // on both sides of the straight line, the lightest.
        constexpr int kSide = 14, kWide = 2 * kSide + 1;
        const int m = std::max(static_cast<int>(whole / 42.0), 6);
        const double fx = (b.x - a.x) / whole, fz = (b.z - a.z) / whole, step = 0.21 * whole / kSide;
        const auto spot = [&](int k, int q) { const double t = static_cast<double>(k) / m, w = std::sin(kPi * static_cast<float>(t)), o = step * (q - kSide) * w; return D2{pull(a.x, b.x, t) - fz * o, pull(a.z, b.z, t) + fx * o}; };
        const std::uint64_t own = hashCoord(seed_ ^ tag("WAND"), i * 7 + i2, j * 7 + j2);
        std::vector<float> h(static_cast<std::size_t>((m + 1) * kWide)), here(h.size()), best(h.size(), 1e18f);
        std::vector<int> from(h.size(), kSide);
        std::vector<D2> at(h.size());
        for (int q = 0; q < kWide; ++q) for (int k = 0; k <= m; ++k) {
            const auto e = static_cast<std::size_t>(k * kWide + q);
            at[e] = spot(k, q), h[e] = raw(at[e].x, at[e].z);
            const float wet = static_cast<float>(std::abs(river(at[e].x, at[e].z))), shore = inland(at[e].x, at[e].z);
            here[e] = 0.9f * std::max(48.0f - wet, 0.0f) + 3.0f * std::max(90.0f - shore, 0.0f) + 30.0f * landNoise(at[e].x / 420.0, at[e].z / 420.0, own) + 17.0f * landNoise(at[e].x / 170.0, at[e].z / 170.0, own ^ 3);
        }
        for (int q = 0; q < kWide; ++q) best[static_cast<std::size_t>(q)] = 0.0f;
        for (int k = 1; k <= m; ++k) for (int q = 0; q < kWide; ++q) for (int u = std::max(q - 3, 0); u <= std::min(q + 3, kWide - 1); ++u) {
            const auto e = static_cast<std::size_t>(k * kWide + q), f = static_cast<std::size_t>((k - 1) * kWide + u);
            const float d = static_cast<float>(std::hypot(at[e].x - at[f].x, at[e].z - at[f].z)), up = std::abs(h[e] - h[f]) / std::max(d, 1.0f);
            const float c = best[f] + d * (1.0f + 28.0f * up * up + 3.0f * up) + here[e];
            if (c < best[e]) best[e] = c, from[e] = u;
        }
        std::vector<D2> way(static_cast<std::size_t>(m + 1));
        for (int k = m, q = kSide; k >= 0; --k) way[static_cast<std::size_t>(k)] = at[static_cast<std::size_t>(k * kWide + q)], q = from[static_cast<std::size_t>(k * kWide + q)];
        for (int pass = 0; pass < 3; ++pass) { const std::vector<D2> q = way; for (std::size_t k = 1; k + 1 < q.size(); ++k) way[k] = {0.5 * q[k].x + 0.25 * (q[k - 1].x + q[k + 1].x), 0.5 * q[k].z + 0.25 * (q[k - 1].z + q[k + 1].z)}; }
        for (int k = 0; k < m; ++k) for (int q = 0; q < 4; ++q) {      // a smooth line through them
            const auto g = [&](int e) { return way[static_cast<std::size_t>(std::clamp(e, 0, m))]; };
            const D2 p0 = g(k - 1), p1 = g(k), p2 = g(k + 1), p3 = g(k + 2);
            const double t = 0.25 * q, t2 = t * t, t3 = t2 * t;
            const auto c = [&](double A, double B, double C, double D) { return 0.5 * (2.0 * B + (C - A) * t + (2.0 * A - 5.0 * B + 4.0 * C - D) * t2 + (3.0 * B - A - 3.0 * C + D) * t3); };
            r->p.push_back({c(p0.x, p1.x, p2.x, p3.x), c(p0.z, p1.z, p2.z, p3.z)});
        }
        r->p.push_back(b);
    }
    finish(*r);
    return r;
}

std::shared_ptr<const Cell> Land::cell(int i, int j) const {
    if (j < 0) return nullptr;
    {
        std::lock_guard<std::mutex> l(lock_);
        if (const auto f = cells_.find({i, j}); f != cells_.end()) return f->second;
    }
    auto c = std::make_shared<Cell>();
    c->site = *site(i, j);
    const auto others = neighbours(i, j);
    for (const auto& [a, b] : others) if (std::pair{i, j} < std::pair{a, b}) c->roads.push_back(lay(i, j, a, b));
    // The village's own lanes: away from the roads that meet there.
    Rng dice(c->site.seed, 5);
    const Kind k = c->site.kind;
    const int lanes = k == Kind::Village ? (c->site.homes > 26 ? 4 : 3) : k == Kind::Harbour ? 1 : k == Kind::Khutir || k == Kind::Farm || k == Kind::Church ? 1 : 0;
    if (lanes) {
        std::vector<float> taken;
        const D2 o = c->site.at;
        const auto way = [&](const Road& r, bool end) { const D2 q = r.at(end ? r.length() - 70.0f : 70.0f); taken.push_back(std::atan2(static_cast<float>(q.x - o.x), static_cast<float>(o.z - q.z))); };
        for (const auto& r : c->roads) way(*r, false);
        for (const auto& [a, b] : others) if (std::pair{a, b} < std::pair{i, j}) way(*lay(a, b, i, j), true);
        if (j == 0) taken.push_back(kPi);              // (not into the sea)
        for (int n = 0; n < lanes; ++n) {
            float best = 0.0f, room = -1.0f;
            for (int q = 0; q < 24; ++q) {
                const float a = kTau * (static_cast<float>(q) + dice.unit()) / 24.0f;
                float least = 9.0f;
                for (const float t : taken) least = std::min(least, std::abs(angleDelta(a, t)));
                if (least > room) room = least, best = a;
            }
            if (room < 0.45f) break;
            taken.push_back(best);
            auto r = std::make_shared<Road>();
            r->from[0] = r->to[0] = i, r->from[1] = r->to[1] = j, r->lane = true, r->half = 1.25f;
            const float long_ = c->site.radius * dice.range(0.75f, 1.05f), bend = dice.range(-0.9f, 0.9f);
            D2 p = o;
            float a = best;
            for (float m = 0.0f; m <= long_; m += 8.0f) r->p.push_back(p), p.x += 8.0 * static_cast<double>(std::sin(a)), p.z -= 8.0 * static_cast<double>(std::cos(a)), a += bend * 8.0f / long_ + 0.05f * dice.signedUnit();
            finish(*r), c->roads.push_back(r);
        }
        if ((k == Kind::Village || k == Kind::Khutir) && (c->site.stop == 13 || dice.chance(0.6f))) {   // a pond, off the roads
            for (int q = 0; q < 40; ++q) {
                const float a = dice.range(0.0f, kTau), d = c->site.radius * dice.range(k == Kind::Khutir ? 0.6f : 0.30f, k == Kind::Khutir ? 1.2f : 0.85f), r = dice.range(12.0f, 24.0f);
                const D2 p{o.x + static_cast<double>(std::sin(a) * d), o.z - static_cast<double>(std::cos(a) * d)};
                float least = 1e9f;
                for (const float t : taken) { const float e = std::abs(angleDelta(a, t)); least = std::min(least, e < 1.5f ? d * std::sin(e) : d); }
                if (least < r + 16.0f || inland(p.x, p.z) < 90.0f || std::abs(river(p.x, p.z)) < 60.0) continue;
                float low = 1e9f;
                for (int e = 0; e < 8; ++e) low = std::min(low, settled({site(i, j)}, p.x + static_cast<double>(r * std::cos(kTau * static_cast<float>(e) / 8.0f)), p.z + static_cast<double>(r * std::sin(kTau * static_cast<float>(e) / 8.0f))));
                c->ponds.push_back({p, r, low - 0.45f});
                break;
            }
        }
    }
    std::lock_guard<std::mutex> l(lock_);
    return cells_.emplace(std::pair{i, j}, std::move(c)).first->second;
}
std::shared_ptr<const Road> Land::between(int i, int j, int i2, int j2) const {
    if (!joined(i, j, i2, j2)) return nullptr;
    const bool back = std::pair{i2, j2} < std::pair{i, j};
    const auto c = back ? cell(i2, j2) : cell(i, j);
    for (const auto& r : c->roads) if (!r->lane && r->to[0] == (back ? i : i2) && r->to[1] == (back ? j : j2)) return r;
    return nullptr;
}

int Land::cellI(double x) { return static_cast<int>(std::floor(x / kLattice)); }
int Land::cellJ(double, double z) const { return std::max(0, static_cast<int>(std::floor((-z - 250.0) / kLattice + 0.5))); }

Land::Near Land::near(double x0, double z0, double x1, double z1, bool roads) const {
    Near n;
    constexpr double kRound = 42.0;
    n.x0 = x0 - kRound, n.z0 = z0 - kRound, n.x1 = x1 + kRound, n.z1 = z1 + kRound;
    // (a road goes two squares on at most, and a place lies half a square outside its own)
    const int i0 = cellI(x0) - 3, i1 = cellI(x1) + 3, j0 = std::max(cellJ(x0, z1) - 3, 0), j1 = cellJ(x0, z0) + 3;
    if (z0 > 700.0) return n;                                   // out at sea
    for (int i = i0; i <= i1; ++i) for (int j = j0; j <= j1; ++j) {
        const auto s = site(i, j);
        const double dx = std::max({x0 - s->at.x, s->at.x - x1, 0.0}), dz = std::max({z0 - s->at.z, s->at.z - z1, 0.0});
        if (!s->gone && dx * dx + dz * dz < 1450.0 * 1450.0) n.cells.push_back(cell(i, j));      // (those that bear on it)
    }
    if (!roads) return n;
    const double wide = std::max(n.x1 - n.x0, n.z1 - n.z0);
    n.n = std::clamp(static_cast<int>(wide / 22.0), 1, 48), n.bucket.resize(static_cast<std::size_t>(n.n * n.n));
    const double cell_ = wide / n.n;
    const double span = std::max(x1 - x0, z1 - z0);
    n.m = std::clamp(static_cast<int>(span / 64.0), 1, 32), n.wide.resize(static_cast<std::size_t>(n.m * n.m));
    for (int i = i0; i <= i1; ++i) for (int j = j0; j <= j1; ++j) for (const auto c = cell(i, j); const auto& r : c->roads) {
        if (!r->lane && r->x1 > x0 - kAlong && r->x0 < x1 + kAlong && r->z1 > z0 - kAlong && r->z0 < z1 + kAlong) for (std::size_t k = 0; k + 1 < r->p.size(); k += 4) {
            const std::size_t e = std::min(k + 4, r->p.size() - 1);
            const D2 a = r->p[k], b = r->p[e];
            const double lx = std::min(a.x, b.x) - kAlong, hx = std::max(a.x, b.x) + kAlong, lz = std::min(a.z, b.z) - kAlong, hz = std::max(a.z, b.z) + kAlong;
            if (hx < x0 || lx > x1 || hz < z0 || lz > z1) continue;
            const auto id = static_cast<std::uint16_t>(n.fars.size());
            n.fars.push_back({r, a, b, r->s[k], r->s[e]});
            const double c_ = span / n.m;
            const auto to = [&](double v, double o) { return std::clamp(static_cast<int>(std::floor((v - o) / c_)), 0, n.m - 1); };
            for (int q = to(lz, z0); q <= to(hz, z0); ++q) for (int p = to(lx, x0); p <= to(hx, x0); ++p) {      // (only where it is near enough at all)
                const double mx = x0 + (p + 0.5) * c_, mz = z0 + (q + 0.5) * c_;
                if (std::hypot(mx - 0.5 * (a.x + b.x), mz - 0.5 * (a.z + b.z)) < kAlong + 0.5 * std::hypot(b.x - a.x, b.z - a.z) + 0.71 * c_) n.wide[static_cast<std::size_t>(q * n.m + p)].push_back(id);
            }
        }
        if (r->x1 < n.x0 || r->x0 > n.x1 || r->z1 < n.z0 || r->z0 > n.z1) continue;
        for (std::size_t k = 0; k + 1 < r->p.size(); ++k) {
            const D2 a = r->p[k], b = r->p[k + 1];
            const double lx = std::min(a.x, b.x) - 40.0, hx = std::max(a.x, b.x) + 40.0, lz = std::min(a.z, b.z) - 40.0, hz = std::max(a.z, b.z) + 40.0;
            if (hx < n.x0 || lx > n.x1 || hz < n.z0 || lz > n.z1) continue;
            const auto id = static_cast<std::uint16_t>(n.segs.size());
            n.segs.push_back({r, static_cast<int>(k)});
            const auto to = [&](double v, double o) { return std::clamp(static_cast<int>((v - o) / cell_), 0, n.n - 1); };
            for (int q = to(lz, n.z0); q <= to(hz, n.z0); ++q) for (int p = to(lx, n.x0); p <= to(hx, n.x0); ++p) n.bucket[static_cast<std::size_t>(q * n.n + p)].push_back(id);
        }
    }
    return n;
}

RoadNear Land::road(const Near& n, double x, double z) const {
    RoadNear best;
    if (n.n == 0) return best;
    const double cell_ = std::max(n.x1 - n.x0, n.z1 - n.z0) / n.n;
    const int p = std::clamp(static_cast<int>((x - n.x0) / cell_), 0, n.n - 1), q = std::clamp(static_cast<int>((z - n.z0) / cell_), 0, n.n - 1);
    for (const std::uint16_t id : n.bucket[static_cast<std::size_t>(q * n.n + p)]) {
        const Near::Seg& g = n.segs[id];
        const Road& r = *g.road;
        const auto k = static_cast<std::size_t>(g.k);
        const float ax = static_cast<float>(x - r.p[k].x), az = static_cast<float>(z - r.p[k].z), bx = static_cast<float>(r.p[k + 1].x - r.p[k].x), bz = static_cast<float>(r.p[k + 1].z - r.p[k].z);
        const float t = clampf((ax * bx + az * bz) / std::max(bx * bx + bz * bz, 1e-6f), 0.0f, 1.0f), dx = ax - bx * t, dz = az - bz * t, d = std::sqrt(dx * dx + dz * dz);
        if (d - r.half >= best.d - best.half) continue;
        best.d = d, best.half = r.half, best.y = lerp(r.y[k], r.y[k + 1], t), best.s = lerp(r.s[k], r.s[k + 1], t), best.lane = r.lane, best.yaw = std::atan2(bx, -bz), best.bridge = 1e9f;
        for (const Bridge& b : r.bridges) best.bridge = std::min(best.bridge, static_cast<float>(std::hypot(x - b.at.x, z - b.at.z)) - b.half);
    }
    return best;
}

float Land::height(const Near& n, double x, double z) const {
    float h = raw(x, z);
    if (n.cells.empty()) return h;
    if (h > 0.9f) {
        const float s_ = static_cast<float>(coast(x) - z);
        for (const auto& c : n.cells) {
            const Site& s = c->site;
            const float d = static_cast<float>(std::hypot(x - s.at.x, z - s.at.z)), r = s.radius;
            if (d < r * 1.35f) h = lerp(h, s.level + (h - s.level) * 0.18f, (1.0f - smoothstep(0.45f * r, 1.35f * r, d)) * smoothstep(12.0f, 55.0f, s_) * smoothstep(1.0f, 3.0f, h) * 0.72f);
        }
    }
    float rough = 1.0f;
    if (n.n) {
        const RoadNear r = road(n, x, z);
        if (r.d < 14.0f + r.half) {
            const float w = (1.0f - smoothstep(r.half + 0.6f, r.half + 11.0f, r.d)) * smoothstep(-1.0f, 7.0f, r.bridge) * smoothstep(0.2f, 1.6f, h);
            h = lerp(h, r.y, w), rough = 1.0f - 0.8f * w;
            const float rut = std::exp(-(r.d - 0.72f) * (r.d - 0.72f) * 9.0f) * (r.lane ? 0.5f : 1.0f);   // two ruts, and the verge a little higher
            h += w * (0.10f * smoothstep(r.half, r.half + 0.9f, r.d) - 0.055f * rut);
        }
    }
    for (const auto& c : n.cells) for (const Pond& p : c->ponds) {
        const float d = static_cast<float>(std::hypot(x - p.at.x, z - p.at.z)) * (1.0f + 0.10f * landNoise(x / 9.0, z / 9.0, seed_ ^ 51)) - p.r;
        if (d < 14.0f) h = lerp(h, p.level + (d < 0.0f ? std::max(d * 0.16f, -1.3f) : d * 0.22f), 1.0f - smoothstep(2.0f, 14.0f, d)), rough *= smoothstep(0.0f, 5.0f, d);
    }
    if (h > 0.4f) h += rough * (0.16f * landNoise(x / 6.5, z / 6.5, seed_ ^ 52) + 0.32f * landNoise(x / 23.0, z / 23.0, seed_ ^ 53));
    return h;
}

// Noise with no way of its own: each octave is turned by an angle that never comes round again, and the ground is bent before it is asked. Woods have no straight sides.
static float woodNoise(double x, double z, double size, std::uint64_t seed, int octaves) {
    const double wx = x + 0.42 * size * static_cast<double>(landNoise((x + 0.6 * z) / (0.71 * size), (z - 0.6 * x) / (0.71 * size), seed ^ 0xB1)) + 0.13 * size * static_cast<double>(landNoise((x - 1.3 * z) / (0.33 * size), (z + 1.3 * x) / (0.33 * size), seed ^ 0xB2));
    const double wz = z + 0.42 * size * static_cast<double>(landNoise((x - 0.8 * z) / (0.77 * size), (z + 0.8 * x) / (0.77 * size), seed ^ 0xB3)) + 0.13 * size * static_cast<double>(landNoise((x + 0.4 * z) / (0.29 * size), (z - 0.4 * x) / (0.29 * size), seed ^ 0xB4));
    float sum = 0.0f, a = 0.56f; double f = 1.0 / size, turn = 0.61;
    for (int k = 0; k < octaves; ++k, a *= 0.52f, f *= 2.07, turn += 2.399) { const double c = std::cos(turn), s = std::sin(turn); sum += a * landNoise((wx * c - wz * s) * f, (wx * s + wz * c) * f, seed + static_cast<std::uint64_t>(k) * 7u); }
    return sum;
}
float Land::wood(const Near& n, double x, double z, int octaves) const {
    float bias = -0.10f, clear = 1.0f;
    for (const auto& c : n.cells) {
        const Site& s = c->site;
        const float d = static_cast<float>(std::hypot(x - s.at.x, z - s.at.z));
        if (d > 1100.0f) continue;
        const float w = 1.0f - smoothstep(180.0f, 1050.0f, d);
        if (s.kind == Kind::Forest || s.kind == Kind::Ruins) bias += 0.95f * w;
        else if (s.kind == Kind::Harvest || s.kind == Kind::Meadow || s.kind == Kind::Mills || s.kind == Kind::Plateau || s.kind == Kind::Fields) bias -= 0.6f * w;
        if (s.kind == Kind::Ruins) clear *= smoothstep(22.0f, 46.0f, d);
        else if (s.kind != Kind::Forest) clear *= smoothstep(0.95f * s.radius, 1.5f * s.radius, d);
    }
    // Out in the mainland there are woods one walks through for hours; round the loop there are none so great.
    const float out = static_cast<float>(std::hypot(std::max(std::abs(x - 3750.0) - 3900.0, 0.0), std::max(std::abs(z + 2600.0) - 2900.0, 0.0)));
    bias += 1.15f * smoothstep(0.10f, 0.30f, woodNoise(x, z, 8200.0, seed_ ^ 63, 5)) * smoothstep(0.0f, 1400.0f, out);
    // Its edge winds and frays; it stands thick inside and thin outside; and here and there within it there is a glade, of no shape in particular.
    const float f = woodNoise(x, z, 760.0, seed_ ^ 61, octaves) + std::min(bias, 0.75f), shore = smoothstep(110.0f, 260.0f, inland(x, z)), open = f - 0.9f * (1.0f - clear) - 0.9f * (1.0f - shore);
    if (octaves < 6) return open;
    const float glade = woodNoise(x, z, 210.0, seed_ ^ 64, 4);
    return open - std::max(open - 0.12f, 0.0f) * smoothstep(0.24f, 0.36f, glade) * smoothstep(1.6f, 0.3f, bias - 0.6f);
}
float Land::forest(const Near& n, double x, double z) const { return smoothstep(0.155f, 0.27f, wood(n, x, z)); }
std::shared_ptr<const Land::Woods> Land::woods(int i, int j) const {
    {
        std::lock_guard<std::mutex> g(woodLock_);
        if (const auto f = woods_.find({i, j}); f != woods_.end()) return f->second;
    }
    constexpr int kM = 13, kN = 33 + 2 * kM;
    constexpr double kS = 16.0;
    constexpr float kMost = 200.0f;
    const double x0 = i * 512.0, z0 = j * 512.0;
    auto out = std::make_shared<Woods>();
    const Near n = near(x0 - kM * kS, z0 - kM * kS, x0 + 512.0 + kM * kS, z0 + 512.0 + kM * kS, false);
    std::vector<float> v(kN * kN);
    for (int b = 0; b < kN; ++b) for (int a = 0; a < kN; ++a) v[static_cast<std::size_t>(b * kN + a)] = wood(n, x0 + (a - kM) * kS, z0 + (b - kM) * kS, 5) - 0.10f;
    std::vector<Vec2> edge;           // where its outline crosses the lattice
    for (int b = 0; b < kN; ++b) for (int a = 0; a < kN; ++a) {
        const float o = v[static_cast<std::size_t>(b * kN + a)];
        if (a + 1 < kN) if (const float e = v[static_cast<std::size_t>(b * kN + a + 1)]; (o > 0.0f) != (e > 0.0f)) edge.push_back({static_cast<float>(a - kM) + o / (o - e), static_cast<float>(b - kM)});
        if (b + 1 < kN) if (const float e = v[static_cast<std::size_t>((b + 1) * kN + a)]; (o > 0.0f) != (e > 0.0f)) edge.push_back({static_cast<float>(a - kM), static_cast<float>(b - kM) + o / (o - e)});
    }
    for (int b = 0; b < 33; ++b) for (int a = 0; a < 33; ++a) {
        float best = 1e9f;
        for (const Vec2& e : edge) { const float dx = e.x - static_cast<float>(a), dz = e.y - static_cast<float>(b); best = std::min(best, dx * dx + dz * dz); }
        const float d = std::min(std::sqrt(best) * static_cast<float>(kS), kMost);
        out->d[b * 33 + a] = v[static_cast<std::size_t>((b + kM) * kN + a + kM)] > 0.0f ? -d : d;
    }
    std::lock_guard<std::mutex> g(woodLock_);
    if (woods_.size() > 8000) woods_.clear();      // (what is dropped comes back the same)
    return woods_.emplace(std::pair{i, j}, out).first->second;
}
float Land::toWood(double x, double z) const {
    const int i = static_cast<int>(std::floor(x / 512.0)), j = static_cast<int>(std::floor(z / 512.0));
    thread_local const Land* whose = nullptr;
    thread_local int li = 0, lj = 0;
    thread_local std::shared_ptr<const Woods> last;
    if (!last || whose != this || li != i || lj != j) last = woods(i, j), whose = this, li = i, lj = j;
    const float u = static_cast<float>(x / 16.0 - i * 32.0), v = static_cast<float>(z / 16.0 - j * 32.0);
    const int a = std::clamp(static_cast<int>(u), 0, 31), b = std::clamp(static_cast<int>(v), 0, 31);
    const float* d = last->d + b * 33 + a;
    return lerp(lerp(d[0], d[1], u - static_cast<float>(a)), lerp(d[33], d[34], u - static_cast<float>(a)), v - static_cast<float>(b));
}

// Fields run down to the roads: along each road, on both sides, strips that begin at its verge and end some two hundred metres back, whatever the way it winds; where
// two roads part, the fields between them end in a wedge. No road goes through one. Only behind these come fields that know of no road.
Parcel Land::parcel(const Near& n, double x, double z) const {
    Parcel out;
    double cx = x, cz = z;
    const Near::Far* by = nullptr;
    float d1 = 1e9f, d2 = 1e9f, along_ = 0.0f, hand = 1.0f;
    if (n.m) {
        const double c_ = std::max(n.x1 - n.x0, n.z1 - n.z0) - 84.0, w = c_ / n.m;      // (n's own margin is 42 m on each side)
        const int p = std::clamp(static_cast<int>(std::floor((x - n.x0 - 42.0) / w)), 0, n.m - 1), q = std::clamp(static_cast<int>(std::floor((z - n.z0 - 42.0) / w)), 0, n.m - 1);
        for (const std::uint16_t id : n.wide[static_cast<std::size_t>(q * n.m + p)]) {
            const Near::Far& f = n.fars[id];
            const float ax = static_cast<float>(x - f.a.x), az = static_cast<float>(z - f.a.z), bx = static_cast<float>(f.b.x - f.a.x), bz = static_cast<float>(f.b.z - f.a.z);
            const float t = clampf((ax * bx + az * bz) / std::max(bx * bx + bz * bz, 1e-6f), 0.0f, 1.0f), dx = ax - bx * t, dz = az - bz * t, d = std::sqrt(dx * dx + dz * dz);
            if (d < d1) {
                if (by && by->road != f.road) d2 = d1;
                d1 = d, by = &f, along_ = lerp(f.s0, f.s1, t), hand = bx * az - bz * ax > 0.0f ? 1.0f : -1.0f;
            } else if (by && by->road != f.road) d2 = std::min(d2, d);
        }
    }
    const std::uint64_t own = by ? hashCoord(seed_ ^ tag("ROWS"), by->road->from[0] * 7 + by->road->to[0], by->road->from[1] * 7 + by->road->to[1]) ^ (hand > 0.0f ? 0x55u : 0u) : 0u;
    const float deep = by ? 205.0f + 55.0f * landNoise(static_cast<double>(along_) / 240.0, 0.5, own) : 0.0f;
    float broad = 8.0f;
    const float wet = static_cast<float>(river(x, z, &broad)) - broad - 26.0f - 9.0f * landNoise(x / 60.0, z / 60.0, seed_ ^ 76), dw = n.far ? wet : std::min(toWood(x, z), wet), belt = 135.0f + 45.0f * landNoise(x / 310.0, z / 310.0, seed_ ^ 75);
    if (dw < belt && dw < d1) {          // nearer to a wood than to a road: its own ring of fields, each ending at the bushes
        constexpr double kSeed = 165.0;
        const double u = (x * 0.788 + z * 0.616) / kSeed, v = (z * 0.788 - x * 0.616) / kSeed;
        double b1 = 1e9, b2 = 1e9; Vec2 p1{0, 0}, p2{0, 0}; std::uint64_t id = 0;
        for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) {
            const auto i = static_cast<std::int32_t>(std::floor(u)) + a, j = static_cast<std::int32_t>(std::floor(v)) + b;
            const std::uint64_t h = hashCoord(seed_ ^ tag("RING"), i, j);
            const double px = i + 0.12 + 0.76 * static_cast<double>(hashUnit(h)) - u, pz = j + 0.12 + 0.76 * static_cast<double>(hashUnit(h ^ 5)) - v, d = px * px + pz * pz;
            const Vec2 q{static_cast<float>(px), static_cast<float>(pz)};
            if (d < b1) b2 = b1, p2 = p1, b1 = d, p1 = q, id = h; else if (d < b2) b2 = d, p2 = q;
        }
        out.id = hashCombine(id, 77u);
        out.blockEdge = std::min({dw + 1.5f, belt - dw, d1 - dw});
        out.edge = std::min(out.blockEdge, static_cast<float>((b2 - b1) * kSeed) / std::max(2.0f * length(p2 - p1), 1e-3f));
        cx = x + (static_cast<double>(p1.x) * 0.788 - static_cast<double>(p1.y) * 0.616) * kSeed, cz = z + (static_cast<double>(p1.x) * 0.616 + static_cast<double>(p1.y) * 0.788) * kSeed;
        out.yaw = hashUnit(id ^ 9) * kPi;
    } else if (by && d1 < deep) {
        constexpr float kWide = 105.0f;
        const auto line = [&](int k) { return (static_cast<float>(k) + 0.72f * (hashUnit(own ^ static_cast<std::uint64_t>(k + 4000)) - 0.5f)) * kWide; };
        const float bent = along_ + 9.0f * landNoise(static_cast<double>(along_) / 70.0, static_cast<double>(d1) / 90.0, own ^ 9);      // (nobody's balk is quite straight)
        int k = static_cast<int>(std::floor(bent / kWide));
        if (bent < line(k)) --k; else if (bent >= line(k + 1)) ++k;
        const std::uint64_t strip = hashCombine(own, static_cast<std::uint64_t>(k + 9000));
        const float cut = hashUnit(strip ^ 3) < 0.4f ? deep * (0.40f + 0.25f * hashUnit(strip ^ 4)) : 1e6f;       // some are two, one behind the other
        out.id = hashCombine(strip, d1 > cut ? 2u : 1u);
        out.blockEdge = std::min({deep - d1, 1.1f * (d2 - d1), dw < belt ? dw - d1 : 1e6f});
        out.edge = std::min({bent - line(k), line(k + 1) - bent, out.blockEdge, std::abs(d1 - cut)});
        float yaw = 0.0f;
        const D2 at_ = by->road->at(clampf(0.5f * (line(k) + line(k + 1)), 0.0f, by->road->length()), &yaw);
        const double off = static_cast<double>(hand * (d1 > cut ? 0.5f * (cut + deep) : 0.5f * std::min(cut, deep)));
        cx = at_.x + std::cos(yaw) * off, cz = at_.z + std::sin(yaw) * off;
        out.yaw = std::atan2(static_cast<float>(by->b.x - by->a.x), static_cast<float>(by->a.z - by->b.z)) + kPi * 0.5f;
    } else {
        const double wx = x + 105.0 * static_cast<double>(landNoise(x / 590.0, z / 590.0, seed_ ^ 71)), wz = z + 105.0 * static_cast<double>(landNoise(x / 590.0, z / 590.0, seed_ ^ 72));
        constexpr double kC = 0.9553, kS = 0.2955, kU = 440.0, kV = 330.0;
        const double u = wx * kC + wz * kS, v = -wx * kS + wz * kC;
        const double bu = std::floor(u / kU), bv = std::floor(v / kV), fu = u - bu * kU, fv = v - bv * kV;
        const std::uint64_t b = hashCoord(seed_ ^ tag("BLOK"), static_cast<std::int32_t>(bu), static_cast<std::int32_t>(bv));
        out.blockEdge = static_cast<float>(std::min({fu, kU - fu, fv, kV - fv}));
        if (by) out.blockEdge = std::min(out.blockEdge, d1 - deep);
        out.blockEdge = std::min(out.blockEdge, dw - belt);
        const bool along = hashUnit(b) < 0.5f;                       // which way its strips run
        const double whole = along ? kV : kU, f = along ? fv : fu;
        const int many = 3 + static_cast<int>(hashUnit(b ^ 1) * 3.99f);
        double at = 0.0, next = 0.0, sum = 0.0;
        double wide[8];
        for (int k = 0; k < many; ++k) wide[k] = 0.6 + static_cast<double>(hashUnit(b ^ static_cast<std::uint64_t>(k + 10))), sum += wide[k];
        int k = 0;
        for (; k < many; ++k) { next = at + wide[k] / sum * whole; if (f < next || k == many - 1) break; at = next; }
        out.edge = std::min(static_cast<float>(std::min(f - at, next - f)), out.blockEdge);
        out.id = hashCombine(b, static_cast<std::uint64_t>(k + 1));
        out.yaw = (along ? kPi * 0.5f : 0.0f) + 0.30f;
        const double cu = along ? (bu + 0.5) * kU : bu * kU + 0.5 * (at + next), cv = along ? bv * kV + 0.5 * (at + next) : (bv + 0.5) * kV;
        cx = cu * kC - cv * kS, cz = cu * kS + cv * kC;
    }
    out.fork = d1 + d2;
    // What is on it goes by what lies about its middle.
    float much = 0.55f * landFbm(cx / 1300.0, cz / 1300.0, seed_ ^ 73, 2) + 0.18f;
    const float r = hashUnit(out.id);
    Crop crop = r < 0.30f ? Crop::Wheat : r < 0.42f ? Crop::Rye : r < 0.57f ? Crop::Sunflower : r < 0.64f ? Crop::Flax : r < 0.74f ? Crop::Barley : r < 0.78f ? Crop::Plough : r < 0.84f ? Crop::Clover : r < 0.90f ? Crop::Buckwheat : r < 0.96f ? Crop::Bloom : Crop::Meadow;
    for (const auto& c : n.cells) {
        const Site& s = c->site;
        const float d = static_cast<float>(std::hypot(cx - s.at.x, cz - s.at.z)), w = 1.0f - smoothstep(150.0f, 900.0f, d);
        if (w <= 0.0f) continue;
        switch (s.kind) {
            case Kind::Harvest: much += 1.2f * w; if (d < 640.0f) crop = r < 0.80f ? Crop::Wheat : Crop::Rye; break;
            case Kind::Mills: much += 0.8f * w; if (d < 520.0f) crop = r < 0.55f ? Crop::Sunflower : r < 0.8f ? Crop::Wheat : Crop::Buckwheat; break;
            case Kind::Fields: much += 0.9f * w; if (d < 600.0f) crop = r < 0.45f ? Crop::Rye : r < 0.70f ? Crop::Flax : r < 0.85f ? Crop::Wheat : Crop::Barley; break;
            case Kind::Village: case Kind::Khutir: case Kind::Farm: much += 0.75f * w; if (d < 620.0f && r < 0.55f) crop = Crop::Wheat; break;
            case Kind::Meadow: case Kind::Plateau: case Kind::Forest: case Kind::Ruins: case Kind::Cliffs: case Kind::Lighthouse: much -= 1.4f * w; break;
            default: break;
        }
    }
    if (much > 0.12f) out.crop = crop;
    else if (much > -0.25f) out.crop = r < 0.34f ? Crop::Bloom : r < 0.72f ? Crop::Meadow : Crop::None;      // strips of flowers, strips of grass left for hay
    return out;
}

void Land::ground(const Near& n, double x, double z, float h, float slope, Ground& o) const {
    const float big = landFbm(x / 310.0, z / 310.0, seed_ ^ 81, 2), mid = landNoise(x / 37.0, z / 37.0, seed_ ^ 82), fine = landNoise(x / 4.3, z / 4.3, seed_ ^ 83);
    const float s = inland(x, z), high = s < 260.0f ? cliff(x) : 0.0f;
    const Vec3 fresh{0.088f, 0.128f, 0.036f}, olive{0.135f, 0.142f, 0.052f}, dry{0.225f, 0.190f, 0.088f};
    const float parched = smoothstep(-0.25f, 0.65f, big + 0.35f * mid + 0.22f * smoothstep(300.0f, 60.0f, s));
    Vec3 c = lerp(lerp(fresh, olive, smoothstep(-0.6f, 0.3f, big + 0.3f * mid)), dry, 0.62f * parched);
    c = c * (0.90f + 0.16f * fine);
    // Flowers: where nobody mows.
    float bloom = smoothstep(0.02f, 0.55f, landFbm(x / 150.0, z / 150.0, seed_ ^ 84, 2) + 0.10f), town = 0.0f;
    for (const auto& k : n.cells) {
        const Site& p = k->site;
        const float d = static_cast<float>(std::hypot(x - p.at.x, z - p.at.z));
        if (p.kind == Kind::Meadow) bloom = std::max(bloom, 1.0f - smoothstep(200.0f, 620.0f, d));
        if (p.kind == Kind::Village || p.kind == Kind::Harbour || p.kind == Kind::Farm || p.kind == Kind::Church || p.kind == Kind::Khutir) town = std::max(town, 1.0f - smoothstep(0.75f * p.radius, 1.1f * p.radius, d * (1.0f + 0.30f * landNoise(x / 95.0, z / 95.0, seed_ ^ 85) + 0.10f * landNoise(x / 24.0, z / 24.0, seed_ ^ 86))));
    }
    o.village = town, bloom *= 1.0f - 0.8f * town;
    const RoadNear r = road(n, x, z);
    const float verge = r.d - r.half;
    const float wild = wood(n, x, z);
    o.forest = smoothstep(0.155f, 0.27f, wild) * smoothstep(3.0f, 8.0f, verge);
    o.fringe = smoothstep(0.05f, 0.11f, wild) * (1.0f - smoothstep(0.17f, 0.24f, wild)) * smoothstep(1.0f, 3.0f, verge);
    float half = 8.0f;
    const float water = static_cast<float>(std::abs(river(x, z, &half))) - half;
    if (s > 125.0f && town < 0.12f && o.forest < 0.25f && verge > 2.4f && slope < 0.36f && water > 14.0f && h > 1.3f) {
        o.parcel = parcel(n, x, z);
        if (o.parcel.fork < 46.0f) o.parcel.crop = Crop::None, town = std::max(town, 0.8f * (1.0f - smoothstep(18.0f, 46.0f, o.parcel.fork)));   // where roads part people stop: nothing is sown there
        if (o.parcel.edge < 1.4f || o.parcel.blockEdge < 3.2f || o.fringe > 0.35f) o.parcel.crop = Crop::None;
    }
    const float row = 0.5f + 0.5f * mid;
    switch (o.parcel.crop) {
        case Crop::Wheat: c = lerp(Vec3{0.400f, 0.285f, 0.112f}, Vec3{0.335f, 0.235f, 0.090f}, row), o.crop = 1.0f, bloom *= 0.12f; break;
        case Crop::Rye: c = lerp(Vec3{0.330f, 0.262f, 0.135f}, Vec3{0.285f, 0.235f, 0.110f}, row), o.crop = 1.0f, bloom *= 0.25f; break;
        case Crop::Barley: c = lerp(Vec3{0.215f, 0.232f, 0.085f}, Vec3{0.270f, 0.240f, 0.100f}, row), o.crop = 0.8f, bloom *= 0.12f; break;
        case Crop::Sunflower: c = lerp(Vec3{0.255f, 0.205f, 0.035f}, Vec3{0.160f, 0.165f, 0.036f}, row), o.crop = 0.9f, bloom = 0.0f; break;
        case Crop::Flax: c = lerp(Vec3{0.135f, 0.170f, 0.190f}, Vec3{0.110f, 0.150f, 0.095f}, row), o.crop = 0.6f, bloom = 0.0f; break;
        case Crop::Buckwheat: c = lerp(Vec3{0.330f, 0.285f, 0.235f}, Vec3{0.210f, 0.190f, 0.110f}, row), o.crop = 0.5f, bloom = 0.0f; break;
        case Crop::Plough: c = lerp(Vec3{0.098f, 0.066f, 0.044f}, Vec3{0.125f, 0.086f, 0.058f}, row), o.crop = 0.05f, bloom = 0.0f; break;
        case Crop::Clover: c = lerp(Vec3{0.105f, 0.140f, 0.052f}, Vec3{0.150f, 0.130f, 0.090f}, row * 0.6f), o.crop = 0.35f; break;
        case Crop::Meadow: c = lerp(Vec3{0.120f, 0.150f, 0.045f}, Vec3{0.165f, 0.165f, 0.062f}, row), o.crop = 0.3f, bloom *= 0.3f; break;
        case Crop::Bloom: c = lerp(Vec3{0.175f, 0.120f, 0.060f}, Vec3{0.110f, 0.130f, 0.075f}, row), o.crop = 0.3f, bloom = 1.0f; break;
        case Crop::None: break;
    }
    if (o.fringe > 0.0f && o.parcel.crop == Crop::None) c = lerp(c, lerp(Vec3{0.070f, 0.098f, 0.030f}, Vec3{0.105f, 0.120f, 0.042f}, 0.5f + 0.5f * mid + 0.3f * fine), 0.8f * o.fringe);
    if (o.forest > 0.0f) c = lerp(c, Vec3{0.066f, 0.062f, 0.028f} * (0.9f + 0.35f * mid), 0.85f * o.forest), bloom *= 1.0f - o.forest;
    // The shore: sand and pebbles low down, rock where it is steep.
    const float beach = s < 130.0f || water < 8.0f ? 1.0f - smoothstep(0.7f, 2.3f + 0.5f * mid, h - 0.5f * fine * 0.3f) : 0.0f;
    if (beach > 0.0f) {
        const Vec3 sand = lerp(Vec3{0.345f, 0.285f, 0.195f}, Vec3{0.235f, 0.205f, 0.160f}, smoothstep(-0.2f, 0.5f, mid + (high > 9.0f ? 0.6f : 0.0f)));
        c = lerp(c, water < 8.0f && s > 130.0f ? Vec3{0.120f, 0.098f, 0.062f} : sand, beach), o.sand = beach, bloom *= 1.0f - beach;
    }
    if (h < 0.0f) c = c * lerp(1.0f, 0.45f, smoothstep(0.0f, -6.0f, h));
    for (const auto& k : n.cells) for (const Pond& p : k->ponds) if (const float d = static_cast<float>(std::hypot(x - p.at.x, z - p.at.z)) - p.r; d < 1.5f) c = lerp(c, Vec3{0.085f, 0.068f, 0.042f}, 1.0f - smoothstep(-1.0f, 1.5f, d)), bloom = 0.0f;
    // The road: dust, two ruts, grass between them where few go.
    if (verge < 3.0f && r.bridge > -2.0f) {
        const float ragged = 0.35f * fine + 0.25f * mid, w = 1.0f - smoothstep(-0.55f, 0.55f, verge + ragged);
        const float middle = std::exp(-r.d * r.d * 7.0f) * (r.lane ? 0.75f : 0.55f) * smoothstep(-0.5f, 0.4f, mid + 0.4f * fine) * (1.0f - 0.7f * town);
        const float bare = w * (1.0f - middle);
        c = lerp(c, lerp(Vec3{0.235f, 0.172f, 0.112f}, Vec3{0.180f, 0.130f, 0.084f}, smoothstep(-0.5f, 0.6f, mid + 0.5f * fine)), bare);
        o.road = bare, bloom *= 1.0f - w;
        o.crop *= 1.0f - w;
    }
    if (town > 0.0f && o.road < 0.6f) c = lerp(c, Vec3{0.205f, 0.160f, 0.100f}, 0.30f * town * smoothstep(0.0f, 0.6f, mid + 0.4f * fine));   // trodden yards
    o.flowers = saturate(bloom) * smoothstep(1.2f, 3.0f, h);
    o.tint = c;
}

}  // namespace lany
