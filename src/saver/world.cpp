#include "world/neck.hpp"
#include "world/ornament.hpp"
#include "world.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <unordered_map>

#include "core/jobs.hpp"
#include "core/log.hpp"
#include "world/creature.hpp"
#include "world/human.hpp"
#include "core/rng.hpp"

using namespace mc;

namespace lany {
namespace {

constexpr double kHourLong = 75.0;           // seconds
constexpr float kPace = 1.42f, kRun = 4.6f, kEyes = 1.66f;
constexpr double kPlaces = 8;

Xf at(Vec3 o, float yaw, float pitch = 0.0f, float roll = 0.0f) { const Basis b = basisFromYawPitchRoll(yaw, pitch, roll); Xf x; x.x = b.x, x.y = b.y, x.z = b.z, x.o = o; return x; }
D2 go(D2 p, float yaw, float ahead, float right = 0.0f) { const double s = std::sin(yaw), c = std::cos(yaw); return {p.x + s * static_cast<double>(ahead) + c * static_cast<double>(right), p.z - c * static_cast<double>(ahead) + s * static_cast<double>(right)}; }
float apart(D2 a, D2 b) { return static_cast<float>(std::hypot(a.x - b.x, a.z - b.z)); }
float yawTo(D2 a, D2 b) { return std::atan2(static_cast<float>(b.x - a.x), static_cast<float>(a.z - b.z)); }
float unitOf(std::uint64_t seed, int k) { return hashUnit(hashCombine(seed, static_cast<std::uint64_t>(k) + 101u)); }
double wrapTo(double v, double n) { const double m = std::fmod(v, n); return m < 0.0 ? m + n : m; }

// One foot after the other: how far along its cycle, how long a step; each foot stands still on the ground while it bears.
void stepOf(float cycle, float stride, float lift, Vec3& foot, float& tip) {
    const float t = fract(cycle), s = 0.6f * stride;
    if (t < 0.6f) { const float u = t / 0.6f; foot.z += (u - 0.5f) * s, tip = u > 0.75f ? -(u - 0.75f) * 2.4f : 0.0f; if (u > 0.75f) foot.y += (u - 0.75f) * 0.20f; }
    else { const float u = (t - 0.6f) / 0.4f, e = u * u * (3.0f - 2.0f * u); foot.z += (0.5f - e) * s, foot.y += lift * std::sin(u * kPi) + 0.05f * (1.0f - u) * (1.0f - u), tip = -0.6f * (1.0f - u) + 0.30f * u * std::sin(u * kPi); }
}
struct Going { float along, face; };        // there and back: metres from the middle, and the turn (0 there, pi back)
Going thereAndBack(double t, float speed, float room) {
    const double leg = std::max(2.0f * room / speed, 4.0f), u = wrapTo(t, 2.0 * leg);
    const bool back = u >= leg;
    const float w = static_cast<float>(back ? u - leg : u), f = w / static_cast<float>(leg), turn = smoothstep(0.0f, 1.3f, w);
    return {(back ? 1.0f - 2.0f * f : 2.0f * f - 1.0f) * room, (back ? 0.0f : kPi) + kPi * turn};
}
double bursts(double t, double every, float moves) { const double n = std::floor(t / every), f = t / every - n; return every * (n + static_cast<double>(smoothstep(1.0f - moves, 1.0f, static_cast<float>(f)))); }
Vec2 stroll(std::uint64_t seed, double t, float room, float speed, float* yaw) {
    const double a = static_cast<double>(speed / std::max(room, 0.5f)), p0 = static_cast<double>(unitOf(seed, 1) * kTau), p1 = static_cast<double>(unitOf(seed, 2) * kTau), p2 = static_cast<double>(unitOf(seed, 3) * kTau), p3 = static_cast<double>(unitOf(seed, 4) * kTau);
    const double x = 0.62 * std::sin(a * t + p0) + 0.38 * std::sin(a * 1.73 * t + p1), z = 0.62 * std::cos(a * 0.91 * t + p2) + 0.38 * std::sin(a * 1.57 * t + p3);
    const double dx = 0.62 * std::cos(a * t + p0) + 0.38 * 1.73 * std::cos(a * 1.73 * t + p1), dz = -0.62 * 0.91 * std::sin(a * 0.91 * t + p2) + 0.38 * 1.57 * std::cos(a * 1.57 * t + p3);
    if (yaw) *yaw = static_cast<float>(std::atan2(dx, -dz));
    return {static_cast<float>(x) * room * 0.7f, static_cast<float>(z) * room * 0.7f};
}

struct Body {                                // what can be pushed, lifted, thrown; it floats if it is of wood
    std::uint64_t key = 0;
    int model = 0;
    D2 p; double y = 0;
    Quat q;
    Vec3 v, w, half{0.3f, 0.3f, 0.3f};
    float weight = 10.0f, dense = 0.5f, still = 0.0f, grip = 0.6f;
    bool round = false, sleeps = true, moved = false;
};
struct SoulNow { bool here = true, known = false, met = false; HumanProfile who; std::shared_ptr<const Road> road; float s0 = 0.0f; };

}  // namespace

struct World::Impl {
    std::unique_ptr<Land> land;
    Library lib;
    std::unique_ptr<Places> places;
    std::unique_ptr<Renderer> renderer;
    std::atomic<float> ready{0.0f};

    // hours and weather
    double time = 0.0, day = 16.4 / 24.0, ahead = 0.0;
    float rain = 0.0f, cover = 0.2f, wet = 0.0f, wind = 1.0f, setRain = -1.0f, setCover = -1.0f;
    Light light;

    // the walk
    std::vector<D2> way; std::vector<double> wayS; std::vector<std::pair<double, int>> stops;     // the loop, metres, and where its places are
    double along = 0.0;
    D2 me; double y = 0.0;
    float yaw = 0.0f, vy = 0.0f, pace = 0.0f, cycle = 0.0f, handled = 99.0f, waits = 0.0f, looksTo = 0.0f, looksUp = 0.0f, landed = 0.0f;
    Vec2 v{0, 0};
    bool grounded = true, swims = false, itself = true, own = false;      // itself: the walk goes on; own: through his own eyes
    D2 dog; double dogY = 0.0; float dogTilt = 0.0f, dogYaw = 0.0f, dogCycle = 0.0f, dogPace = 0.0f;
    struct Cart { D2 p; double y = 0; float yaw = 0, speed = 0, pitch = 0, roll = 0, steer = 0, wheel = 0; bool there = false, ridden = false; } cart;
    int held = -1;                                                     // a body in his hands
    std::vector<Body> bodies;
    std::unordered_map<std::uint64_t, Body> kept;                      // where they were left

    // cameras
    Mode mode = Mode::Walk;
    int cam = 1, cuts = 0;
    D2 eye; double eyeY = 0.0;
    float camYaw = 0.0f, camPitch = -0.06f, dist = 3.7f, distNow = 3.7f, flySpeed = 9.0f, fly = 0.0f, idle = 0.0f, shotTime = 0.0f, sway = 0.0f;
    Vec3 flyV;
    int shot = 0;
    float fade = 1.0f; int fading = 0;                                 // 1 going dark, 2 waiting there
    std::function<void()> after;
    float share = 1.0f, waited = 0.0f;
    bool settleNow = true;
    Looks last[2]; int lastN = 0;

    // what is near
    std::shared_ptr<Land::Near> local; D2 localAt{1e18, 1e18};
    std::shared_ptr<std::atomic<bool>> coming;
    std::shared_ptr<Land::Near> came; std::mutex cameLock; D2 cameAt; bool cameNew = false;
    std::unordered_map<const Block*, std::vector<SoulNow>> souls;
    std::unordered_map<const Block*, std::vector<std::shared_ptr<const Road>>> beastRoads;
    Scene scene;
    Cues heard;
    float bellClock = 0.0f;

    // ---- the ground, and what stands on it ----
    void nearby(D2 c, bool now) {
        { std::lock_guard<std::mutex> l(cameLock); if (cameNew) local = came, localAt = cameAt, cameNew = false; }
        const float d = apart(c, localAt);
        const auto make = [this](D2 q) { return std::make_shared<Land::Near>(land->near(q.x - 420.0, q.z - 420.0, q.x + 420.0, q.z + 420.0)); };
        if (now || d > 330.0f || !local) { if (d > 1.0f) local = make(c), localAt = c; return; }
        if (d > 90.0f && !(coming && *coming)) {
            coming = std::make_shared<std::atomic<bool>>(true);
            JobPool::instance().submit([this, c, make, flag = coming] { auto n = make(c); { std::lock_guard<std::mutex> l(cameLock); came = std::move(n), cameAt = c, cameNew = true; } *flag = false; });
        }
    }
    bool within(D2 p) const { return local && std::abs(p.x - localAt.x) < 415.0 && std::abs(p.z - localAt.z) < 415.0; }
    float ground(D2 p) const {
        if (within(p)) return land->height(*local, p.x, p.z);
        const auto n = land->near(p.x - 2.0, p.z - 2.0, p.x + 2.0, p.z + 2.0);
        return land->height(n, p.x, p.z);
    }
    float water(D2 p) const {               // how high it stands there; the sea and the rivers at 0
        const int i = Land::cellI(p.x), j = land->cellJ(p.x, p.z);
        for (int a = -1; a <= 1; ++a) for (int b = std::max(j - 1, 0); b <= j + 1; ++b) for (const Pond& q : land->cell(i + a, b)->ponds) if (apart(p, q.at) < q.r * 1.1f) return q.level;
        return 0.0f;
    }
    template <class F> void solids(D2 p, float far_, const F& f) const {      // each thing that stops one: itself, its turn, where p is in its frame (metres)
        for (const auto& b : renderer->around(p.x, p.z, static_cast<double>(far_) + 16.0)) {
            const float bx = static_cast<float>(p.x - b->i * kBlock), bz = static_cast<float>(p.z - b->j * kBlock);
            for (const std::uint16_t k : b->hard) {
                const Thing& t = b->things[k];
                const Model& m = lib.all[t.model];
                const float dx = bx - t.at.x, dz = bz - t.at.z, r = m.radius * std::max({t.grow.x, std::min(t.grow.z, 40.0f)}) + far_;
                if (dx * dx + dz * dz > r * r) continue;
                const Basis q = basisFromQuat({static_cast<float>(t.turn[0]) / 32767.0f, static_cast<float>(t.turn[1]) / 32767.0f, static_cast<float>(t.turn[2]) / 32767.0f, static_cast<float>(t.turn[3]) / 32767.0f});
                f(t, m, q, Vec3{dx * q.x.x + dz * q.x.z, 0.0f, dx * q.z.x + dz * q.z.z});
            }
        }
    }
    float deck(const Thing& t, Vec3 q) const {      // a bridge's or a pier's boards, or -1e9
        const int m = t.model;
        if (m == lib.pier.first) return std::abs(q.x) < 1.25f && std::abs(q.z) < 3.05f ? t.at.y : -1e9f;
        if (m == lib.bridge.first || m == lib.woodBridge.first) { const float z = q.z / t.grow.z; return std::abs(q.x) < 2.0f * t.grow.x && std::abs(z) < 1.0f ? t.at.y + (1.25f * (1.0f - z * z) + 0.04f) * t.grow.y : -1e9f; }
        return -1e9f;
    }
    float deckAt(D2 p) const { float h = -1e9f; solids(p, 0.0f, [&](const Thing& t, const Model&, const Basis&, Vec3 q) { h = std::max(h, deck(t, q)); }); return h; }
    float path(D2 p) const { return std::max(ground(p), deckAt(p)); }                          // for those who keep to the roads
    float floorAt(D2 p, float feet, bool* boards = nullptr) const {
        float h = ground(p);
        solids(p, 0.0f, [&](const Thing& t, const Model& m, const Basis&, Vec3 q) {
            const float d = deck(t, q);
            if (d > h && d < feet + 1.0f) { h = d; if (boards) *boards = true; }
            for (const Solid& s : m.solids) {
                const float top = t.at.y + (s.at.y + s.half.y) * t.grow.y;
                if (top <= h || top > feet + 0.52f) continue;
                const Vec3 e{q.x - s.at.x * t.grow.x, 0, q.z - s.at.z * t.grow.z};
                const float c = std::cos(s.yaw), n = std::sin(s.yaw), x = e.x * c + e.z * n, z = e.z * c - e.x * n;
                if (s.round ? x * x + z * z < s.half.x * s.half.x * t.grow.x * t.grow.x : std::abs(x) < s.half.x * t.grow.x && std::abs(z) < s.half.z * t.grow.z) h = top;
            }
        });
        return h;
    }
    // Out of whatever one stands in, sideways. Returns whether anything was met.
    bool pushOut(D2& p, float feet, float r, float tall) const {
        bool met = false;
        for (int turn = 0; turn < 2; ++turn) {
            Vec2 by{0, 0};
            solids(p, r, [&](const Thing& t, const Model& m, const Basis& b, Vec3 q) {
                if ((t.model == lib.bridge.first || t.model == lib.woodBridge.first) && std::abs(q.z) < t.grow.z) {      // its walls, or its rails
                    const float w = 2.0f * t.grow.x - r, z = q.z / t.grow.z, dk = t.at.y + 1.25f * (1.0f - z * z);
                    if (feet > dk - 0.6f && std::abs(q.x) > w && std::abs(q.x) < w + 0.9f) { const float o = (q.x > 0 ? w : -w) - q.x; by.x += b.x.x * o, by.y += b.x.z * o, met = true; }
                }
                for (const Solid& s : m.solids) {
                    if (t.at.y + (s.at.y + s.half.y) * t.grow.y <= feet + 0.5f || t.at.y + (s.at.y - s.half.y) * t.grow.y > feet + tall) continue;
                    const Vec3 e{q.x - s.at.x * t.grow.x, 0, q.z - s.at.z * t.grow.z};
                    const float c = std::cos(s.yaw), n = std::sin(s.yaw), x = e.x * c + e.z * n, z = e.z * c - e.x * n, hx = s.half.x * t.grow.x, hz = s.half.z * t.grow.z;
                    float ox = 0.0f, oz = 0.0f;
                    if (s.round) { const float l = std::hypot(x, z), o = hx + r - l; if (o <= 0.0f) continue; ox = l > 1e-3f ? x / l * o : o, oz = l > 1e-3f ? z / l * o : 0.0f; }
                    else {
                        const float nx = clampf(x, -hx, hx), nz = clampf(z, -hz, hz), dx = x - nx, dz = z - nz, l = std::hypot(dx, dz);
                        if (l >= r) continue;
                        if (l > 1e-4f) ox = dx / l * (r - l), oz = dz / l * (r - l);
                        else if (hx - std::abs(x) < hz - std::abs(z)) ox = (x > 0 ? 1.0f : -1.0f) * (hx - std::abs(x) + r); else oz = (z > 0 ? 1.0f : -1.0f) * (hz - std::abs(z) + r);
                    }
                    const float lx = ox * c - oz * n, lz = oz * c + ox * n;
                    by.x += b.x.x * lx + b.z.x * lz, by.y += b.x.z * lx + b.z.z * lz, met = true;
                }
            });
            if (by.x == 0.0f && by.y == 0.0f) break;
            const float l = length(by); if (l > 0.8f) by = by * (0.8f / l);
            p.x += static_cast<double>(by.x), p.z += static_cast<double>(by.y);
        }
        return met;
    }

    // ---- the hours ----
    void hours(float dt) {
        if (ahead > 0.0) { const double go_ = std::min(ahead, static_cast<double>(dt) * 0.55 * std::min(1.0, 0.15 + 1.2 * ahead)); ahead -= go_, day += go_ / 24.0, time += go_ * 12.0; }
        day += static_cast<double>(dt) / kHourLong / 24.0;
        const double hour = (day - std::floor(day)) * 24.0;
        // the weather: a throw of the dice for every five hours, each growing out of the last
        const double w = day * 24.0 / 5.0; const auto n = static_cast<std::int64_t>(std::floor(w));
        const auto fair = [](std::int64_t k) { return k <= 3 ? 0.30f : hashUnit(static_cast<std::uint64_t>(k) * 977u + 5u); };
        const float t = smoothstep(0.55f, 1.0f, static_cast<float>(w - std::floor(w))), g = lerp(fair(n), fair(n + 1), t);
        cover = setCover >= 0.0f ? setCover : 0.12f + 0.32f * g + 0.55f * smoothstep(0.80f, 0.95f, g), rain = setRain >= 0.0f ? setRain : smoothstep(0.90f, 0.97f, g);
        wet += (rain > 0.02f ? std::min(rain * 1.5f, 1.0f) - wet : -wet) * (1.0f - std::exp(-dt / (rain > wet ? 25.0f : 150.0f)));
        wind = 0.75f + 0.35f * static_cast<float>(std::sin(time * 0.011) * std::sin(time * 0.0043 + 1.0)) + 0.6f * rain;
        Light& l = light;
        l.hour = static_cast<float>(hour), l.cover = cover, l.rain = rain, l.wet = wet, l.wind = wind;
        const float lat = 48.0f * kDegree, dec = 12.0f * kDegree;
        const auto of = [&](float h, float d) { return normalize(Vec3{-std::cos(d) * std::sin(h), std::sin(lat) * std::sin(d) + std::cos(lat) * std::cos(d) * std::cos(h), std::sin(lat) * std::cos(d) * std::cos(h) - std::cos(lat) * std::sin(d)}); };
        const float turn = static_cast<float>((hour - 12.7) * 15.0) * kDegree;
        const Vec3 sun = of(turn, dec), moon = of(turn + 2.75f, 6.0f * kDegree);
        l.pole = {0.0f, std::sin(lat), -std::cos(lat)}, l.wheel = static_cast<float>(wrapTo(day * 1.0027 * 6.283185307, 6.283185307)), l.moon = moon;
        const float a = sun.y;
        l.night = smoothstep(0.06f, -0.20f, a);
        struct Key { float a; Vec3 high, low; };
        static const Key keys[] = {{-0.30f, {0.0170f, 0.0285f, 0.0580f}, {0.0340f, 0.0490f, 0.0780f}}, {-0.13f, {0.022f, 0.042f, 0.098f}, {0.100f, 0.090f, 0.110f}}, {-0.03f, {0.066f, 0.110f, 0.215f}, {0.390f, 0.245f, 0.170f}}, {0.06f, {0.110f, 0.185f, 0.345f}, {0.640f, 0.450f, 0.300f}}, {0.20f, {0.150f, 0.262f, 0.480f}, {0.700f, 0.600f, 0.470f}}, {0.50f, {0.155f, 0.300f, 0.590f}, {0.620f, 0.680f, 0.720f}}, {1.0f, {0.150f, 0.300f, 0.610f}, {0.590f, 0.680f, 0.750f}}};
        l.high = keys[0].high, l.low = keys[0].low;
        for (int k = 0; k + 1 < 7; ++k) if (a >= keys[k].a) { const float f = smoothstep(keys[k].a, keys[k + 1].a, a); l.high = lerp(keys[k].high, keys[k + 1].high, f), l.low = lerp(keys[k].low, keys[k + 1].low, f); }
        const float mass = 1.0f / (std::max(a, 0.0f) + 0.15f * std::pow(std::max(std::asin(clampf(a, -1.0f, 1.0f)) / kDegree, 0.0f) + 3.885f, -1.253f));
        const Vec3 through{std::exp(-0.050f * mass), std::exp(-0.105f * mass), std::exp(-0.215f * mass)};
        const float grey = smoothstep(0.45f, 0.95f, cover), over = 1.0f - 0.80f * grey;
        if (a > -0.045f) l.sun = sun, l.colour = through * (3.35f * smoothstep(-0.03f, 0.10f, a) * over), l.sunIs = smoothstep(0.75f, 0.4f, cover);
        else l.sun = moon.y > 0.03f ? moon : normalize(Vec3{0.3f, 0.8f, 0.4f}), l.colour = Vec3{0.150f, 0.190f, 0.265f} * (smoothstep(-0.045f, -0.18f, a) * smoothstep(0.03f, 0.20f, moon.y) * over), l.sunIs = 0.0f;
        if (l.sun.y < 0.015f) l.sun.y = 0.015f, l.sun = normalize(l.sun);
        const float hg = dot(l.high, Vec3(0.33f)), lg = dot(l.low, Vec3(0.33f));
        l.high = lerp(l.high, Vec3{0.92f, 0.98f, 1.06f} * (hg * 1.25f), grey * 0.85f), l.low = lerp(l.low, Vec3{0.96f, 0.99f, 1.03f} * (lg * 0.72f), grey * 0.80f);
        l.mist = clampf(0.24f + 0.65f * smoothstep(8.5f, 5.0f, l.hour) * smoothstep(2.0f, 4.5f, l.hour) + 0.35f * smoothstep(16.5f, 20.5f, l.hour) + 0.5f * rain + 0.20f * static_cast<float>(std::sin(time * 0.0031)), 0.05f, 1.2f);
        const double dr = time * 0.0000021 * static_cast<double>(1.0f);
        l.drift = {static_cast<float>(dr + day * 0.9), static_cast<float>(dr * 0.4 + day * 0.31)};
    }

    // ---- the walk ----
    void layWay() {
        const auto& l = Land::loop();
        double s = 0.0;
        for (std::size_t k = 0; k < l.size(); ++k) {
            const auto &a = l[k], &b = l[(k + 1) % l.size()];
            const auto r = land->between(a.i, a.j, b.i, b.j);
            stops.push_back({s, static_cast<int>(k)});
            if (!r) continue;
            const bool back = !(r->from[0] == a.i && r->from[1] == a.j);
            for (float m = 0.0f; m < r->length(); m += 4.0f) {
                const D2 q = r->at(back ? r->length() - m : m);
                if (!way.empty()) s += static_cast<double>(apart(way.back(), q));
                way.push_back(q), wayS.push_back(s);
            }
        }
    }
    double wayLong() const { return wayS.back() + static_cast<double>(apart(way.back(), way.front())); }
    D2 wayAt(double s, float* yaw_ = nullptr) const {
        s = wrapTo(s, wayLong());
        const auto k = static_cast<std::size_t>(std::upper_bound(wayS.begin(), wayS.end(), s) - wayS.begin()) - 1, n = (k + 1) % way.size();
        const double e = n ? wayS[n] : wayLong(), f = (s - wayS[k]) / std::max(e - wayS[k], 1e-6);
        if (yaw_) *yaw_ = yawTo(way[k], way[n]);
        return {way[k].x + (way[n].x - way[k].x) * f, way[k].z + (way[n].z - way[k].z) * f};
    }
    double nearestOnWay(D2 p, float* off = nullptr) const { std::size_t best = 0; float d = 1e18f; for (std::size_t k = 0; k < way.size(); ++k) { const float e = apart(way[k], p); if (e < d) d = e, best = k; } if (off) *off = d; return wayS[best]; }
    void putMan(D2 p, float face) {
        me = p, yaw = face, v = {0, 0}, vy = 0.0f, pace = 0.0f, held = -1, cart.ridden = false;
        nearby(me, true);
        y = static_cast<double>(std::max(path(me), water(me) - 1.35f));
        dog = go(me, face, 0.9f, 1.25f), dogY = static_cast<double>(path(dog)), dogYaw = face, dogPace = 0.0f;
        camYaw = face, camPitch = -0.05f;
    }

    void walkMan(float dt, const Input& in) {
        Vec2 want{0, 0};
        float most = in.fast ? kRun : kPace;
        const bool pushed = in.move.x != 0.0f || in.move.z != 0.0f || in.jump;
        if (mode == Mode::Walk && in.touched) handled = 0.0f; else handled += dt;
        if (pushed && mode == Mode::Walk) itself = false;
        if (!itself && handled > 60.0f) { itself = true; float off; along = nearestOnWay(me, &off); }
        if (in.toss && mode == Mode::Walk && !cart.ridden) toss();
        if (cart.ridden) return drive(dt, in);
        if (!itself) {
            if (mode == Mode::Walk) {
                Vec3 f{std::sin(camYaw), 0, -std::cos(camYaw)};
                if (in.headset) f = normalize(Vec3{in.gaze.x, 0, in.gaze.z});
                const Vec3 r{-f.z, 0, f.x};
                want = {f.x * in.move.z + r.x * in.move.x, f.z * in.move.z + r.z * in.move.x};
                const float l = length(want); if (l > 1.0f) want = want * (1.0f / l);
            }
        } else {
            // by himself: on along the road, at its right side; now and then he stands and looks about
            const D2 on = wayAt(along);
            const float off = apart(on, me);
            if (off < 2.6f) along += static_cast<double>(dt * kPace * 1.1f);
            if (off > 60.0f) along = nearestOnWay(me);
            waits -= dt;
            const auto spot = static_cast<std::int64_t>(along / 95.0);
            const float u = hashUnit(static_cast<std::uint64_t>(spot) * 31u + 3u), here = static_cast<float>(along - static_cast<double>(spot) * 95.0);
            if (u < 0.30f && here > 40.0f && here < 40.3f && waits < -5.0f) waits = 6.0f + 6.0f * u;
            float f; (void)wayAt(along, &f);
            const D2 to = go(on, f, 0.6f, 0.55f);
            most = kPace * (off > 6.0f ? 1.6f : 1.0f);
            if (waits <= 0.0f && apart(to, me) > 0.25f) { const float a = yawTo(me, to); want = {std::sin(a), -std::cos(a)}; const float d = apart(to, me); want = want * std::min(1.0f, 0.45f + 0.4f * d); }
        }
        const float level = water(me), g0 = ground(me);
        swims = level - static_cast<float>(y) > 1.30f && level - g0 > 1.25f;
        const float deep = clampf(level - static_cast<float>(y), 0.0f, 1.3f) ;
        if (swims) most *= 0.62f; else most *= 1.0f - 0.45f * deep / 1.3f;
        // uphill is slower, and what is too steep cannot be climbed
        const float e = 0.45f;
        const Vec2 rise{(ground({me.x + static_cast<double>(e), me.z}) - ground({me.x - static_cast<double>(e), me.z})) / (2 * e), (ground({me.x, me.z + static_cast<double>(e)}) - ground({me.x, me.z - static_cast<double>(e)})) / (2 * e)};
        const bool onLand = grounded && std::abs(static_cast<float>(y) - g0) < 0.15f;
        const float steep = length(rise), up = dot(want, rise);
        if (onLand && up > 0.0f) most *= 1.0f - 0.45f * clampf(up, 0.0f, 1.0f);
        if (held >= 0) most *= std::max(0.45f, 1.0f - bodies[static_cast<std::size_t>(held)].weight / 90.0f);
        Vec2 to = want * most;
        if (onLand && steep > 1.15f) { const Vec2 u = rise * (1.0f / steep); const float a = dot(to, u); if (a > 0.0f) to = to - u * a; to = to - u * (2.6f * (steep - 1.15f)); }
        const float grip = grounded ? 9.0f : swims ? 2.5f : 0.9f;
        v = v + (to - v) * (1.0f - std::exp(-dt * grip));
        const D2 was = me;
        me.x += static_cast<double>(v.x * dt), me.z += static_cast<double>(v.y * dt);
        const bool met = pushOut(me, static_cast<float>(y), 0.28f, 1.75f);
        for (const Room& o : crowd) if (o.who != &me && o.who != &dog && o.who != &cart) {      // nor does he walk through anybody
            const float d = apart(me, o.at), in = 0.30f + o.r - d;
            if (in <= 0.0f || d < 1e-3f) continue;
            const double k = static_cast<double>(in * std::min(1.0f, dt * 12.0f) / d), x = me.x - o.at.x, z = me.z - o.at.z;
            me.x += (x - z * 0.5) * k, me.z += (z + x * 0.5) * k;
        }
        if (itself && met && apart(was, me) < 0.2f * kPace * dt && waits <= 0.0f) along += static_cast<double>(dt) * 2.0;      // (round what stands in the way)
        if (met && dt > 0.0f) { const Vec2 real{static_cast<float>(me.x - was.x) / dt, static_cast<float>(me.z - was.z) / dt}; if (length(real) < length(v)) v = real; }
        bool boards = false;
        const float f = floorAt(me, static_cast<float>(y), &boards);
        if (swims) {
            const float want_ = level - 1.38f + 0.03f * static_cast<float>(std::sin(time * 1.7));
            vy += (clampf((want_ - static_cast<float>(y)) * 3.0f, -1.5f, 1.5f) - vy) * (1.0f - std::exp(-dt * 4.0f)), y += static_cast<double>(vy * dt), grounded = false;
            y = std::max(y, static_cast<double>(f));
        } else {
            if (grounded && in.jump && mode == Mode::Walk && !itself) vy = 4.3f, grounded = false;
            if (grounded && static_cast<float>(y) - f < 0.38f && vy <= 0.0f) y += (static_cast<double>(f) - y) * static_cast<double>(f > static_cast<float>(y) ? 1.0f - std::exp(-dt * 16.0f) : 1.0f - std::exp(-dt * 22.0f)), vy = 0.0f;
            else {
                vy -= 9.81f * dt;
                if (level > static_cast<float>(y)) vy *= std::exp(-dt * 2.2f);
                y += static_cast<double>(vy * dt), grounded = false;
                if (y <= static_cast<double>(f)) { if (vy < -3.0f) landed = std::min(-vy / 9.0f, 1.0f), ++heard.steps; if (level > f + 0.3f && vy < -2.0f) ++heard.splashes; y = static_cast<double>(f), vy = 0.0f, grounded = true; }
            }
        }
        landed *= std::exp(-dt * 7.0f);
        pace = length(v);
        const float before = cycle;
        cycle += pace * dt / strideOf(pace);
        if (std::floor(cycle * 2.0f) != std::floor(before * 2.0f) && (grounded || swims) && pace > 0.3f) {
            ++heard.steps;
            if (level > static_cast<float>(y) + 0.02f) heard.under = 3;
            else if (boards || deckAt(me) > ground(me) + 0.02f) heard.under = 2;
            else { Ground q; land->ground(*local, me.x, me.z, g0, steep, q); heard.under = q.sand > 0.5f ? 4 : q.road > 0.5f ? 0 : 1; }
        }
        if (pace > 0.25f) { const float a = std::atan2(v.x, -v.y); yaw += angleDelta(yaw, a) * (1.0f - std::exp(-dt * 7.0f)); }
        // where he looks
        const bool stands = pace < 0.2f;
        const float gaze = itself ? 0.55f * static_cast<float>(std::sin(time * 0.31) * std::sin(time * 0.117 + 2.0)) * (stands ? 1.5f : 1.0f) : clampf(angleDelta(yaw, camYaw), -1.1f, 1.1f);
        looksTo = approach(looksTo, gaze, 0.35f, dt), looksUp = approach(looksUp, itself ? 0.05f : clampf(camPitch * 0.6f, -0.4f, 0.4f), 0.35f, dt);
    }
    void toss() {
        const Vec3 f = basisFromYawPitch(own || headset ? camYaw : yaw, clampf(camPitch, -0.3f, 0.7f) + 0.28f).forward();
        itself = false;
        if (held >= 0) { Body& b = bodies[static_cast<std::size_t>(held)]; const float k = clampf(9.5f * std::sqrt(6.0f / std::max(b.weight, 6.0f)), 1.5f, 9.5f); b.v = f * k + Vec3{v.x, 0, v.y}, b.w = Vec3{f.z, 0, -f.x} * 2.0f, held = -1, ++heard.knocks; return; }
        for (Body& b : bodies) if (apart(b.p, go(me, yaw, 0.7f)) < 0.9f + b.half.x && std::abs(b.y - y) < 1.7) { const float k = std::min(70.0f / b.weight, 3.2f); b.v += Vec3{std::sin(yaw) * k, 0.4f, -std::cos(yaw) * k}, b.sleeps = false, b.still = 0.0f, b.moved = true, ++heard.knocks; }
    }
    static float strideOf(float p) { return 0.95f + 0.36f * std::min(p, 1.6f) + 0.22f * std::max(p - 1.6f, 0.0f); }

    void drive(float dt, const Input& in) {
        const float push = mode == Mode::Walk ? in.move.z : 0.0f, turn = mode == Mode::Walk ? in.move.x : 0.0f;
        const float level = water(cart.p), g = ground(cart.p);
        RoadNear r = land->road(*local, cart.p.x, cart.p.z);
        const float most = (in.fast ? 15.0f : 9.0f) * (r.d < r.half + 0.8f ? 1.0f : 0.55f) * (level > g + 0.3f ? 0.25f : 1.0f);
        const float to = push > 0.0f ? most * push : push * 3.0f;
        cart.speed += clampf(to - cart.speed, -(push * cart.speed < 0.0f ? 7.0f : 2.6f) * dt, 3.4f * dt);
        cart.steer += (turn * 0.55f / (1.0f + 0.10f * std::abs(cart.speed)) - cart.steer) * (1.0f - std::exp(-dt * 5.0f));
        cart.yaw += cart.speed * std::tan(cart.steer) / 1.9f * dt;
        const D2 was = cart.p;
        cart.p = go(cart.p, cart.yaw, cart.speed * dt);
        if (pushOut(cart.p, static_cast<float>(cart.y) + 0.1f, 0.95f, 1.6f)) { const float real = apart(was, cart.p) / std::max(dt, 1e-3f); if (std::abs(cart.speed) > 2.5f && real < 0.6f * std::abs(cart.speed)) ++heard.knocks; cart.speed = sign(cart.speed) * std::min(std::abs(cart.speed), real); }
        if (ground(cart.p) < level - 0.9f) cart.p = was, cart.speed *= -0.2f;
        settleCart(dt);
        me = go(cart.p, cart.yaw, 0.15f), y = cart.y + 0.62, yaw = cart.yaw, v = {0, 0}, pace = 0.0f, vy = 0.0f, grounded = true;
        looksTo = approach(looksTo, clampf(angleDelta(yaw, camYaw), -1.1f, 1.1f), 0.35f, dt);
        if (!in.touched && mode == Mode::Walk && cart.speed > 1.0f) camYaw += angleDelta(camYaw, cart.yaw) * (1.0f - std::exp(-dt * 1.2f));
    }
    void settleCart(float dt) {
        const auto h = [&](float a, float b) { const D2 p = go(cart.p, cart.yaw, a, b); return std::max(floorAt(p, static_cast<float>(cart.y) + 0.3f), water(p) - 0.55f); };
        const float a = h(0.95f, -0.6f), b = h(0.95f, 0.6f), c = h(-0.95f, -0.6f), d = h(-0.95f, 0.6f), k = 1.0f - std::exp(-dt * 14.0f);
        cart.y += (static_cast<double>(0.25f * (a + b + c + d)) - cart.y) * static_cast<double>(k), cart.pitch += (std::atan2(a + b - c - d, 3.8f) - cart.pitch) * k, cart.roll += (std::atan2(a + c - b - d, 2.4f) - cart.roll) * k;
        cart.wheel += cart.speed * dt / 0.45f;
    }

    // What the companion carries swings as a pendulum does: its surface leans against every change of pace, and is slow to come to rest.
    Vec2 lean{0, 0}, leanV{0, 0}, dogV{0, 0}, dogA{0, 0};
    float second = 0.0f, secondV = 0.0f, stirred = 0.0f;
    void swing(D2 was, float dt) {
        if (dt <= 0.0f) return;
        const Vec2 now{static_cast<float>((dog.x - was.x)) / dt, static_cast<float>((dog.z - was.z)) / dt};
        if (length(now) > 25.0f) { dogV = {0, 0}, dogA = {0, 0}; return; }      // (it was put there)
        const float soft = 1.0f - std::exp(-dt * 16.0f);
        const Vec2 v0 = dogV;
        dogV = dogV + (now - dogV) * soft;
        dogA = dogA + ((dogV - v0) * (1.0f / dt) - dogA) * soft;
        // each step jolts it, along and across
        const float m = smoothstep(0.05f, 0.5f, dogPace), a = dogCycle * kTau;
        const Vec2 along{std::sin(dogYaw), -std::cos(dogYaw)}, across{std::cos(dogYaw), std::sin(dogYaw)};
        Vec2 pull = dogA + (along * (0.55f * std::sin(a * 2.0f)) + across * (0.75f * std::sin(a))) * m;
        if (const float l = length(pull); l > 9.0f) pull = pull * (9.0f / l);
        const int n = std::clamp(static_cast<int>(std::ceil(dt / 0.004f)), 1, 12);
        const float h = std::min(dt, 0.05f) / static_cast<float>(n);
        constexpr float w = 8.6f, w2 = 13.5f;      // (a round vessel twenty centimetres across its half)
        for (int k = 0; k < n; ++k) {
            leanV = leanV + ((pull * (1.0f / 9.81f) - lean) * (w * w) - leanV * (2.0f * 0.055f * w)) * h, lean = lean + leanV * h;
            secondV += ((lean.x * leanV.x - lean.y * leanV.y) * 1.4f - second * w2 * w2 - secondV * 2.0f * 0.07f * w2) * h, second += secondV * h;
        }
        if (const float l = length(lean); l > 0.62f) lean = lean * (0.62f / l), leanV = leanV * 0.8f;      // (it breaks against the top)
        second = clampf(second, -0.10f, 0.10f);
        const float stir = clampf(length(leanV) * 0.28f, 0.0f, 1.0f);
        stirred += (stir - stirred) * (1.0f - std::exp(-dt * (stir > stirred ? 5.0f : 0.7f)));
    }
    // Called, the cart comes up by itself and stops within his reach.
    float coming_ = 0.0f;
    void fetchCart(float dt) {
        if (coming_ <= 0.0f || dt <= 0.0f) return;
        coming_ -= dt;
        const float d = apart(cart.p, me);
        if (d < 2.7f || d > 60.0f) { coming_ = 0.0f, cart.speed = 0.0f; return; }
        cart.yaw += angleDelta(cart.yaw, yawTo(cart.p, me)) * (1.0f - std::exp(-dt * 1.6f * std::min(std::abs(cart.speed), 1.5f)));
        const float to = std::min(3.6f, 0.4f + 1.1f * (d - 2.6f));
        cart.speed += clampf(to - cart.speed, -6.0f * dt, 3.0f * dt);
        const D2 was = cart.p, next = go(cart.p, yawTo(cart.p, me), cart.speed * dt);
        cart.p = next, cart.wheel += cart.speed * dt / 0.45f;
        pushOut(cart.p, static_cast<float>(cart.y) + 0.1f, 0.95f, 1.6f);
        if (ground(cart.p) < water(cart.p) - 0.4f) cart.p = was, coming_ = 0.0f;
        settleCart(dt);
    }
    void walkDog(float dt) {
        const float side = 1.25f;
        const D2 stood = dog;
        const bool ride = cart.ridden;
        const D2 to = ride ? go(cart.p, cart.yaw, -3.2f, 0.6f) : go(me, yaw, pace > 0.3f ? 0.9f : 0.5f, side);
        const float d = apart(dog, to);
        if (d > 70.0f) { dog = go(me, camYaw, -12.0f, 1.0f), dogY = static_cast<double>(path(dog)); return; }
        const float want = d < (dogPace > 0.15f ? 0.12f : 0.55f) ? 0.0f : std::min(d * 1.5f, std::max(6.5f, std::abs(cart.speed) + 3.0f));
        dogPace += (want - dogPace) * (1.0f - std::exp(-dt * 4.0f));
        if (dogPace > 0.05f) {
            const float a = yawTo(dog, to);
            dogYaw += angleDelta(dogYaw, d < 1.6f && pace > 0.3f ? lerp(a, a + angleDelta(a, yaw), 1.0f - d / 1.6f) : a) * (1.0f - std::exp(-dt * 5.0f));
            const float m = std::min(dogPace * dt, d);
            dog.x += (to.x - dog.x) / static_cast<double>(std::max(d, 1e-3f)) * static_cast<double>(m), dog.z += (to.z - dog.z) / static_cast<double>(std::max(d, 1e-3f)) * static_cast<double>(m);
            if (const Vec2 o = crowded(dog, &dog, 0.36f); length(o) > 1e-4f) { const float k = std::min(1.0f, dt * 7.0f); dog.x += static_cast<double>(o.x * k), dog.z += static_cast<double>(o.y * k); }
        } else dogYaw += angleDelta(dogYaw, yaw + 0.35f * static_cast<float>(std::sin(time * 0.23))) * (1.0f - std::exp(-dt * 0.8f));
        {   // out of what it stands in: never at one bound, but as fast as it could step
            D2 clear_ = dog;
            pushOut(clear_, static_cast<float>(dogY), 0.30f, 0.9f);
            const float out = apart(dog, clear_), most = (0.9f + 1.1f * dogPace) * dt;
            const double k = out > most ? static_cast<double>(most / out) : 1.0;
            dog.x += (clear_.x - dog.x) * k, dog.z += (clear_.z - dog.z) * k;
        }
        const float f = std::max(floorAt(dog, static_cast<float>(dogY) + 0.2f), water(dog) - 0.32f);
        dogY += (static_cast<double>(f) - dogY) * static_cast<double>(1.0f - std::exp(-dt * 12.0f));
        dogTilt += (clampf(std::atan2(ground(go(dog, dogYaw, 0.3f)) - ground(go(dog, dogYaw, -0.3f)), 0.6f), -0.4f, 0.4f) - dogTilt) * (1.0f - std::exp(-dt * 7.0f));
        dogCycle += dogPace * dt / std::min(0.50f + 0.10f * dogPace, 0.74f);
        swing(stood, dt);
    }

    // ---- what falls, rolls and floats ----
    void gatherBodies() {
        for (std::size_t k = 0; k < bodies.size();) {
            if (static_cast<int>(k) != held && apart(bodies[k].p, me) > 230.0f) {
                if (bodies[k].moved) kept[bodies[k].key] = bodies[k];
                if (held == static_cast<int>(bodies.size()) - 1) held = static_cast<int>(k);
                bodies[k] = bodies.back(), bodies.pop_back();
            } else ++k;
        }
        for (const auto& b : renderer->around(me.x, me.z, 190.0)) for (std::size_t k = 0; k < b->loose.size(); ++k) {
            const Loose& l = b->loose[k];
            const std::uint64_t key = hashCoord(k + 1, b->i, b->j);
            const auto was = kept.find(key);
            if (apart(was == kept.end() ? l.at : was->second.p, me) > 200.0f) continue;
            if (std::any_of(bodies.begin(), bodies.end(), [&](const Body& q) { return q.key == key; })) continue;
            if (was != kept.end()) { bodies.push_back(was->second), bodies.back().sleeps = true; continue; }
            Body q;
            q.key = key, q.model = l.model, q.p = l.at, q.y = static_cast<double>(l.y), q.q = quatFromBasis(basisFromYawPitch(l.yaw, 0.0f));
            const Model& m = lib.all[l.model];
            Vec3 lo(1e9f), hi(-1e9f);
            for (const Vertex& e : m.lod[1].v.empty() ? m.lod[0].v : m.lod[1].v) lo = minv(lo, e.at), hi = maxv(hi, e.at);
            q.half = (hi - lo) * 0.5f;
            const auto in = [&](const Set& s) { return l.model >= s.first && l.model < s.first + s.many; };
            q.round = !in(lib.crate), q.dense = in(lib.pumpkin) ? 0.75f : in(lib.can) ? 0.55f : in(lib.hayroll) ? 0.12f : in(lib.basket) ? 0.25f : 0.35f;
            q.weight = std::max(8.0f * q.half.x * q.half.y * q.half.z * 1000.0f * q.dense * (q.round ? 0.75f : 1.0f) * 0.35f, 1.5f), q.grip = in(lib.pumpkin) ? 0.45f : 0.6f;
            bodies.push_back(q);
        }
    }
    void stepBodies(float dt) {
        for (std::size_t k = 0; k < bodies.size(); ++k) {
            Body& b = bodies[k];
            if (static_cast<int>(k) == held) {
                const float reach = 0.36f + std::max(b.half.x, b.half.z);
                const D2 to = go(me, yaw, reach);
                const double ty = y + 1.02;
                const Vec3 was{static_cast<float>(b.p.x), static_cast<float>(b.y), static_cast<float>(b.p.z)};
                (void)was;
                const double s = 1.0 - std::exp(static_cast<double>(-dt * 16.0f));
                const D2 p0 = b.p; const double y0 = b.y;
                b.p.x += (to.x - b.p.x) * s, b.p.z += (to.z - b.p.z) * s, b.y += (ty - b.y) * s, b.q = quatFromBasis(basisFromYawPitch(yaw, 0.0f));
                if (dt > 0.0f) b.v = {static_cast<float>(b.p.x - p0.x) / dt, static_cast<float>(b.y - y0) / dt, static_cast<float>(b.p.z - p0.z) / dt};
                b.w = {0, 0, 0}, b.moved = true, b.sleeps = false, b.still = 0.0f;
                continue;
            }
            // feet and wheels push it
            const float r = std::max(b.half.x, b.half.z);
            const auto shove = [&](D2 who, double at_, float tall, float rr, Vec2 speed, float strong) {
                if (at_ > b.y + static_cast<double>(b.half.y) - 0.02 || at_ + static_cast<double>(tall) < b.y - static_cast<double>(b.half.y)) return;
                const float dx = static_cast<float>(b.p.x - who.x), dz = static_cast<float>(b.p.z - who.z), l = std::hypot(dx, dz), o = r * 0.9f + rr - l;
                if (o <= 0.0f || l < 1e-3f) return;
                const Vec2 n{dx / l, dz / l};
                const float in = std::max(dot(speed, n) - (b.v.x * n.x + b.v.z * n.y), 0.0f) + o * 3.0f, k_ = clampf(strong / b.weight, 0.05f, 1.0f);
                b.v.x += n.x * in * k_, b.v.z += n.y * in * k_, b.v.y += 0.12f * in * k_, b.w += Vec3{n.y, 0, -n.x} * (in * k_ / std::max(b.half.y, 0.15f) * 0.6f), b.sleeps = false, b.still = 0.0f, b.moved = true;
                if (in * k_ > 0.8f) ++heard.knocks;
            };
            if (!cart.ridden) shove(me, y, 1.7f, 0.28f, v, 26.0f);
            if (cart.there && std::abs(cart.speed) > 0.2f) shove(cart.p, cart.y, 1.4f, 0.95f, {std::sin(cart.yaw) * cart.speed, -std::cos(cart.yaw) * cart.speed}, 400.0f);
            if (b.sleeps) continue;
            const int n = std::max(1, static_cast<int>(std::ceil(dt / 0.009f)));
            for (int s = 0; s < n; ++s) stepBody(b, dt / static_cast<float>(n));
        }
        // they do not go through each other: balls will do
        for (std::size_t a = 0; a < bodies.size(); ++a) if (!bodies[a].sleeps) for (std::size_t c = 0; c < bodies.size(); ++c) if (a != c) {
            Body &p = bodies[a], &q = bodies[c];
            const Vec3 d{static_cast<float>(q.p.x - p.p.x), static_cast<float>(q.y - p.y), static_cast<float>(q.p.z - p.p.z)};
            const float l = length(d), o = 0.42f * (p.half.x + p.half.z + q.half.x + q.half.z) + 0.0f - l;
            if (o <= 0.0f || l < 1e-3f || std::abs(d.y) > p.half.y + q.half.y) continue;
            const Vec3 u = d / l;
            const float in = dot(p.v - q.v, u), m = p.weight + q.weight, j = std::max(in, 0.0f) * 1.2f + o * 1.5f;
            p.v -= u * (j * q.weight / m), q.v += u * (j * p.weight / m), q.moved = true;
            if (j > 0.3f) q.sleeps = false, q.still = 0.0f;
        }
    }
    void stepBody(Body& b, float dt) {
        b.v.y -= 9.81f * dt;
        const Basis t = basisFromQuat(b.q);
        const float level = water(b.p), inertia = b.weight * 0.36f * dot(b.half, b.half);
        const float round = b.round ? 0.76f : 1.0f;
        float under = 0.0f;
        const Vec3 at0{static_cast<float>(b.p.x - me.x), static_cast<float>(b.y), static_cast<float>(b.p.z - me.z)};
        for (int k = 0; k < (b.round ? 14 : 8); ++k) {
            Vec3 e = k < 8 ? Vec3{(k & 1 ? 1.0f : -1.0f) * b.half.x * round, (k & 2 ? 1.0f : -1.0f) * b.half.y * round, (k & 4 ? 1.0f : -1.0f) * b.half.z * round}
                           : Vec3{k == 8 ? b.half.x : k == 9 ? -b.half.x : 0.0f, k == 10 ? b.half.y : k == 11 ? -b.half.y : 0.0f, k == 12 ? b.half.z : k == 13 ? -b.half.z : 0.0f};
            const Vec3 r = t.apply(e), p = at0 + r;
            const D2 w{me.x + static_cast<double>(p.x), me.z + static_cast<double>(p.z)};
            if (p.y < level) {      // the water bears it
                const float part = 1.0f / (b.round ? 14.0f : 8.0f), d = std::min((level - p.y) / std::max(b.half.y, 0.1f), 1.0f);
                under += part * d;
                const Vec3 f{0, 9.81f * part * d / b.dense * dt, 0};
                b.v += f, b.w += cross(r, f * b.weight) / inertia;
            }
            const float h = floorAt(w, p.y + 0.02f), deep = h - p.y;
            if (deep <= 0.0f) continue;
            const float q = 0.12f;
            const Vec3 n = h > ground(w) + 0.02f ? Vec3{0, 1, 0} : normalize(Vec3{ground({w.x - static_cast<double>(q), w.z}) - ground({w.x + static_cast<double>(q), w.z}), 2 * q, ground({w.x, w.z - static_cast<double>(q)}) - ground({w.x, w.z + static_cast<double>(q)})});
            const Vec3 vp = b.v + cross(b.w, r);
            const float vn = dot(vp, n), rn = dot(cross(r, n), cross(r, n)), mass = 1.0f / (1.0f / b.weight + rn / inertia);
            float j = (std::min(deep, 0.10f) * 14.0f - vn * (vn < -1.0f ? 1.25f : 1.0f)) * mass * 0.45f;
            if (j <= 0.0f) continue;
            const Vec3 side = vp - n * vn; const float ls = length(side);
            Vec3 J = n * j;
            if (ls > 1e-3f) { const Vec3 u = side / ls; const float rs = dot(cross(r, u), cross(r, u)); J -= u * std::min(ls * 0.5f / (1.0f / b.weight + rs / inertia), j * b.grip); }
            b.v += J / b.weight, b.w += cross(r, J) / inertia;
            if (deep > 0.10f) b.y += static_cast<double>((deep - 0.10f) * 0.4f);
        }
        if (under > 0.0f) b.v *= std::exp(-dt * 2.0f * under), b.w *= std::exp(-dt * 2.5f * under), b.v.x += light.wind * 0.02f * dt * under;
        b.v *= std::exp(-dt * 0.05f), b.w *= std::exp(-dt * 0.5f);
        const float fast = length(b.w); if (fast > 18.0f) b.w *= 18.0f / fast;
        b.p.x += static_cast<double>(b.v.x * dt), b.p.z += static_cast<double>(b.v.z * dt), b.y += static_cast<double>(b.v.y * dt);
        D2 p = b.p;
        if (pushOut(p, static_cast<float>(b.y) - b.half.y * 0.3f, std::min(b.half.x, b.half.z) * 0.95f, b.half.y)) {
            const Vec2 o{static_cast<float>(p.x - b.p.x), static_cast<float>(p.z - b.p.z)}; const float l = length(o);
            if (l > 1e-4f) { const Vec2 n = o * (1.0f / l); const float a = b.v.x * n.x + b.v.z * n.y; if (a < 0.0f) { b.v.x -= n.x * a * 1.3f, b.v.z -= n.y * a * 1.3f; if (a < -1.5f) ++heard.knocks; } }
            b.p = p;
        }
        const Quat w{b.w.x * 0.5f * dt, b.w.y * 0.5f * dt, b.w.z * 0.5f * dt, 0.0f}, d = quatMul(w, b.q);
        b.q = {b.q.x + d.x, b.q.y + d.y, b.q.z + d.z, b.q.w + d.w};
        const float l = std::sqrt(b.q.x * b.q.x + b.q.y * b.q.y + b.q.z * b.q.z + b.q.w * b.q.w);
        b.q = {b.q.x / l, b.q.y / l, b.q.z / l, b.q.w / l};
        b.still = length(b.v) < 0.12f && length(b.w) < 0.35f ? b.still + dt : 0.0f;
        if (b.still > 0.8f && under < 0.02f) b.sleeps = true, b.v = b.w = {0, 0, 0};
    }

    // ---- cameras ----
    struct Shot { D2 at; float up; D2 to; float toUp; float slide, turn; };   // slide: metres across in its whole length; turn: degrees
    Shot placeShot(int c) const {
        const auto st = [&](int k) -> const Site& { const auto& s = Land::loop()[static_cast<std::size_t>(k)]; return land->cell(s.i, s.j)->site; };
        const auto off = [](const Site& s, double x, double z) { return D2{s.at.x + x, s.at.z + z}; };
        switch (c) {
            case 2: { const Site& s = st(0); return {off(s, -190, -150), 24.0f, off(s, 60, 120), 5.0f, 5.0f, 4.0f}; }          // the village over the sea
            case 3: { const Site& s = st(6); return {off(s, -58, 52), 4.5f, off(s, 40, -40), 3.0f, 8.0f, 6.0f}; }          // the harvest
            case 4: { const Site& s = st(3); return {off(s, -120, -64), 9.0f, off(s, 0, 4), 12.0f, 8.0f, 5.0f}; }           // the lighthouse
            case 5: { const Site& s = st(1); return {off(s, -60, 34), 3.0f, off(s, 26, 66), 1.5f, 6.0f, 6.0f}; }           // the harbour
            case 6: { const Site& s = st(7); return {off(s, -85, 70), 3.2f, off(s, 10, -12), 9.0f, 8.0f, 5.0f}; }           // the windmills
            case 7: { const Site& s = st(13); return {off(s, 60, 46), 4.0f, off(s, -10, -8), 4.0f, 7.0f, 6.0f}; }           // the market
            case 8: { const Site& s = st(11); return {off(s, 42, 66), 3.0f, off(s, 0, 0), 9.0f, 7.0f, 5.0f}; }              // the church on the hill
            case 9: { const Site& s = st(4); return {off(s, -50, 60), 1.7f, off(s, 40, -30), 2.0f, 6.0f, 6.0f}; }           // the meadow
            default: { const Site& s = st(0); return {off(s, -420, -330), 130.0f, off(s, 500, 260), 10.0f, 30.0f, 8.0f}; }  // from above
        }
    }
    static constexpr float kShot = 17.0f;
    void filmEye(int k, float t, D2& p, double& yy, float& yw, float& pt) const {     // where the film's k-th camera is after t seconds
        const float u = t / kShot;
        if (k % 3 == 0) {
            const Shot s = placeShot((k / 3 * 7 + 2) % 10 == 1 ? 6 : (k / 3 * 7 + 2) % 10);
            view(s, u, p, yy, yw, pt);
        } else if (k % 3 == 1) {      // along a road into a place, a little over a man's height
            const auto& st = stops[static_cast<std::size_t>((k * 5 + 3) % static_cast<int>(stops.size()))];
            const double s = st.first - 150.0 + static_cast<double>(t) * 2.6;
            float f; p = wayAt(s, &f); const D2 on = wayAt(s + 30.0);
            const float lift = 2.0f + 3.2f * smoothstep(0.0f, 1.0f, u);
            yy = static_cast<double>(std::max({path(p), path(wayAt(s + 6.0)) - 0.3f, path(wayAt(s - 6.0)) - 0.3f}) + lift), yw = yawTo(p, on), pt = -0.02f - 0.04f * u;
        } else {                      // round a place, from above
            const auto& c = Land::loop()[static_cast<std::size_t>((k * 7 + 1) % static_cast<int>(Land::loop().size()))];
            const Site& s = land->cell(c.i, c.j)->site;
            const float a = static_cast<float>(k) * 1.9f + 0.30f * u, r = 130.0f - 15.0f * u;
            p = go(s.at, a, r), yy = static_cast<double>(std::max(ground(p), s.level) + 24.0f - 5.0f * u), yw = yawTo(p, s.at), pt = -0.13f;
        }
    }
    void view(const Shot& s, float u, D2& p, double& yy, float& yw, float& pt) const {
        const float a = yawTo(s.at, s.to);
        p = go(s.at, a, 0.0f, (u - 0.5f) * s.slide);
        yy = static_cast<double>(std::max(ground(p), 0.3f) + s.up), yw = yawTo(p, s.to) + (u - 0.5f) * s.turn * kDegree;
        pt = std::atan2(ground(s.to) + s.toUp - static_cast<float>(yy), apart(p, s.to));
    }
    void cut(std::function<void()> to) { after = std::move(to), fading = 1; }
    void behind(float dt, const Input& in) {      // the walker's camera
        const float k = 0.0022f;
        camYaw += in.lookX * k, camPitch = clampf(camPitch - in.lookY * k, -1.25f, 1.15f);
        if (itself && !cart.ridden && handled > 4.0f) camYaw += angleDelta(camYaw, yaw + 0.22f * static_cast<float>(std::sin(time * 0.05))) * (1.0f - std::exp(-dt * 0.55f)), camPitch += (-0.05f - camPitch) * (1.0f - std::exp(-dt * 0.4f));
        camYaw = std::remainder(camYaw, kTau);
        const bool eyes = own || in.headset;
        const double head = y + static_cast<double>(cart.ridden ? kEyes - 0.42f : kEyes) - static_cast<double>(landed * 0.16f);
        if (eyes) { eye = go(me, yaw, 0.06f), eyeY = head + static_cast<double>(0.014f * std::sin(cycle * kTau * 2.0f) * std::min(pace, 1.0f) * (in.headset ? 0.0f : 1.0f)); return; }
        const Basis b = basisFromYawPitch(camYaw, camPitch);
        const float want = dist * (cart.ridden ? 1.5f : 1.0f), side = 0.42f * smoothstep(1.0f, 3.0f, want);
        const D2 c = go(me, camYaw, 0.0f, side);
        const double cy = head - 0.12;
        float free = want;
        for (float m = 0.4f; m <= want + 0.2f; m += 0.2f) {
            D2 q{c.x + static_cast<double>(b.z.x * m), c.z + static_cast<double>(b.z.z * m)};
            const float qy = static_cast<float>(cy) + b.z.y * m;
            const D2 was = q;
            if (qy < ground(q) + 0.28f && b.z.y < 0.2f) { free = std::max(m - 0.25f, 0.5f); break; }
            pushOut(q, qy - 0.55f, 0.16f, 0.6f);
            if (apart(q, was) > 0.01f) { free = std::max(m - 0.35f, 0.4f); break; }
        }
        distNow = free < distNow ? free + (distNow - free) * std::exp(-dt * 18.0f) : distNow + (free - distNow) * (1.0f - std::exp(-dt * 2.2f));
        eye = {c.x + static_cast<double>(b.z.x * distNow), c.z + static_cast<double>(b.z.z * distNow)}, eyeY = cy + static_cast<double>(b.z.y * distNow);
        eyeY = std::max(eyeY, static_cast<double>(std::max(ground(eye), water(eye)) + 0.25f));
    }
    void cameraStep(float dt, const Input& in) {
        const float real = dt;
        switch (mode) {
            case Mode::Walk: behind(dt, in); break;
            case Mode::Free: {
                camYaw = std::remainder(camYaw + in.lookX * 0.0022f, kTau), camPitch = clampf(camPitch - in.lookY * 0.0022f, -1.5f, 1.5f);
                Basis b = basisFromYawPitch(camYaw, camPitch);
                if (in.headset) { const Vec3 f = normalize(in.gaze); b.z = f * -1.0f, b.x = normalize(cross(f, Vec3{0, 1, 0})), b.y = cross(b.x, f); }
                const Vec3 want = (b.x * in.move.x + Vec3{0, 1, 0} * in.move.y + b.z * -in.move.z) * (flySpeed * (in.fast ? 5.0f : 1.0f));
                flyV += (want - flyV) * (1.0f - std::exp(-real * 5.0f));
                eye.x += static_cast<double>(flyV.x * real), eye.z += static_cast<double>(flyV.z * real), eyeY += static_cast<double>(flyV.y * real), fly = length(flyV);
                eyeY = clampf(static_cast<float>(eyeY), std::max(ground(eye), 0.0f) + 0.35f, 4000.0f);
                idle = in.touched ? 0.0f : idle + real;
                if (idle > 30.0f && !in.headset) idle = 0.0f, cut([this] { film(); });
                break;
            }
            case Mode::Place: shotTime += real; view(placeShot(cam), 0.5f + 0.5f * static_cast<float>(std::sin(static_cast<double>(shotTime) * 0.045)), eye, eyeY, camYaw, camPitch); break;
            case Mode::Film:
                shotTime += real;
                filmEye(shot, shotTime, eye, eyeY, camYaw, camPitch);
                if (shotTime > kShot - 0.8f && fading == 0) cut([this] { ++shot, shotTime = 0.0f; });
                break;
        }
    }
    void film() { mode = Mode::Film, cam = -1, shotTime = 0.0f; }

    // ---- everybody ----
    void add(int model, const Xf& x, Vec3 dye = {0.5f, 0.5f, 0.5f}, float seed = 0.0f, float glow = 0.0f) { if (model >= 0) scene.actors.push_back({model, x, dye, seed, glow}); }
    Vec3 rel(D2 p, float h) const { return {static_cast<float>(p.x - scene.x), static_cast<float>(static_cast<double>(h) - scene.y), static_cast<float>(p.z - scene.z)}; }
    void add_head(const Xf& root, Vec3 dye, float seed, int bones) { if (lib.headModel >= 0) scene.actors.push_back({lib.headModel, root, dye, seed, 0.0f, bones}); }
    const NeckProfile* neckAs = nullptr;                              // (the laboratory: this neck whoever wears it)
    int shirtAs = -1;                                                  // (the laboratory: this sheet whoever wears it)
    bool headsOnly = false, bare = false;                              // (development, and the laboratory)
    void figure(const Folk& f, const Xf& root, const Pose& p, Vec3 dye, float seed, bool headless = false, Xf* hands = nullptr, const HumanProfile* who = nullptr, const std::array<float, kMoves>& moves = {}, const Face* face_ = nullptr, const Expression* expr = nullptr) {
        if (f.whole >= 0) {
            Xf bone[kTrue];
            bonesOf(f, p, bone, hands);
            if (hands) for (int k = 0; k < 2; ++k) hands[k] = root * hands[k];
            const int first = static_cast<int>(scene.bones.size());
            if (!bare) scene.actors.push_back({f.whole, root, dye, seed, 0.0f, first});
            static const HumanProfile plain;
            const HumanProfile& h = who ? *who : plain;
            for (int k = 0; k < kTrue; ++k) {
                const float w = k == BHead || k == BNeck || k == BFootL || k == BFootR ? 1.0f : k == BHips || k == BBody || k >= BHemL ? h.broad : k == BForeL || k == BForeR ? 1.0f + 0.5f * (h.limbs - 1.0f) : h.limbs * (0.5f + 0.5f * h.broad);
                if (headsOnly && !bare && k != BHead && k != BNeck) { Xf none; none.x = none.y = none.z = {0, 0, 0}, none.o = bone[BHead].point({0, -0.02f, 0.01f}), scene.bones.push_back(none); continue; }
                const float in = k == BHead || k == BNeck ? 1.0f : 1.0f + 0.45f * std::min(h.broad - 1.0f, 0.0f);      // (the thin are narrow in the shoulder and the stance too, not only about the middle)
                scene.bones.push_back(grow(in, 1.0f, in) * bone[k] * grow(w, 1.0f, w) * f.back[static_cast<std::size_t>(k)]);
            }
            // after the bones: the head's rows (kThingVert reads them; 44 of four)
            float row[(kBones - kTrue) * 12] = {};
            const Vec3 tone[4] = {h.skin, h.hair, h.shirt, h.cloth};
            for (int k = 0; k < 4; ++k) row[k * 4] = tone[k].x, row[k * 4 + 1] = tone[k].y, row[k * 4 + 2] = tone[k].z;
            Face face = face_ ? *face_ : h.face;
            if (!face_) {
                if (!who) face.woman = f.she ? 1.0f : 0.0f, face.age = f.age, face.child = f.child ? 1.0f : 0.0f, face.blush = 0.45f, face.lips = f.she ? 0.44f : 0.4f, face.brows = f.she ? 0.35f : 0.6f, face.lashes = f.she ? 0.8f : 0.45f, lany::settle(face), face.iris = f.iris;
                face.skin = {f.skin.x * h.skin.x, f.skin.y * h.skin.y, f.skin.z * h.skin.z}, face.hair = {f.locks.x * h.hair.x, f.locks.y * h.hair.y, f.locks.z * h.hair.z};
                if (who) {      // the head's brows and stubble grey with the hair on it
                    const float grey = std::pow(mc::smoothstep(38.0f, 65.0f, 18.0f + 62.0f * f.age), 1.4f);
                    face.hair = mc::lerp(face.hair, Vec3{0.36f, 0.34f, 0.31f}, grey);
                }
                face.shaved = f.stubble;
                face.shape[INoseLong] += 0.5f * f.nose, face.shape[INoseWide] += 0.35f * f.nose, face.shape[IJawWide] += 0.5f * f.jawed;
                face.bound();
            }
            const auto four = [&](int at, float a, float b, float c, float d) { row[at * 4] = a, row[at * 4 + 1] = b, row[at * 4 + 2] = c, row[at * 4 + 3] = d; };
            four(4, face.skin.x, face.skin.y, face.skin.z, face.rough), four(5, face.hair.x, face.hair.y, face.hair.z, face.brows), four(6, face.iris.x, face.iris.y, face.iris.z, face.shaved);
            four(7, face.lips, face.age, face.freckles, face.blush);
            four(8, f.face - 1.608f, face.lashes, face.detail, 1.0f + 0.02f * face.child + 0.008f * face.woman * (1.0f - face.child) + 0.015f * clampf(face.shape[IEyeSize], -1.0f, 1.0f));
            for (std::size_t k = 0; k < kIdentity; ++k) row[9 * 4 + k] = face.shape[k];
            for (std::size_t k = 0; k < ILikeness; ++k) row[25 * 4 + k] = face.uneven[k];
            Expression e = expr ? *expr : Expression{};
            const auto more = [&](int t, float by) { e[static_cast<std::size_t>(t)] = std::clamp(e[static_cast<std::size_t>(t)] + by, 0.0f, 1.0f); };
            more(EJawOpen, 0.6f * moves[MJaw]), more(EOpen, 0.3f * moves[MJaw]);
            for (int side = 0; side < 2; ++side) more(ESmileL + side, 0.6f * moves[MSmile]), more(ECheekUpL + side, 0.35f * moves[MSmile]), more(EBrowUpL + side, moves[MBrows]), more(EBlinkL + side, moves[MBlink]);
            more(EBrowKnit, moves[MKnit]);
            seemly(e);
            for (std::size_t k = 0; k < kExpression; ++k) row[38 * 4 + k] = e[k];
            {   // which shirt: always the same one for the same person
                const bool child = face.child > 0.5f, she = face.woman > 0.5f;
                const std::uint64_t pick = ((face.seed ? face.seed : static_cast<std::uint64_t>(seed * 100000.0f) + static_cast<std::uint64_t>(f.whole)) * 0x9e3779b97f4a7c15ull) >> 24;
                row[47 * 4] = static_cast<float>(child ? kOrnMen + kOrnWomen + static_cast<int>(pick % kOrnChildren) : she ? kOrnMen + static_cast<int>(pick % kOrnWomen) : static_cast<int>(pick % kOrnMen)) + 1.0f;
            }
            if (shirtAs >= 0) row[47 * 4] = static_cast<float>(shirtAs + 1);
            {   // the neck: the person's own for good, out of the same number as the face
                const std::uint64_t id = face.seed ? face.seed : static_cast<std::uint64_t>(seed * 100000.0f) + static_cast<std::uint64_t>(f.whole);
                const float years = face.child > 0.5f ? 8.0f : face.child > 0.01f ? lerp(19.0f, 8.0f, face.child * 2.0f) : 18.0f + 62.0f * face.age;
                const NeckProfile neck = neckAs ? *neckAs : neckOf(id, years, face.woman, (h.broad - 1.0f) / 0.08f);
                const std::array<float, kNeck> much = neckShapes(neck);
                for (std::size_t k = 0; k < kNeck; ++k) row[48 * 4 + k] = much[k];
                // (clothed: the shoulders that come with the head keep inside the shirt's neck; a child's head is larger for its shirt than a grown one's,
                // so it is kept that much closer. Nought: bare)
                const auto wide = [&](int b) { return length(f.back[static_cast<std::size_t>(b)].x); };
                row[47 * 4 + 3] = headsOnly && bare ? 0.0f : clampf(wide(BBody) / std::max(wide(BHead), 1e-3f), 0.6f, 1.0f);
                row[47 * 4 + 1] = 0.6f * neck.wrinkle, row[47 * 4 + 2] = neck.detail;
                // and where the head stands on it: the neck's skin follows, being shared between head and body
                bone[BHead].o = bone[BHead].o - normalize(bone[BHead].y) * neckDrop(neck);
                const float one = 1.0f;
                bone[BNeck].o = bone[BNeck].o - normalize(bone[BNeck].y) * neckDrop(neck);
                for (const int k : {static_cast<int>(BHead), static_cast<int>(BNeck)}) scene.bones[static_cast<std::size_t>(first + k)] = bone[k] * grow(one, one, one) * f.back[static_cast<std::size_t>(k)];
            }
            row[38 * 4 + 34] = std::clamp(moves[MGazeX], -0.5f, 0.5f), row[38 * 4 + 35] = std::clamp(moves[MGazeY], -0.35f, 0.35f);
            for (int k = 0; k < kBones - kTrue; ++k) { const float* r = row + k * 12; Xf x; x.x = {r[0], r[4], r[8]}, x.y = {r[1], r[5], r[9]}, x.z = {r[2], r[6], r[10]}, x.o = {r[3], r[7], r[11]}, scene.bones.push_back(x); }
            int heads = first;
            if (headsOnly && !bare) {      // the clothes were shrunk away above; the head keeps the true bones, or its neck would be drawn in with them
                heads = static_cast<int>(scene.bones.size());
                for (int k = 0; k < kBones; ++k) scene.bones.push_back(scene.bones[static_cast<std::size_t>(first + k)]);
                for (int k = 0; k < kTrue; ++k) if (k != BHead && k != BNeck) { const float w = k == BHips || k == BBody ? h.broad : 1.0f; scene.bones[static_cast<std::size_t>(heads + k)] = bone[k] * grow(w, 1.0f, w) * f.back[static_cast<std::size_t>(k)]; }
            }
            add_head(root, dye, seed, heads);
            return;
        }
        const Xf body = root * move(p.side, f.hip - p.down, 0) * turnY(p.twist) * turnX(-p.lean);
        add(f.body, body, dye, seed);
        if (!headless) add(f.head, body * move(0, f.neck, 0) * turnY(p.turn - p.twist) * turnX(p.nod + p.lean * 0.7f), dye, seed, 0.6f);
        const float shin = f.hip - f.legLong + 0.02f;
        float swing = 0.0f, reach = 0.0f;
        for (int k = 0; k < 2; ++k) {
            const float s = k ? 1.0f : -1.0f;
            Vec3 hip = Vec3{p.side + s * f.hipWide, f.hip - p.down, 0}, foot = p.foot[k];
            foot.y += 0.0f;
            const Vec3 knee = kneeOf(hip, foot, f.legLong, shin, {s * 0.08f, 0.1f, -1.0f});
            if (f.thigh >= 0) add(f.thigh, root * boneXf(hip, knee, {0, 0, -1}), dye, seed);
            // the lower leg brings its foot; it tips with it a little
            Xf l = boneXf(knee, foot, {0, 0.0f, -1});
            add(f.shin, root * l, dye, seed);
            reach = std::max(reach, std::abs(knee.z - hip.z) + 0.085f);
            swing += (knee.z - hip.z) * (k ? 0.5f : 0.5f);
            Vec3 sh = Vec3{s * f.wide, f.shoulder, 0}, hand = p.hand[k];
            const Vec3 elbow = kneeOf(sh, hand, f.armLong, 0.285f, {s * 0.55f, -0.45f, 0.75f});
            add(f.arm, body * boneXf(sh, elbow, {0, 0.2f, -1}), dye, seed);
            const Xf fore = boneXf(elbow, hand, {-s * 0.5f, 0.3f, -0.8f});
            add(f.fore, body * fore, dye, seed);
            if (hands) hands[k] = body * move(hand);
        }
        if (f.skirt >= 0) {
            Xf hem = root * move(p.side, f.hip - p.down, 0) * turnY(p.twist * 0.5f) * turnX(-swing * 0.8f + p.skirt - p.lean * 0.3f);
            hem.z = hem.z * std::max(1.0f, reach / 0.185f);      // a long step widens it: no knee comes through
            add(f.skirt, hem, dye, seed);
        }
    }
    void creature(const Creature& c, const Xf& root, const Creature::Stance& s, float seed, float glow = 0.0f) {
        Xf bone[kCreatureBones];
        c.bones(s, bone);
        scene.actors.push_back({c.model, root, {0.5f, 0.5f, 0.5f}, seed, glow, static_cast<int>(scene.bones.size())});
        for (int k = 0; k < kBones; ++k) scene.bones.push_back(k < kCreatureBones ? bone[k] * c.back[k] : Xf{});
    }
    // sitting on its haunches, or lying with its paws before it
    static Creature::Stance resting(const Creature& c, float sit, float lie, bool big) {
        Creature::Stance s;
        s.down = sit * (big ? 0.155f : 0.072f) + lie * (big ? 0.300f : 0.152f), s.pitch = sit * (big ? 0.64f : 0.62f);
        s.neckUp = -sit * (big ? 0.18f : 0.22f) - lie * 0.10f, s.headUp = -sit * 0.40f + lie * 0.08f, s.tailUp = sit * (big ? 0.62f : 0.55f) + lie * (big ? -0.18f : -0.05f), s.tailTurn = sit * 0.5f + lie * 0.8f, s.tailCurl = sit * (big ? 0.35f : 0.12f);
        const float l = big ? 0.24f : 0.11f;
        for (int k = 0; k < 2; ++k) s.foot[k].z = -lie * l, s.foot[k].y = 0.0f, s.foot[k + 2].z = -sit * l * 0.42f - lie * l * 0.45f, s.foot[k + 2].x = (k ? 1.0f : -1.0f) * (sit + lie) * (big ? 0.035f : 0.016f);
        (void)c;
        return s;
    }
    // the steps of a beast: cyc counts its strides
    static void gait(const Creature& c, Creature::Stance& s, float cyc, float stride, float lift, bool trots, float much) {
        const float order[4] = {0.0f, 0.5f, trots || c.legs == 2 ? 0.5f : 0.25f, trots ? 0.0f : 0.75f};
        for (int k = 0; k < c.legs; ++k) { float tip = 0.0f; Vec3 f{0, 0, 0}; stepOf(cyc + order[k], stride, lift, f, tip); f.y = std::min(f.y, lift); s.foot[k] = s.foot[k] + f * much; }
    }
    void walkPose(Pose& p, float c, float speed, float hipWide) const {
        const float stride = strideOf(speed), run = smoothstep(2.0f, 3.6f, speed), much = smoothstep(0.05f, 0.7f, speed);
        for (int k = 0; k < 2; ++k) {
            const float ph = c + (k ? 0.5f : 0.0f);
            Vec3 f{(k ? 1.0f : -1.0f) * hipWide * 0.96f, 0, 0};
            stepOf(ph, stride * much, (0.07f + 0.16f * run) * much, f, p.tip[k]);
            p.foot[k] = lerp(p.foot[k], f, much);
            const float sw = std::cos((ph + 0.20f) * kTau) * much * (0.17f + 0.13f * run);
            p.hand[k] = p.hand[k] + Vec3{0, 0.02f + 0.25f * run * much + 0.35f * sw * sw, -sw - 0.12f * run * much};
        }
        p.down += (0.018f + 0.018f * std::cos(c * kTau * 2.0f + 0.6f) + 0.05f * run) * much, p.twist += 0.09f * std::sin((c + 0.05f) * kTau) * much, p.side += 0.018f * std::sin(c * kTau + 0.4f) * much, p.lean += (0.03f + 0.13f * run) * much;
    }

    // Who takes up what room. Everybody gives way to those they would run into, always to the same hand, so that two who meet go round one another; and comes back after.
    struct Room { D2 at; float r; const void* who; bool fixed; };
    struct Aside { Vec2 by{0, 0}; float tilt = 1e9f; double seen = -1e9, since = 0; };
    std::vector<Room> crowd, crowdNext;
    std::unordered_map<const void*, Aside> aside;
    double crowdTime = 0.0; float crowdDt = 0.0f;
    void crowdBegins() {
        crowdDt = clampf(static_cast<float>(time - crowdTime), 0.0f, 0.1f), crowdTime = time;
        crowd.swap(crowdNext), crowdNext.clear();
        if (!cart.ridden) crowdNext.push_back({me, 0.34f, &me, true}), crowdNext.push_back({dog, 0.36f, &dog, true});
        if (cart.there) crowdNext.push_back({go(cart.p, cart.yaw, 0.7f), 0.95f, &cart, true}), crowdNext.push_back({go(cart.p, cart.yaw, -0.7f), 0.95f, &cart, true});
        if (aside.size() > 2500) std::erase_if(aside, [&](const auto& e) { return e.second.seen < time - 20.0; });
    }
    int merged() const {      // (for the tests) how many pairs stand in one another
        int n = 0;
        for (std::size_t a = 0; a < crowdNext.size(); ++a) for (std::size_t b = a + 1; b < crowdNext.size(); ++b) if (crowdNext[a].who != crowdNext[b].who && apart(crowdNext[a].at, crowdNext[b].at) < 0.72f * (crowdNext[a].r + crowdNext[b].r)) ++n;
        return n;
    }
    Vec2 crowded(D2 p, const void* who, float r) const {
        Vec2 push{0, 0};
        for (const Room& o : crowd) {
            if (o.who == who) continue;
            const float x = static_cast<float>(p.x - o.at.x), z = static_cast<float>(p.z - o.at.z), l = r + o.r;
            if (std::abs(x) >= l || std::abs(z) >= l) continue;
            const float d = std::hypot(x, z);
            if (d >= l) continue;
            const Vec2 n = d > 1e-3f ? Vec2{x / d, z / d} : Vec2{1, 0}, t{-n.y, n.x};
            push = push + (n + t * 0.8f) * ((l - d) * (o.fixed ? 1.0f : 0.6f));
        }
        return push;
    }
    float tilted(const void* who, float to) {      // (the ground has edges: a body goes over them softly)
        const auto e = aside.find(who);
        if (e == aside.end()) return to;
        float& t = e->second.tilt;
        return t = t > 1e8f ? to : t + (to - t) * (1.0f - std::exp(-crowdDt * 5.0f));
    }
    D2 clear(const void* who, D2 q, float r, bool yields) {
        if (apart(q, {scene.x, scene.z}) > 140.0f) return q;
        Aside& a = aside[who];
        if (a.seen < time - 1.0) a.by = {0, 0}, a.since = time;
        a.seen = time;
        const D2 p{q.x + static_cast<double>(a.by.x), q.z + static_cast<double>(a.by.y)};
        if (yields && crowdDt > 0.0f) {
            const Vec2 push = crowded(p, who, r + 0.10f);
            const float l = length(push), most = (time - a.since < 0.6 ? 8.0f : 1.7f) * crowdDt;
            if (l > 1e-4f) a.by = a.by + push * std::min(crowdDt * 9.0f, most / l);
            else if (length(crowded({q.x + static_cast<double>(a.by.x) * 0.9, q.z + static_cast<double>(a.by.y) * 0.9}, who, r + 0.16f)) < 1e-4f) a.by = a.by * std::exp(-crowdDt * 0.7f);
            if (const float b = length(a.by); b > 1.8f) a.by = a.by * (1.8f / b);
        }
        const D2 e{q.x + static_cast<double>(a.by.x), q.z + static_cast<double>(a.by.y)};
        crowdNext.push_back({e, r, who, !yields});
        return e;
    }
    // Who does what: a fisherman fishes, a smith is at the anvil; children play and wander.
    const Folk& someone(const Soul& s) const {
        const std::size_t h = static_cast<std::size_t>((s.seed >> 11) & 0xffffu);
        if (s.who == 9) return lib.men[5];
        if (s.who == 8) return lib.men[16];
        const auto of = [&](const std::vector<Folk>& v, std::initializer_list<int> k) -> const Folk& { return v[static_cast<std::size_t>(*(k.begin() + static_cast<std::ptrdiff_t>(h % k.size())))]; };
        switch (s.does) {
            case Does::Fish: return s.she ? of(lib.women, {0, 4}) : of(lib.men, {6});
            case Does::Smith: return s.she ? of(lib.women, {6}) : of(lib.men, {12});
            case Does::Hoe: case Does::Rake: case Does::Reap: return s.she ? of(lib.women, {3, 1, 0}) : of(lib.men, {2, 3, 1, 2});
            case Does::Sit: return s.she ? of(lib.women, {2, 5, 7, 8, 0}) : of(lib.men, {4, 0, 9, 10, 15, 3});
            case Does::Tend: return s.she ? of(lib.women, {4, 6, 5, 3}) : of(lib.men, {11, 12, 0, 18, 17, 19});
            case Does::Carry: return s.she ? of(lib.women, {0, 4, 3, 7}) : of(lib.men, {1, 2, 0, 14});
            case Does::Walk: return s.she ? of(lib.women, {0, 1, 2, 7, 8, 5, 8}) : of(lib.men, {0, 1, 8, 9, 10, 13, 14, 15, 7, 17, 4, 15});
            default: return s.she ? of(lib.women, {0, 1, 2, 4, 5, 6, 7, 8, 8}) : of(lib.men, {0, 1, 4, 17, 8, 9, 10, 13, 14, 15, 18});
        }
    }
    void soulPose(const Soul& s, SoulNow& now, float d, D2 centre) {
        (void)centre;
        const double t = time + static_cast<double>(unitOf(s.seed, 9)) * 500.0;
        const float ph = unitOf(s.seed, 10);
        const std::vector<Folk>& kin = s.machine ? lib.hands : s.she ? lib.women : lib.men;
        const Folk& f = s.machine ? kin[s.who % kin.size()] : someone(s);
        if (!now.met && !s.machine) now.who = humanOf(s.seed, static_cast<int>(s.who), f.she, f.age, f.child, f.exact), now.met = true;
        const HumanProfile& who = now.who;
        const float size = s.machine ? 1.12f * (0.97f + 0.06f * ph) : f.size * who.height, step = f.child ? f.size : 1.0f;
        static const Vec3 dyes[7] = {{0.30f, 0.045f, 0.040f}, {0.06f, 0.075f, 0.14f}, {0.12f, 0.075f, 0.045f}, {0.09f, 0.13f, 0.065f}, {0.36f, 0.30f, 0.20f}, {0.16f, 0.055f, 0.075f}, {0.10f, 0.10f, 0.11f}};
        const Vec3 dye = dyes[static_cast<std::size_t>(s.seed >> 7) % 7];
        Pose p;
        p.foot[0].x = -f.hipWide, p.foot[1].x = f.hipWide;
        D2 q = s.at;
        float face = s.yaw, speed = 0.0f, c = 0.0f;
        const float breathe = static_cast<float>(std::sin(t * 1.5));
        const bool walks = (s.does == Does::Walk || (s.does == Does::Carry && s.room > 0.0f)) && s.room > 1.0f;
        bool deckly = false;
        if (walks) {
            speed = ((s.machine ? 0.95f : 1.12f) + 0.25f * ph) * (f.child ? 0.80f : 1.0f);
            const Going g = thereAndBack(t, speed, s.room);
            const float side = 0.65f * (ph > 0.5f ? 1.0f : -1.0f);
            if (now.road) { float a = 0.0f; const float m = clampf(now.s0 + g.along, 1.0f, now.road->length() - 1.0f); q = now.road->at(m, &a), q = go(q, a, 0.0f, side), face = a + g.face, deckly = true; }
            else q = go(s.at, s.yaw, g.along), face = s.yaw + g.face;
            c = (g.along * std::cos(g.face)) / (strideOf(speed / step) * step);
            walkPose(p, c, speed / step, f.hipWide);
        } else if (s.room > 0.5f && (s.does == Does::Hoe || s.does == Does::Rake || s.does == Does::Reap)) {      // works his way over the bed, step by step
            const double every = 7.0; const double b = bursts(t, every, 0.22f);
            float a; const Vec2 o = stroll(s.seed, b, s.room, 0.30f, &a);
            const Vec2 o2 = stroll(s.seed, b + 0.05, s.room, 0.30f, nullptr);
            q = {s.at.x + static_cast<double>(o.x), s.at.z + static_cast<double>(o.y)}, face = a;
            const float w = smoothstep(1.0f - 0.22f, 1.0f, static_cast<float>(t / every - std::floor(t / every)));
            if (w > 0.0f && w < 1.0f) walkPose(p, static_cast<float>(b) * 0.30f * 1.3f, 0.5f, f.hipWide);
            (void)o2;
        }
        q = clear(&s, q, 0.32f, s.does != Does::Sit && s.does != Does::Fish && s.does != Does::Smith && s.up > -100.0f);
        const float g = s.up < -100.0f ? s.up + 1000.0f : deckly ? path(q) : ground(q) + (s.does == Does::Sit ? 0.0f : s.up);
        if (deckly || walks) {      // the slope under his feet
            const float a = std::sin(face), b = -std::cos(face), h1 = ground({q.x + static_cast<double>(a * 0.4f), q.z + static_cast<double>(b * 0.4f)}), h0 = ground({q.x - static_cast<double>(a * 0.4f), q.z - static_cast<double>(b * 0.4f)}), sl = std::abs(g - 0.5f * (h0 + h1)) < 0.1f ? clampf((h1 - h0) / 0.8f, -0.5f, 0.5f) : 0.0f;
            for (Vec3& e : p.foot) e.y -= e.z * sl;
        }
        p.turn = 0.5f * static_cast<float>(std::sin(t * 0.37) * std::sin(t * 0.21 + 1.0)), p.nod = 0.06f * static_cast<float>(std::sin(t * 0.43));
        int tool = -1; Xf toolAt; bool toolInHand = false;
        const float w = static_cast<float>(wrapTo(t * (s.machine ? 0.42 : 0.52), 1.0));      // one stroke of work
        switch (s.does) {
            case Does::Sit: {
                const float seat = (0.47f + s.up) / step;
                p.down = f.hip - seat - 0.13f, p.foot[0] = {-0.11f, 0, -0.44f}, p.foot[1] = {0.12f, 0, -0.38f}, p.lean = 0.12f + 0.01f * breathe, p.skirt = 1.18f;
                p.hand[0] = {-0.13f, 0.10f, -0.32f}, p.hand[1] = {0.13f, 0.10f + 0.10f * smoothstep(0.6f, 1.0f, static_cast<float>(std::sin(t * 0.4))), -0.32f};
                break;
            }
            case Does::Hoe: case Does::Rake: {
                const bool hoe = s.does == Does::Hoe;
                const float up = hoe ? smoothstep(0.0f, 0.45f, w) * (1.0f - smoothstep(0.50f, 0.64f, w)) : 0.0f, pull = hoe ? smoothstep(0.62f, 0.95f, w) : 0.5f - 0.5f * std::cos(w * kTau);
                p.lean = (hoe ? 0.50f - 0.24f * up : 0.28f) + 0.05f * pull, p.down = 0.05f, p.foot[0] = {-0.13f, 0, -0.18f}, p.foot[1] = {0.13f, 0, 0.16f};
                p.hand[0] = {0.05f, 0.18f + 0.26f * up, -0.34f + 0.10f * pull}, p.hand[1] = {0.16f, -0.02f + 0.20f * up, -0.18f + 0.12f * pull}, p.nod = -0.25f, p.turn *= 0.3f;
                tool = hoe ? lib.hoe : lib.rake;
                const float tilt = hoe ? 0.62f + 0.75f * up - 0.10f * pull : 0.85f - 0.30f * pull;
                toolAt = turnX(tilt), toolInHand = true;
                break;
            }
            case Does::Reap: {
                p.lean = 0.85f + 0.12f * std::sin(w * kTau), p.down = 0.16f, p.foot[0] = {-0.16f, 0, -0.16f}, p.foot[1] = {0.16f, 0, 0.18f}, p.hand[0] = {-0.10f, -0.06f, -0.38f}, p.hand[1] = {0.22f - 0.22f * std::sin(w * kTau), -0.05f, -0.40f}, p.nod = -0.1f, p.turn *= 0.2f;
                break;
            }
            case Does::Fish: {
                p.hand[0] = {-0.06f, 0.12f, -0.26f}, p.hand[1] = {0.10f, 0.17f, -0.34f}, p.foot[0].z = -0.10f, p.lean = 0.03f, p.nod = -0.18f, p.turn *= 0.5f, tool = lib.rod, toolAt = turnX(1.18f + 0.03f * breathe), toolInHand = true;
                break;
            }
            case Does::Carry: {
                if (s.machine || ph > 0.4f) p.hand[0] = {-0.17f, 0.10f, -0.36f}, p.hand[1] = {0.17f, 0.10f, -0.36f}, p.lean -= 0.06f, tool = s.machine ? lib.crate.first : lib.sheaf;
                else tool = lib.bucket, toolInHand = true, p.hand[1] = {0.29f, -0.05f, -0.02f}, p.side -= 0.02f;
                break;
            }
            case Does::Smith: {
                const float up = smoothstep(0.0f, 0.55f, w) * (1.0f - smoothstep(0.60f, 0.72f, w));
                p.lean = 0.26f - 0.10f * up, p.hand[0] = {-0.12f, 0.08f, -0.40f}, p.hand[1] = {0.18f, 0.16f + 0.42f * up, -0.38f + 0.16f * up}, tool = lib.hammer, toolAt = turnX(1.35f + 0.9f * up), toolInHand = true, p.nod = -0.2f;
                break;
            }
            case Does::Tend: {
                const float a = static_cast<float>(t) * 1.1f;
                p.lean = 0.24f + 0.03f * std::sin(a * 0.7f), p.hand[0] = {-0.14f + 0.07f * std::sin(a), 0.12f + 0.05f * std::sin(a * 1.7f), -0.40f}, p.hand[1] = {0.14f + 0.07f * std::sin(a * 1.2f + 2.0f), 0.14f + 0.06f * std::sin(a * 1.5f + 1.0f), -0.40f}, p.nod = -0.22f, p.turn *= 0.4f;
                break;
            }
            case Does::Lean: p.lean = 0.42f, p.down = 0.03f, p.foot[0] = {-0.10f, 0, 0.12f}, p.foot[1] = {0.13f, 0, 0.30f}, p.hand[0] = {0.02f, 0.13f, -0.42f}, p.hand[1] = {-0.02f, 0.17f, -0.40f}, p.nod = 0.1f; break;
            case Does::Stand:
                if (!s.machine && f.she && ph < 0.55f) p.hand[0] = {-0.035f, 0.055f, -0.215f}, p.hand[1] = {0.035f, 0.040f, -0.225f};      // one hand in the other
                else if (!s.machine && !f.she && !f.child && ph > 0.80f) p.hand[0] = {-0.205f, 0.075f, -0.030f}, p.hand[1] = {0.205f, 0.075f, -0.030f}, p.foot[0].z = -0.05f, p.foot[1].z = 0.06f;      // on the hips
                else if (!s.machine && !f.she && ph > 0.70f) { const float a = smoothstep(0.55f, 0.85f, static_cast<float>(std::sin(t * 0.19))); p.hand[1] = lerp(p.hand[1], Vec3{0.085f, f.neck + 0.165f, -0.155f}, a), p.turn += 0.25f * a; }      // looks into the distance under his hand
                else if (ph < 0.34f) p.hand[0] = {-0.16f, 0.12f, -0.17f}, p.hand[1] = {0.13f, 0.15f, -0.19f};                 // arms folded
                else if (ph < 0.62f) { const float a = smoothstep(0.2f, 0.9f, static_cast<float>(std::sin(t * 0.5))); p.hand[1] = lerp(p.hand[1], Vec3{0.22f + 0.06f * static_cast<float>(std::sin(t * 2.3)), 0.24f, -0.36f}, a); }
                p.side = 0.018f * static_cast<float>(std::sin(t * 0.3)), p.lean = 0.01f * breathe;
                break;
            default: break;
        }
        const Xf root = at(rel(q, g), face) * grow(size);
        Xf hands[2];
        std::array<float, kMoves> moves{};
        Vec3 tip{0, 0, 0};
        bool planted = false;
        if (!s.machine) {
            // the look: at him who comes near, else here and there; the lids; a word now and then
            const float to = static_cast<float>(std::atan2(me.x - q.x, -(me.z - q.z))), off = std::remainder(to - face, kTau), away = static_cast<float>(apart(me, q));
            const float sees = smoothstep(7.5f, 4.0f, away) * smoothstep(1.35f, 0.95f, std::abs(off)) * smoothstep(0.4f, 0.8f, away) * (s.does == Does::Stand || s.does == Does::Walk || s.does == Does::Sit || s.does == Does::Lean ? 1.0f : 0.25f);
            const float wasTurn = p.turn;
            p.turn = lerp(p.turn, clampf(off, -0.95f, 0.95f), sees * 0.85f);
            const auto hold = [&](double every, int n) { const double b = t / every; const std::int64_t k = static_cast<std::int64_t>(std::floor(b)); const float u = smoothstep(0.0f, static_cast<float>(0.07 / every), static_cast<float>(b - std::floor(b))); return lerp(unitOf(s.seed ^ static_cast<std::uint64_t>(k - 1) * 0x9e3779b97f4a7c15ull, n), unitOf(s.seed ^ static_cast<std::uint64_t>(k) * 0x9e3779b97f4a7c15ull, n), u) * 2.0f - 1.0f; };
            const double every = 1.3 + 1.4 * static_cast<double>(unitOf(s.seed, 21));
            moves[MGazeX] = lerp(0.24f * hold(every, 22) + 0.3f * (wasTurn - p.turn), clampf(off - p.turn, -0.40f, 0.40f), sees), moves[MGazeY] = lerp(0.10f * hold(every * 1.37, 23) - 0.04f, 0.0f, sees);
            const double lids = 2.9 + 2.6 * static_cast<double>(unitOf(s.seed, 24)); const float b = static_cast<float>(wrapTo(t, lids));
            moves[MBlink] = smoothstep(0.0f, 0.07f, b) * (1.0f - smoothstep(0.10f, 0.22f, b)) + 0.10f * who.stoop / 0.16f;
            const float says = s.does == Does::Stand && ph >= 0.34f && ph < 0.62f ? smoothstep(0.1f, 0.5f, static_cast<float>(std::sin(t * 0.5))) : 0.0f;
            moves[MJaw] = says * 0.42f * std::abs(static_cast<float>(std::sin(t * 8.3) * std::sin(t * 5.1 + 1.0)));
            moves[MSmile] = 0.10f + 0.20f * who.face.shape[ICheekFull] + (f.child ? 0.35f : 0.0f) + 0.55f * sees * unitOf(s.seed, 25);
            moves[MBrows] = 0.30f * sees * unitOf(s.seed, 26) + 0.25f * says * static_cast<float>(std::sin(t * 1.7)), moves[MKnit] = s.does == Does::Smith || s.does == Does::Tend || s.does == Does::Fish ? 0.55f : 0.0f;
            p.lean += who.stoop, p.nod += 0.3f * who.stoop;
            // what each has with him
            const int kind = static_cast<int>(&f - (f.she ? lib.women.data() : lib.men.data()));
            const bool idle = s.does == Does::Stand || s.does == Does::Walk, crook = s.who == 9;
            if (crook || (idle && !f.she && (kind == 4 || kind == 5))) {      // a stick: it stands while the left foot does
                Vec3 e{0.33f, 0, -0.12f}; float r = 0.0f;
                if (walks) stepOf(c + 0.02f, strideOf(speed / step), 0.10f, e, r);
                tip = e, planted = true, p.hand[1] = crook || kind == 5 ? Vec3{0.30f, 0.20f, clampf(tip.z * 0.5f - 0.10f, -0.40f, 0.12f)} : Vec3{0.29f, 0.0f, clampf(tip.z * 0.55f - 0.08f, -0.40f, 0.14f)};
                if (!(crook || kind == 5)) p.hand[1].y = std::sqrt(std::max(0.86f - (p.hand[1].z - tip.z) * (p.hand[1].z - tip.z), 0.4f)) - f.hip + p.down;
                if (crook) p.hand[0] = {-0.10f, 0.10f, -0.22f};
            } else if (idle && tool < 0) {
                const float h = unitOf(s.seed, 27);
                int k = -1;
                if (light.night > 0.55f && h < 0.45f && !f.child) k = PLantern;
                else if (f.child) k = h < 0.5f ? (f.she ? PDoll : PHorse) : -1;
                else if (f.she) k = h < 0.42f ? PBasket : h < 0.55f ? PSack : h < 0.62f ? PJug : -1;
                else if (kind == 10) k = PBook;
                else if (kind == 9 || kind == 17) k = PRadio;
                else if (kind == 7) k = PRope;
                else if (kind == 13 || kind == 18) k = h < 0.5f ? PJug : -1;
                else k = h < 0.14f ? PSack : h < 0.24f ? PFlask : h < 0.32f ? PBasket : -1;
                if (k >= 0 && (walks || ph < 0.80f)) {
                    tool = lib.prop[static_cast<std::size_t>(k)], toolInHand = true, toolAt = Xf{};
                    if (k == PDoll || k == PHorse || k == PJug) p.hand[0] = {-0.055f, 0.13f, -0.215f}, p.hand[1] = {0.060f, 0.14f, -0.225f};
                    else p.hand[1] = {0.275f, -0.045f, walks ? p.hand[1].z * 0.35f - 0.02f : -0.03f};
                }
            }
        }
        figure(f, root, p, dye, ph, false, hands, s.machine ? nullptr : &who, moves);
        if (planted) { const Vec3 h = hands[1].o, e = root.point(tip); add(lib.prop[s.who == 9 || &f == &lib.men[5] ? PCrook : PStick], boneXf(h, e, root.z * -1.0f)); }
        if (tool >= 0) {
            if (toolInHand && tool == lib.prop[PLantern]) { Xf m = at(hands[1].o, face); add(tool, m, {0.5f, 0.5f, 0.5f}, 0.5f, light.night); }
            else if (toolInHand && (tool == lib.prop[PBasket] || tool == lib.prop[PSack] || tool == lib.prop[PFlask] || tool == lib.prop[PRope])) add(tool, at(hands[1].o, face + 0.15f));      // hangs straight down
            else if (toolInHand) add(tool, hands[1] * toolAt);
            else { Xf m; m = root * move(0, f.hip - p.down + (s.machine ? 0.10f : -0.02f), s.machine ? -0.55f : -0.40f); if (!s.machine) m = m * move(0, 0.12f, 0) * turnZ(1.35f) * move(0, -0.5f, 0); add(tool, m); }
        }
        (void)d;
    }

    // Something on four legs, each foot standing while it bears.
    void fourLegs(const Xf& root, int thigh, int shin, float hipY, float hx, float front, float back, float l1, float l2, float c, float stride, float lift, bool trots, Vec3 dye, float seed, bool insect = false, float hindX = 0.0f) {      // hindX: the hind ones stand closer, and pass between the others
        const float order[4] = {0.0f, 0.5f, trots ? 0.5f : 0.25f, trots ? 0.0f : 0.75f};
        for (int k = 0; k < 4; ++k) {
            const float s = k & 1 ? 1.0f : -1.0f, z = k < 2 ? front : back;
            const float wide_ = k >= 2 && hindX > 0.0f ? hindX : hx;
            Vec3 hip{s * wide_, hipY, z}, foot{s * wide_ * (insect ? 2.6f : 1.0f), 0, z * (insect ? 2.0f : 1.0f)};
            float tip = 0.0f;
            stepOf(c + order[k], stride, lift, foot, tip);
            const Vec3 knee = kneeOf(hip, foot, l1, l2, insect ? Vec3{s, 1.6f, z > 0 ? 0.7f : -0.7f} : Vec3{s * 0.1f, 0, k < 2 ? -1.0f : 1.0f});
            add(thigh, root * boneXf(hip, knee, {0, 0, -1}), dye, seed), add(shin, root * boneXf(knee, foot, {0, 0, -1}), dye, seed);
        }
    }
    void beastPose(const Beast& b, const std::shared_ptr<const Road>& road) {
        const double t = time + static_cast<double>(unitOf(b.seed, 9)) * 900.0;
        const float ph = unitOf(b.seed, 10);
        float a = 0.0f;
        const auto roam = [&](double every, float moves, float speed) { const Vec2 o = stroll(b.seed, bursts(t, every, moves), b.room, speed, &a); const float r = b.kind == Kin_::Hen || b.kind == Kin_::Cock ? 0.17f : b.kind == Kin_::Chick ? 0.06f : b.kind == Kin_::Cat ? 0.17f : b.kind == Kin_::Wader ? 0.26f : b.kind == Kin_::Sheep ? 0.46f : b.kind == Kin_::Grazer ? 0.95f : b.kind == Kin_::Spider ? 1.15f : 0.40f; return clear(&b, D2{b.at.x + static_cast<double>(o.x), b.at.z + static_cast<double>(o.y)}, r, true); };
        switch (b.kind) {
            case Kin_::Sheep: { const D2 q = roam(13.0, 0.35f, 0.42f); add(lib.sheep.pick(b.seed), at(rel(q, ground(q) + 0.012f * static_cast<float>(std::abs(std::sin(t * 3.0)))), a, 0.02f * static_cast<float>(std::sin(t * 0.8))) * grow(0.92f + 0.16f * ph), {0.6f, 0.56f, 0.48f}, ph); break; }
            case Kin_::Hen: case Kin_::Cock: case Kin_::Chick: {
                const bool small = b.kind == Kin_::Chick; const double every = small ? 2.3 : 3.4; const float speed = small ? 0.30f : 0.42f, stride = small ? 0.065f : 0.24f;
                const D2 q = roam(every, 0.35f, speed);
                const double e = t / every; const float f = static_cast<float>(e - std::floor(e)), moving = smoothstep(0.62f, 0.68f, f) * (1.0f - smoothstep(0.96f, 1.0f, f)), rest = 1.0f - moving, c = static_cast<float>(wrapTo(bursts(t, every, 0.35f) * static_cast<double>(speed / stride), 4096.0));
                const Creature& w = lib.birds[small ? 3 : b.kind == Kin_::Cock ? 0 : 1 + ((b.seed >> 9) & 1)];
                Creature::Stance s;
                gait(w, s, c, stride, small ? 0.012f : 0.045f, false, moving);
                const bool pecks = unitOf(b.seed ^ static_cast<std::uint64_t>(static_cast<std::int64_t>(std::floor(e))), 4) < 0.7f, crows = b.kind == Kin_::Cock && !pecks && light.hour > 4.0f && light.hour < 20.0f;
                const float bowed = pecks ? smoothstep(0.06f, 0.16f, f) * (1.0f - smoothstep(0.50f, 0.60f, f)) : 0.0f, crow = crows ? smoothstep(0.10f, 0.22f, f) * (1.0f - smoothstep(0.42f, 0.56f, f)) : 0.0f, tap = 0.5f + 0.5f * static_cast<float>(std::sin(t * 8.5 + static_cast<double>(ph * 6.0f)));
                s.pitch = -0.50f * bowed + 0.16f * crow, s.neckUp = -(0.75f + 0.35f * tap) * bowed + 0.22f * crow - 0.14f * std::sin(c * kTau * 2.0f) * moving, s.headUp = 0.35f * bowed + 0.25f * crow + 0.14f * std::sin(c * kTau * 2.0f) * moving;
                s.headTurn = 0.7f * rest * (1.0f - bowed) * static_cast<float>(std::tanh(3.0 * std::sin(t * 0.9 + static_cast<double>(ph) * 9.0))), s.roll = 0.05f * std::sin(c * kTau) * moving, s.down = small ? 0.0f : 0.004f + 0.004f * std::sin(c * kTau * 2.0f) * moving;
                creature(w, at(rel(q, ground(q)), a) * grow(small ? 0.92f + 0.2f * ph : 0.94f + 0.12f * ph), s, ph);
                break;
            }
            case Kin_::Cat: case Kin_::Dog: {
                const bool dog_ = b.kind == Kin_::Dog; if (!dog_) break;      // (the cats as modelled were turned down: none in the village until they are made again)
                const double every = dog_ ? 19.0 : 16.0; const float moves = 0.32f, speed = dog_ ? 0.85f : 0.55f, stride = dog_ ? 0.62f : 0.32f;
                const D2 q = roam(every, moves, speed);
                const double e = t / every; const float f = static_cast<float>(e - std::floor(e)), moving = smoothstep(0.69f, 0.73f, f) * (1.0f - smoothstep(0.96f, 1.0f, f)), c = static_cast<float>(wrapTo(bursts(t, every, moves) * static_cast<double>(speed / stride), 4096.0));
                const float down = smoothstep(0.05f, 0.13f, f) * (1.0f - smoothstep(0.58f, 0.66f, f)), what = unitOf(b.seed ^ (static_cast<std::uint64_t>(static_cast<std::int64_t>(std::floor(e))) * 31u), 4);
                const float sit = what < 0.50f ? down : 0.0f, lie = what > 0.68f ? down : 0.0f;
                Creature::Stance s = dog_ ? resting(lib.ironDog, sit, lie, true) : resting(lib.cats[(b.seed >> 9) & 3], sit, lie, false);
                const Creature& w = dog_ ? lib.ironDog : lib.cats[(b.seed >> 9) & 3];
                gait(w, s, c, stride, dog_ ? 0.075f : 0.030f, false, moving);
                const float calm = static_cast<float>(std::sin(t * 0.37 + static_cast<double>(ph) * 7.0));
                s.neckTurn += 0.45f * calm * (1.0f - moving), s.headTurn += 0.25f * static_cast<float>(std::sin(t * 0.53)) * (1.0f - moving), s.tailTurn += (dog_ ? 0.45f * static_cast<float>(std::sin(t * 7.0)) * (0.35f + 0.65f * sit) : 0.22f * static_cast<float>(std::sin(t * 1.3))), s.tailUp += (dog_ ? 0.35f : 0.80f) * moving, s.tailCurl += 0.35f * moving, s.down += 0.004f * std::sin(c * kTau * 2.0f) * moving, s.headUp += 0.03f * std::sin(c * kTau * 2.0f) * moving;
                creature(w, at(rel(q, ground(q)), a, tilted(&b, std::atan2(ground(go(q, a, 0.25f)) - ground(go(q, a, -0.25f)), 0.5f))) * grow(dog_ ? 1.0f : 0.95f + 0.12f * ph), s, ph, dog_ ? 0.35f + 0.65f * light.night : 0.0f);
                break;
            }
            case Kin_::Wader: { const D2 q = roam(9.0, 0.4f, 0.35f); const float h = std::max(ground(q), -0.25f), peck = 0.35f * smoothstep(0.75f, 0.95f, static_cast<float>(std::sin(t * 0.7))); add(lib.wader.pick(b.seed), at(rel(q, h), a, -peck), {0.5f, 0.5f, 0.5f}, ph); break; }
            case Kin_::Grazer: {
                const double every = 17.0, w = bursts(t, every, 0.45f);
                const D2 q = roam(every, 0.45f, 0.75f);
                const float f = static_cast<float>(t / every - std::floor(t / every)), moving = smoothstep(0.55f, 0.62f, f) * (1.0f - smoothstep(0.93f, 1.0f, f)), h = ground(q), graze = 1.0f - smoothstep(0.42f, 0.58f, f) + smoothstep(0.97f, 1.0f, f);
                const Xf root = at(rel(q, h), a, tilted(&b, std::atan2(ground(go(q, a, 0.6f)) - ground(go(q, a, -0.6f)), 1.2f)));
                const Xf body = root * move(0, 1.20f + 0.015f * static_cast<float>(std::sin(w * 7.0)) * moving, 0);
                add(lib.grazerBody, body), add(lib.grazerNeck, body * move(0, 0.10f, -0.78f) * turnY(0.4f * static_cast<float>(std::sin(t * 0.19))) * turnX(1.55f * graze * smoothstep(0.1f, 0.4f, ph + 0.25f)));
                fourLegs(root, lib.grazerThigh, lib.grazerShin, 1.10f, 0.20f, -0.66f, 0.66f, 0.50f, 0.62f, static_cast<float>(w * 0.62), 1.1f * moving, 0.16f * moving, false, {0.5f, 0.5f, 0.5f}, ph);
                break;
            }
            case Kin_::Spider: {
                const double w = bursts(t, 11.0, 0.5f);
                const D2 q = roam(11.0, 0.5f, 0.55f);
                const float f = static_cast<float>(t / 11.0 - std::floor(t / 11.0)), moving = smoothstep(0.5f, 0.58f, f) * (1.0f - smoothstep(0.94f, 1.0f, f)), h = ground(q);
                const Xf root = at(rel(q, h), a);
                const Folk& l = lib.hands[0];
                add(lib.spider.first, root * move(0, 1.28f + 0.03f * static_cast<float>(std::sin(t * 1.3)), 0), {0.5f, 0.5f, 0.5f}, ph, 1.0f);
                fourLegs(root, l.thigh, l.shin, 1.20f, 0.38f, -0.32f, 0.32f, l.legLong * 1.35f, 0.62f, static_cast<float>(w * 0.55), 0.9f * moving, 0.16f * moving, true, {0.5f, 0.5f, 0.5f}, ph, true);
                break;
            }
            case Kin_::Drone: { const Vec2 o = stroll(b.seed, t, b.room, 1.6f, &a); const D2 q{b.at.x + static_cast<double>(o.x), b.at.z + static_cast<double>(o.y)}; add(lib.drone.first, at(rel(q, ground(q) + 4.2f + 1.6f * ph + 0.35f * static_cast<float>(std::sin(t * 0.5))), a, -0.07f, 0.05f * static_cast<float>(std::sin(t * 0.9))), {0.5f, 0.5f, 0.5f}, ph, 1.0f); break; }
            case Kin_::Carrier: {
                const double w = bursts(t, 14.0, 0.7f);
                const D2 q = roam(14.0, 0.7f, 0.9f);
                const float f = static_cast<float>(t / 14.0 - std::floor(t / 14.0)), moving = smoothstep(0.3f, 0.36f, f) * (1.0f - smoothstep(0.94f, 1.0f, f));
                const Xf root = at(rel(q, path(q)), a);
                add(lib.carrierBody, root * move(0, 0.56f, 0), {0.5f, 0.5f, 0.5f}, ph, 0.8f), fourLegs(root, lib.dogThigh, lib.dogShin, 0.48f, 0.21f, -0.20f, 0.20f, 0.235f, 0.30f, static_cast<float>(w * 1.6), 0.5f * moving, 0.07f * moving, true, {0.5f, 0.5f, 0.5f}, ph, false, 0.095f);
                break;
            }
            case Kin_::Autocart: add(lib.autocart.first, at(rel(b.at, ground(b.at)), unitOf(b.seed, 5) * kTau)); break;
            case Kin_::Duck: { const Vec2 o = stroll(b.seed, bursts(t, 8.0, 0.8f), b.room, 0.35f, &a); const D2 q{b.at.x + static_cast<double>(o.x) * 0.6, b.at.z + static_cast<double>(o.y) * 0.6}; add(lib.duck.pick(b.seed), at(rel(q, water(b.at) + 0.008f * static_cast<float>(std::sin(t * 2.0))), a, 0.02f * static_cast<float>(std::sin(t * 1.4))), {0.5f, 0.5f, 0.5f}, ph); break; }
            case Kin_::Oxen: {
                if (!road) break;
                const float whole = road->length(), room = std::max(whole * 0.5f - 60.0f, 10.0f), speed = 0.95f;
                const Going g = thereAndBack(t, speed, room);
                const float m = whole * 0.5f + g.along, dir = std::cos(g.face) > 0.0f ? 1.0f : -1.0f;
                float y0 = 0.0f; const D2 q = go(road->at(m, &y0), y0, 0.0f, 0.35f * dir);
                if (!within(q) && apart(q, {scene.x, scene.z}) > 1800.0f) break;
                const float face = y0 + g.face, hq = path(q), c = g.along * dir / 1.5f;
                const auto slope = [&](D2 e, float fw) { return std::atan2(path(go(e, face, fw)) - path(go(e, face, -fw)), 2.0f * fw); };
                const Xf cart_ = at(rel(q, hq), face, slope(q, 2.0f));
                add(lib.wagon.first, cart_, {0.5f, 0.5f, 0.5f}, ph);
                {   // the chumak walks beside them, a rope in his hand
                    const Folk& f = lib.men[7];
                    const D2 e = go(q, face, 3.1f, -1.75f);
                    Pose p; walkPose(p, c, speed, f.hipWide);
                    p.hand[1] = {0.27f, 0.10f, -0.26f}, p.turn += 0.45f * static_cast<float>(std::sin(t * 0.3));
                    const HumanProfile h = humanOf(b.seed, 7, f.she, f.age, f.child, f.exact);
                    Xf hands[2];
                    figure(f, at(rel(e, path(e)), face) * grow(f.size), p, {0.1f, 0.1f, 0.1f}, ph, false, hands, &h);
                    add(lib.prop[PRope], at(hands[0].o, face + 0.15f));
                }
                for (const float s : {-1.0f, 1.0f}) {
                    const D2 e = go(q, face, 4.75f, s * 0.62f);
                    const float cyc = c + (s > 0 ? 0.3f : 0.0f);
                    Creature::Stance o;
                    gait(lib.oxen, o, cyc, 1.5f, 0.11f, false, 1.0f);
                    o.down = 0.035f + 0.010f * std::sin(cyc * kTau * 2.0f), o.neckUp = -0.10f + 0.045f * std::sin(cyc * kTau * 2.0f + 0.7f), o.headUp = 0.04f * std::sin(cyc * kTau * 2.0f), o.headTurn = 0.10f * static_cast<float>(std::sin(t * 0.7 + static_cast<double>(s))), o.roll = 0.015f * std::sin(cyc * kTau), o.tailTurn = 0.35f * static_cast<float>(std::sin(t * 1.1 + static_cast<double>(s) * 2.0));
                    creature(lib.oxen, at(rel(e, path(e)), face, slope(e, 0.7f)), o, ph);
                }
                break;
            }
        }
    }

    void flights() {      // gulls along the shore, swallows and larks over the land, airships, and the fortress
        const double x = scene.x, z = scene.z;
        const bool light_ = light.night < 0.7f;
        const double coast = land->coast(x);
        if (light_ && std::abs(z - coast) < 1300.0) {
            const int c = static_cast<int>(std::floor(x / 260.0));
            for (int k = c - 3; k <= c + 3; ++k) for (int n = 0; n < 5; ++n) {
                const std::uint64_t h = hashCoord(0x6011u + static_cast<std::uint64_t>(n), k, 1);
                const double cx = (k + static_cast<double>(unitOf(h, 1))) * 260.0, cz = land->coast(cx) + 20.0 - 90.0 * static_cast<double>(unitOf(h, 2)) + 60.0;
                const float r = 14.0f + 46.0f * unitOf(h, 3), sp = 9.0f + 3.0f * unitOf(h, 4), dir = unitOf(h, 5) > 0.5f ? 1.0f : -1.0f;
                const float a = static_cast<float>(wrapTo(time * static_cast<double>(sp / r) + static_cast<double>(unitOf(h, 6) * kTau), 6.283185307)) * dir;
                const D2 q{cx + static_cast<double>(r * std::cos(a)) + 30.0 * std::sin(time * 0.02 + n), cz + static_cast<double>(r * 0.8f * std::sin(a))};
                const float up = std::max(land->cliff(cx) * 0.8f, 4.0f) + 8.0f + 16.0f * unitOf(h, 7) + 3.0f * static_cast<float>(std::sin(time * 0.21 + static_cast<double>(n))), face = std::atan2(-std::sin(a) * dir, -0.8f * std::cos(a) * dir);
                const double w = time * 0.55 + static_cast<double>(unitOf(h, 8)) * 9.0; const float flap = smoothstep(0.35f, 0.75f, static_cast<float>(std::sin(w * 0.8))), beat = static_cast<float>(std::sin(w * 14.0));
                const Xf b = at(rel(q, up), face, 0.03f, -dir * 0.32f);
                add(lib.gullBody, b);
                for (const float s : {-1.0f, 1.0f}) {
                    const float u = 0.16f + flap * 0.48f * beat, e = -0.20f + flap * 0.40f * static_cast<float>(std::sin(w * 14.0 - 0.9));
                    Xf m; if (s < 0) m.x.x = -1.0f;
                    const Xf arm = b * m * move(0.06f, 0.05f, 0) * turnZ(u);
                    add(lib.gullArm, arm), add(lib.gullHand, arm * move(0.76f, 0, 0) * turnZ(e));
                }
            }
        }
        if (light_ && z < coast + 40.0) {
            const int c = static_cast<int>(std::floor(x / 90.0)), e = static_cast<int>(std::floor(z / 90.0));
            for (int a = c - 1; a <= c + 1; ++a) for (int b = e - 1; b <= e + 1; ++b) for (int n = 0; n < 2; ++n) {
                const std::uint64_t h = hashCoord(0x50D6u + static_cast<std::uint64_t>(n), a, b);
                const float r = 9.0f + 17.0f * unitOf(h, 3), sp = 8.5f, dir = unitOf(h, 5) > 0.5f ? 1.0f : -1.0f, q0 = static_cast<float>(wrapTo(time * static_cast<double>(sp / r) + static_cast<double>(unitOf(h, 6)) * 6.0, 6.283185307)) * dir;
                const D2 q{(a + static_cast<double>(unitOf(h, 1))) * 90.0 + static_cast<double>(r * std::cos(q0)), (b + static_cast<double>(unitOf(h, 2))) * 90.0 + static_cast<double>(r * std::sin(q0 * 1.0f) * 0.7f)};
                if (!within(q)) continue;
                const Xf bird = at(rel(q, std::max(ground(q), 0.0f) + 5.0f + 7.0f * unitOf(h, 7) + 2.0f * std::sin(q0 * 3.0f)), std::atan2(-std::sin(q0) * dir, -0.7f * std::cos(q0) * dir), 0.1f * std::cos(q0 * 3.0f), -dir * 0.5f);
                const float beat = 0.75f * static_cast<float>(std::sin(time * 38.0 + static_cast<double>(n) * 2.0 + static_cast<double>(unitOf(h, 8)) * 6.0)) * smoothstep(-0.2f, 0.3f, static_cast<float>(std::sin(time * 1.9 + static_cast<double>(unitOf(h, 9)) * 6.0))) + 0.1f;
                const Vec3 dye = n ? Vec3{0.05f, 0.055f, 0.08f} : Vec3{0.24f, 0.17f, 0.10f};
                add(lib.songBody, bird, dye);
                for (const float s : {-1.0f, 1.0f}) { Xf m; if (s < 0) m.x.x = -1.0f; add(lib.songWing, bird * m * move(0.02f, 0.012f, 0) * turnZ(beat), dye); }
            }
        }
        {
            const int c = static_cast<int>(std::floor(x / 5200.0)), e = static_cast<int>(std::floor(z / 5200.0));
            for (int a = c - 2; a <= c + 2; ++a) for (int b = e - 2; b <= e + 2; ++b) {
                const std::uint64_t h = hashCoord(0xA125u, a, b);
                if (unitOf(h, 0) > 0.62f) continue;
                const float r = 1500.0f + 1500.0f * unitOf(h, 3), sp = 5.0f + 4.0f * unitOf(h, 4), dir = unitOf(h, 5) > 0.5f ? 1.0f : -1.0f, q0 = static_cast<float>(wrapTo(time * static_cast<double>(sp / r) + static_cast<double>(unitOf(h, 6)) * 6.0, 6.283185307)) * dir;
                const D2 q{(a + static_cast<double>(unitOf(h, 1))) * 5200.0 + static_cast<double>(r * std::cos(q0)), (b + static_cast<double>(unitOf(h, 2))) * 5200.0 + static_cast<double>(r * std::sin(q0))};
                add(lib.airship.pick(h >> 11), at(rel(q, 250.0f + 260.0f * unitOf(h, 7) + 8.0f * static_cast<float>(std::sin(time * 0.05 + static_cast<double>(a)))), std::atan2(-std::sin(q0) * dir, -std::cos(q0) * dir), 0.0f, 0.02f * static_cast<float>(std::sin(time * 0.11))), {0.5f, 0.5f, 0.5f}, unitOf(h, 8), 0.5f + light.night);
            }
            const double k = std::floor((x + 15000.0) / 34000.0);
            for (double n = k - 1.0; n <= k + 1.0; n += 1.0) { const double fx = 5100.0 + n * 34000.0; add(lib.fortress.first + (static_cast<int>(n) & 1), at(rel({fx, 5200.0 + 900.0 * std::sin(n * 2.0)}, 560.0f), 0.12f + static_cast<float>(n)) * grow(1.7f), {0.5f, 0.5f, 0.5f}, 0.3f, light.night); }
        }
    }

    void puffs() {
        scene.puffs.clear();
        const float h = light.hour, hearth = std::max({smoothstep(4.8f, 6.0f, h) * (1.0f - smoothstep(9.0f, 11.0f, h)), 0.75f * smoothstep(15.5f, 17.5f, h) * (1.0f - smoothstep(22.5f, 24.0f, h)), 0.25f});
        const Vec3 gone = Vec3{0.85f, 0.10f, 0.35f} * light.wind;
        for (const auto& b : renderer->around(scene.x, scene.z, 620.0)) {
            for (const Smoke& s : b->smokes) {
                if (unitOf(s.seed, 1) > 0.25f + 0.75f * hearth) continue;
                const float d = apart(s.at, {scene.x, scene.z});
                if (d > 640.0f) continue;
                const Vec3 o = rel(s.at, s.y);
                constexpr int kN = 16;
                for (int k = 0; k < kN; ++k) {
                    const float u = static_cast<float>(wrapTo(time * 0.055 + (static_cast<double>(k) + static_cast<double>(unitOf(s.seed, k + 20)) * 0.5) / kN, 1.0)), age = u * 18.0f, sw = unitOf(s.seed, k + 50) * kTau;
                    Puff p;
                    p.at = o + Vec3{gone.x * age * (0.35f + 0.65f * u) + 0.25f * age * 0.12f * std::sin(age * 0.5f + sw), age * (0.62f - 0.24f * u) + 0.2f, gone.z * age * (0.35f + 0.65f * u) + 0.03f * age * std::cos(age * 0.4f + sw)};
                    p.size = 0.16f + 1.9f * std::pow(u, 0.85f), p.thick = 0.42f * smoothstep(0.0f, 0.04f, u) * std::pow(1.0f - u, 1.6f) * (1.0f - smoothstep(420.0f, 620.0f, d)), p.tint = {0.42f, 0.42f, 0.44f}, p.turn = sw + age * 0.12f, p.seed = unitOf(s.seed, k + 80);
                    scene.puffs.push_back(p);
                }
            }
            if (light.night > 0.05f) for (const Lamp& l : b->lamps) {
                const float d = apart(l.at, {scene.x, scene.z}), g = lampLit(light, l.window ? 150 : 255, static_cast<std::uint8_t>(static_cast<int>(l.at.x * 7.0) & 255));
                if (g <= 0.01f || d > 600.0f || l.window) continue;
                scene.puffs.push_back({rel(l.at, l.y), 1.5f, {1.0f, 0.55f, 0.20f}, 0.32f * g * (1.0f - smoothstep(400.0f, 600.0f, d)), 1.0f, 0, 0, 0});
            }
        }
        if (rain > 0.01f) {
            constexpr double kBox = 26.0;
            const int n = static_cast<int>(2600.0f * rain);
            for (int k = 0; k < n; ++k) {
                const double fx = static_cast<double>(unitOf(k, 1)) * kBox + time * 1.0, fz = static_cast<double>(unitOf(k, 2)) * kBox + time * 0.4, fy = static_cast<double>(unitOf(k, 3)) * kBox - time * 8.6;
                const Vec3 p{static_cast<float>(wrapTo(fx - scene.x, kBox) - 13.0), static_cast<float>(wrapTo(fy - scene.y, kBox) - 13.0), static_cast<float>(wrapTo(fz - scene.z, kBox) - 13.0)};
                const float d = length(p), edge = 1.0f - smoothstep(9.0f, 13.0f, std::max({std::abs(p.x), std::abs(p.y), std::abs(p.z)}));
                scene.puffs.push_back({p, 0.0035f + 0.0012f * d, {0.5f, 0.5f, 0.5f}, 0.30f * edge * smoothstep(0.6f, 2.0f, d), 2.0f, 0, 0, 0.16f});
            }
        }
        std::sort(scene.puffs.begin(), scene.puffs.end(), [](const Puff& a, const Puff& b) { return dot(a.at, a.at) > dot(b.at, b.at); });
    }

    bool inView(Vec3 p) const { for (int k = 0; k < lastN; ++k) { const Vec3 f = last[k].basis.z * -1.0f; const float l = length(p); if (dot(p, f) > l * 0.45f) return true; } return false; }
    void everybody() {
        scene.actors.clear(), scene.bones.clear();
        crowdBegins();
        const D2 c{scene.x, scene.z};
        const auto near_ = renderer->around(c.x, c.z, 330.0);
        std::erase_if(souls, [&](const auto& e) { return std::none_of(near_.begin(), near_.end(), [&](const auto& b) { return b.get() == e.first; }); });
        for (const auto& b : near_) {
            auto& now = souls[b.get()];
            if (now.size() != b->souls.size()) {
                now.assign(b->souls.size(), {});
                for (std::size_t k = 0; k < now.size(); ++k) if (const Soul& s = b->souls[k]; (s.does == Does::Walk || s.does == Does::Carry) && s.room > 15.0f && within(s.at)) {
                    const RoadNear r = land->road(*local, s.at.x, s.at.z);
                    if (r.d < 6.0f) for (const auto& g : local->segs) if (std::abs(g.road->half - r.half) < 1e-3f && r.s <= g.road->length() + 1.0f && apart(g.road->at(r.s), s.at) < r.d + 1.5f) { now[k].road = g.road, now[k].s0 = r.s; break; }
                    if (!now[k].road && s.room > 30.0f) now[k].known = false;
                }
            }
            for (std::size_t k = 0; k < now.size(); ++k) {
                const Soul& s = b->souls[k];
                const float d = apart(s.at, c);
                if (d > 330.0f || !within(s.at)) continue;
                // when he goes in for the night, and comes out: never while one looks
                const float e = unitOf(s.seed, 12), h = light.hour, out = (s.does == Does::Sit || s.does == Does::Fish ? 6.4f : 5.0f) + 1.2f * e, home = (s.machine ? 21.5f : s.does == Does::Hoe || s.does == Does::Rake || s.does == Does::Reap ? 20.2f : 21.3f) + 1.6f * e;
                const bool due = h > out && h < home && !(rain > 0.4f && !s.machine && e > 0.35f);
                if (!now[k].known) now[k].here = due, now[k].known = true;
                else if (now[k].here != due && (d > 150.0f || !inView(rel(s.at, static_cast<float>(scene.y))))) now[k].here = due;
                if (now[k].here) soulPose(s, now[k], d, c);
            }
            for (const Beast& a : b->beasts) if (a.kind != Kin_::Oxen && within(a.at) && apart(a.at, c) < 340.0f) beastPose(a, nullptr);
        }
        for (const auto& b : renderer->around(c.x, c.z, 1500.0)) {
            for (const Beast& a : b->beasts) if (a.kind == Kin_::Oxen) {
                auto& r = beastRoads[b.get()];
                if (r.empty()) { std::shared_ptr<const Road> best; float d = 1e9f; const int i = Land::cellI(a.at.x), j = land->cellJ(a.at.x, a.at.z); for (int p = i - 2; p <= i + 2; ++p) for (int q = std::max(j - 2, 0); q <= j + 2; ++q) for (const auto& e : land->cell(p, q)->roads) for (std::size_t k = 0; k < e->p.size(); ++k) if (const float o = apart(e->p[k], a.at); o < d) d = o, best = e; r.push_back(best); }
                beastPose(a, r[0]);
            }
            for (const Engine_& e : b->engines) {      // round and round its field, by day
                const float work = smoothstep(5.5f, 6.0f, light.hour) * (1.0f - smoothstep(21.0f, 21.4f, light.hour)), r = 27.0f, a = static_cast<float>(wrapTo(time * 0.045 * static_cast<double>(1.0f), 6.283185307));
                const D2 q{e.at.x + static_cast<double>(r * std::cos(a)), e.at.z + static_cast<double>(r * std::sin(a))};
                if (apart(q, c) > 1500.0f) continue;
                const float face = std::atan2(-std::sin(a), -std::cos(a)), h = within(q) ? ground(q) : land->height(land->near(q.x - 2, q.z - 2, q.x + 2, q.z + 2), q.x, q.z);
                const Xf m = at(rel(q, h), face);
                add(lib.harvester.first, m, {0.5f, 0.5f, 0.5f}, 0.4f, std::max(light.night, 0.3f * work)), add(lib.reel.first, m * move(0, 1.55f, -7.4f) * turnX(-static_cast<float>(wrapTo(time * 1.4, 6.283185307))));
                for (int k = 0; k < 9; ++k) { const float u = static_cast<float>(wrapTo(time * 0.16 + k / 9.0, 1.0)); scene.puffs.push_back({m.point({(unitOf(e.seed, k) - 0.5f) * 7.0f, 0.8f + 2.2f * u, 4.5f + 9.0f * u}), 0.8f + 2.6f * u, {0.50f, 0.42f, 0.28f}, 0.10f * smoothstep(0.0f, 0.1f, u) * (1.0f - u), 0, unitOf(e.seed, k + 9) * 6.0f, unitOf(e.seed, k + 20), 0}); }
            }
        }
        if (beastRoads.size() > 400) beastRoads.clear();
        flights();
        if (static const char* const zoo = std::getenv("MC_ZOO"); zoo) {      // (development) the beasts in a row: 0 cats, 1 poultry, 2 the dog, 3 the oxen
            const int what = std::atoi(zoo); const float near_ = std::getenv("MC_NEAR") ? static_cast<float>(std::atof(std::getenv("MC_NEAR"))) : 1.2f, turned = std::getenv("MC_TURN") ? static_cast<float>(std::atof(std::getenv("MC_TURN"))) : 2.2f;
            for (int k = 0; k < (what == 3 ? 2 : 4); ++k) {
                const D2 q = go(me, yaw, near_, (static_cast<float>(k) - (what == 3 ? 0.5f : 1.5f)) * (what == 0 ? 0.42f : what == 1 ? 0.36f : what == 2 ? 0.75f : 2.2f));
                const float up_ = std::getenv("MC_UP") ? static_cast<float>(std::atof(std::getenv("MC_UP"))) : 0.0f; const Creature& w = what == 0 ? lib.cats[static_cast<std::size_t>(k)] : what == 1 ? lib.birds[static_cast<std::size_t>(k)] : what == 2 ? lib.ironDog : lib.oxen;
                Creature::Stance s; if (what == 0 || what == 2) s = resting(w, k == 1 ? 1.0f : 0.0f, k == 2 ? 1.0f : 0.0f, what == 2);
                if (k == 3 || (what == 3 && k == 1)) gait(w, s, 0.2f, what == 0 ? 0.32f : what == 1 ? 0.065f : what == 2 ? 0.62f : 1.4f, what == 0 ? 0.03f : what == 1 ? 0.012f : 0.08f, false, 1.0f);
                creature(w, at(rel(q, ground(q) + up_), yaw + turned + (std::getenv("MC_STEP") ? static_cast<float>(k) * 1.2f : 0.0f)), s, 0.3f);
            }
        }
        if (static const char* const row = std::getenv("MC_HEADS"); row) {      // (development) the faces: heads alone, each from before, from half beside and from the side. "person,person,..."; a number after a colon is whose face it is
            const auto num = [](const char* e, float o) { const char* v = std::getenv(e); return v ? static_cast<float>(std::atof(v)) : o; };
            std::vector<const Folk*> all; for (const Folk& e : lib.men) all.push_back(&e); for (const Folk& e : lib.women) all.push_back(&e); all.push_back(&lib.walker);
            struct One { int who; std::uint64_t seed; }; std::vector<One> ones;
            for (const char* c = row; *c;) { char* e; One o{static_cast<int>(std::strtol(c, &e, 10)), 0}; c = e; if (*c == ':') o.seed = static_cast<std::uint64_t>(std::strtol(c + 1, &e, 10)), c = e; if (*c == ',') ++c; ones.push_back(o); }
            const float near_ = num("MC_NEAR", 1.0f), step = num("MC_WIDE", 0.34f), high = num("MC_HIGH", 0.33f); const bool down = ones.size() > 2;      // many: a column to each; few: a row
            const Basis b = basisFromYawPitch(camYaw, camPitch);
            headsOnly = true;
            const bool back = std::getenv("MC_BACK") != nullptr;      // (a fourth view, from behind)
            for (std::size_t k = 0; k < ones.size(); ++k) for (int v = 0; v < (back ? 4 : 3); ++v) {
                const Folk& e = *all[static_cast<std::size_t>(std::clamp(ones[k].who, 0, static_cast<int>(all.size()) - 1))];
                const float n = static_cast<float>(ones.size()), x = down ? (static_cast<float>(k) - 0.5f * (n - 1.0f)) * step : (static_cast<float>(v) - 1.0f) * step, u = down ? ((back ? 1.5f : 1.0f) - static_cast<float>(v)) * high : (0.5f * (n - 1.0f) - static_cast<float>(k)) * high;
                const Vec3 mid = Vec3{static_cast<float>(eye.x - scene.x), static_cast<float>(eyeY - scene.y), static_cast<float>(eye.z - scene.z)} + b.z * -near_ + b.x * x + b.y * u;
                const HumanProfile h = humanOf(ones[k].seed, ones[k].who, e.she, e.age, e.child, e.exact);
                std::array<float, kMoves> mv{}; if (const char* s = std::getenv("MC_MOVE")) for (int q = 0; q < static_cast<int>(kMoves) && *s; ++q) { char* z; mv[static_cast<std::size_t>(q)] = std::strtof(s, &z), s = *z == ',' ? z + 1 : z; }
                Pose p; const float size = e.size * (e.exact ? 1.0f : 1.0f);
                figure(e, at(mid - Vec3{0, e.face * size, 0}, camYaw + kPi + std::atan2(x, near_) + (v == 0 ? 0.0f : v == 1 ? 0.80f : v == 2 ? 1.5708f : 3.1416f) + num("MC_TURN", 0.0f)) * grow(size), p, {0.1f, 0.1f, 0.1f}, 0.1f, false, nullptr, ones[k].seed ? &h : nullptr, mv);
            }
            headsOnly = false;
        }
        static const char* const cast = std::getenv("MC_CAST");      // (development) everybody in a row before the walker, from the one of this number on
        if (cast) {
            std::vector<const Folk*> all; if (std::string(cast) == "plain") { for (const Folk& e : lib.plain) all.push_back(&e); } else { for (const Folk& e : lib.men) all.push_back(&e); for (const Folk& e : lib.women) all.push_back(&e); all.push_back(&lib.walker); }      // "plain": the laboratory's three
            const int from = std::atoi(cast), many = std::getenv("MC_MANY") ? std::atoi(std::getenv("MC_MANY")) : 6;
            for (int k = 0; k < many && from + k < static_cast<int>(all.size()); ++k) {
                Pose p; const Folk& e = *all[static_cast<std::size_t>(from + k)];
                if (std::getenv("MC_STEP")) walkPose(p, 0.17f * static_cast<float>(k), 1.2f, e.hipWide);
                if (std::getenv("MC_SIT")) p.down = e.hip - 0.47f / (e.child ? e.size : 1.0f) - 0.13f, p.foot[0] = {-0.11f, 0, -0.44f}, p.foot[1] = {0.12f, 0, -0.38f}, p.hand[0] = {-0.13f, 0.10f, -0.32f}, p.hand[1] = {0.13f, 0.10f, -0.32f};
                const D2 q = go(me, yaw, std::getenv("MC_NEAR") ? static_cast<float>(std::atof(std::getenv("MC_NEAR"))) : 3.2f, (static_cast<float>(k) - 0.5f * static_cast<float>(many - 1)) * (many > 3 ? 0.85f : 0.55f));
                const HumanProfile h = humanOf(static_cast<std::uint64_t>(std::getenv("MC_SEED") ? std::atoi(std::getenv("MC_SEED")) + k * 7919 : 0), 0, e.she, e.age, e.child, e.exact);
                std::array<float, kMoves> mv{}; if (std::getenv("MC_FACE")) mv[static_cast<std::size_t>(std::atoi(std::getenv("MC_FACE")) + k)] = 1.0f;
                const D2 gone = std::getenv("MC_SAME") ? q : q; const Folk& ee = std::getenv("MC_SAME") ? *all[static_cast<std::size_t>(from)] : e;
                figure(ee, at(rel(gone, ground(gone)) + Vec3{0, std::getenv("MC_LIFT") ? static_cast<float>(std::atof(std::getenv("MC_LIFT"))) : 0.0f, 0}, yaw + (std::getenv("MC_TURN") ? static_cast<float>(std::atof(std::getenv("MC_TURN"))) : kPi)) * grow(ee.size), p, {0.1f, 0.1f, 0.1f}, 0.1f * static_cast<float>(k), false, nullptr, std::getenv("MC_SEED") ? &h : nullptr, mv);
            }
        }
        // the walker, his companion, his cart, and what lies about
        const bool showMe = !(mode == Mode::Walk && (own || headset));
        if (cart.there) add(lib.autocart.first, at(rel(cart.p, static_cast<float>(cart.y)), cart.yaw, cart.pitch, -cart.roll), {0.5f, 0.5f, 0.5f}, 0.2f, light.night);
        {
            Pose p;
            const Folk& f = lib.walker;
            Xf root;
            if (cart.ridden) {
                root = at(rel(cart.p, static_cast<float>(cart.y)), cart.yaw, cart.pitch, -cart.roll) * move(0, 0.80f, -0.35f);
                p.down = f.hip - 0.13f, p.foot[0] = {-0.12f, -0.32f, -0.40f}, p.foot[1] = {0.12f, -0.32f, -0.38f}, p.lean = 0.06f, p.hand[0] = {-0.14f, 0.14f, -0.36f}, p.hand[1] = {0.14f, 0.14f, -0.36f}, p.skirt = 0.95f;
            } else {
                root = at(rel(me, static_cast<float>(y)), yaw);
                p.foot[0] = {-0.105f, 0, -0.03f}, p.foot[1] = {0.115f, 0, 0.03f};
                p.side = 0.01f * static_cast<float>(std::sin(time * 0.4)), p.lean = 0.012f * static_cast<float>(std::sin(time * 1.4));
                if (swims) {
                    const float a = static_cast<float>(wrapTo(time * 1.1, 1.0));
                    p.lean = 0.65f + 0.35f * std::min(pace, 1.0f), p.hand[0] = {-0.30f * std::sin(a * kTau) - 0.25f, 0.55f, -0.40f - 0.14f * std::cos(a * kTau)}, p.hand[1] = {0.30f * std::sin(a * kTau) + 0.25f, 0.55f, -0.40f - 0.14f * std::cos(a * kTau)}, p.foot[0] = {-0.12f, 0.30f, 0.55f + 0.12f * std::sin(a * kTau)}, p.foot[1] = {0.12f, 0.30f, 0.55f - 0.12f * std::sin(a * kTau)}, p.nod = 0.5f, p.skirt = -0.8f;
                } else if (!grounded && std::abs(vy) > 0.8f) p.foot[0] = {-0.12f, 0.16f, -0.14f}, p.foot[1] = {0.12f, 0.10f, 0.16f}, p.hand[0] = {-0.42f, 0.18f, -0.12f}, p.hand[1] = {0.42f, 0.18f, -0.12f}, p.skirt = -0.1f;
                else {
                    walkPose(p, cycle, pace, f.hipWide);
                    p.down += landed * 0.22f;
                    for (int k = 0; k < 2; ++k) {      // each foot on its own ground
                        const D2 q = go(me, yaw, -p.foot[k].z, p.foot[k].x);
                        p.foot[k].y += clampf(floorAt(q, static_cast<float>(y)) - static_cast<float>(y), -0.30f, 0.30f);
                    }
                    p.down += clampf(-std::min(p.foot[0].y, p.foot[1].y), 0.0f, 0.22f);
                }
            }
            p.turn = looksTo, p.nod += looksUp;
            const bool cane = !cart.ridden && held < 0 && !swims && pace < 2.4f;
            Vec3 tip;
            if (held >= 0) { const Body& b = bodies[static_cast<std::size_t>(held)]; const float w = std::min(b.half.x, 0.30f); p.hand[0] = {-w, 0.06f, -0.34f}, p.hand[1] = {w, 0.06f, -0.34f}, p.lean -= 0.05f; }
            else if (cane) {      // the stick goes with the left foot, and stands while that one bears
                Vec3 s{0.34f, 0, -0.10f}; float q;
                const float much = smoothstep(0.05f, 0.7f, pace);
                stepOf(cycle + 0.02f, strideOf(pace) * much, 0.12f * much, s, q);
                tip = s; tip.y += clampf(floorAt(go(me, yaw, -s.z, s.x), static_cast<float>(y)) - static_cast<float>(y), -0.25f, 0.25f);
                p.hand[1] = Vec3{0.30f, 0.0f, clampf(tip.z * 0.55f - 0.08f, -0.42f, 0.16f)}, p.hand[1].y = std::sqrt(std::max(0.86f - (p.hand[1].z - tip.z) * (p.hand[1].z - tip.z), 0.4f)) + tip.y - f.hip + p.down;
            }
            if (showMe) {
                Xf hands[2];
                figure(f, root, p, {0.10f, 0.09f, 0.07f}, 0.3f, false, hands);
                if (cane) { const Vec3 h = hands[1].o, t = root.point(tip); add(lib.walkerCane, boneXf(h, t, root.z * -1.0f)); }
            }
        }
        {
            const Xf root = at(rel(dog, static_cast<float>(dogY)), dogYaw, dogTilt);
            const float m = smoothstep(0.05f, 0.5f, dogPace), bob = 0.010f * std::sin(dogCycle * kTau * 2.0f) * m;
            add(lib.dogBody, root * move(0, 0.665f + bob, 0) * turnZ(0.012f * std::sin(dogCycle * kTau) * m), {0.5f, 0.5f, 0.5f}, 0.5f, 0.35f + 0.65f * light.night);
            fourLegs(root, lib.dogThigh, lib.dogShin, 0.535f + bob, 0.235f, -0.23f, 0.23f, 0.235f, 0.305f, dogCycle, std::min(0.50f + 0.10f * dogPace, 0.74f) * m, (0.06f + 0.02f * dogPace) * m, true, {0.5f, 0.5f, 0.5f}, 0.5f, false, 0.115f);
        }
        for (const Body& b : bodies) { const Basis t = basisFromQuat(b.q); Xf x; x.x = t.x, x.y = t.y, x.z = t.z, x.o = rel(b.p, static_cast<float>(b.y)); if (length(x.o) < 240.0f) add(b.model, x, {0.5f, 0.5f, 0.5f}, unitOf(b.key, 3)); }
    }
    bool headset = false;

    void hear() {
        const D2 c{eye.x, eye.z};
        const float shore = static_cast<float>(std::abs(land->coast(c.x) - c.z)), up = static_cast<float>(eyeY) - std::max(ground(c), 0.0f);
        heard.sea = std::exp(-shore / 170.0f) * std::exp(-up / 120.0f), heard.seaPan = std::cos(camYaw) * -0.5f;
        heard.river = std::exp(-static_cast<float>(std::abs(land->river(c.x, c.z))) / 28.0f) * smoothstep(20.0f, 120.0f, shore);
        heard.wind = light.wind * (0.35f + 0.65f * smoothstep(3.0f, 60.0f, up)), heard.leaves = 0.0f, heard.wet = rain;
        if (within(c)) heard.leaves = land->forest(*local, c.x, c.z) * light.wind * std::exp(-up / 30.0f);
        const float h = light.hour, day_ = smoothstep(4.6f, 6.0f, h) * (1.0f - smoothstep(19.8f, 21.0f, h)), low = std::exp(-up / 40.0f);
        heard.birds = day_ * (1.0f - rain) * low * (0.45f + 0.55f * smoothstep(9.0f, 6.0f, h) + 0.4f * heard.leaves), heard.crickets = (1.0f - rain) * low * std::max(smoothstep(19.5f, 21.5f, h), smoothstep(4.5f, 2.0f, h));
        heard.gulls = day_ * std::exp(-shore / 260.0f);
        heard.village = heard.mill = heard.hum = heard.frogs = heard.bellNear = 0.0f;
        const int i = Land::cellI(c.x), j = land->cellJ(c.x, c.z);
        for (int a = -1; a <= 1; ++a) for (int b = std::max(j - 1, 0); b <= j + 1; ++b) {
            const auto cell = land->cell(i + a, b);
            const float d = apart(cell->site.at, c);
            if (cell->site.kind == Kind::Village || cell->site.kind == Kind::Church) heard.bellNear = std::max(heard.bellNear, std::exp(-d / 700.0f));
            if (cell->site.kind == Kind::Village || cell->site.kind == Kind::Khutir || cell->site.kind == Kind::Farm) heard.village = std::max(heard.village, std::exp(-std::max(d - cell->site.radius * 0.6f, 0.0f) / 60.0f) * day_ * low);
            if (cell->site.kind == Kind::Mills) heard.mill = std::max(heard.mill, std::exp(-d / 70.0f));
            if (cell->site.kind == Kind::Harvest) heard.hum = std::max(heard.hum, std::exp(-d / 110.0f) * day_);
            for (const Pond& p : cell->ponds) heard.frogs = std::max(heard.frogs, std::exp(-std::max(apart(p.at, c) - p.r, 0.0f) / 60.0f) * heard.crickets);
        }
        heard.engine = cart.ridden ? 0.25f + std::abs(cart.speed) / 15.0f : 0.0f, heard.speed = mode == Mode::Free ? fly : cart.ridden ? std::abs(cart.speed) : 0.0f;
    }
};

World::World() : p_(std::make_unique<Impl>()) {}
World::~World() = default;
float World::ready() const { return p_->ready; }
void World::prepare() {
    Impl& s = *p_;
    if (!JobPool::instance().workers()) JobPool::instance().start();
    s.land = std::make_unique<Land>(19u), s.ready = 0.05f;
    s.lib.make(), s.ready = 0.6f;
    s.places = std::make_unique<Places>(*s.land, s.lib);
    s.layWay(), s.ready = 0.8f;
    s.renderer = std::make_unique<Renderer>(*s.land, s.lib, *s.places);
    s.along = 25.0;
    float f; const D2 a = s.wayAt(s.along, &f);
    s.putMan(go(a, f, 0.0f, 0.55f), f), s.eye = s.me, s.eyeY = s.y + 1.6;
    s.hours(0.0f);
    s.ready = 0.85f;
}
bool World::start() {
    Impl& s = *p_;
    if (!s.renderer->start()) return false;
    logMessage("lany: %d shapes, %.2f million triangles; the loop is %.2f km long", static_cast<int>(s.lib.all.size()), s.lib.millions(), s.wayLong() / 1000.0);
    return true;
}
void World::stop() { Impl& s = *p_; while (s.coming && *s.coming) SDL_Delay(1); if (s.renderer) s.renderer->stop(); }

void World::advance(float dt, const Input& in) {
    Impl& s = *p_;
    s.headset = in.headset;
    s.time += static_cast<double>(dt), s.hours(dt);
    // a cut: dark, there, and light again when what stands there has come
    if (s.fading == 1) { s.fade -= dt / 0.45f; if (s.fade <= 0.0f) { s.fade = 0.0f, s.fading = 2, s.waited = 0.0f, ++s.cuts; if (s.after) s.after(), s.after = nullptr; Input none; none.headset = in.headset; s.nearby(s.eye, false); s.cameraStep(0.0f, none), s.share = 0.0f; } }
    else if (s.fading == 2) { s.waited += dt; if (s.share > 0.985f || s.waited > 8.0f) s.fading = 0; }
    else s.fade = std::min(s.fade + dt / 0.7f, 1.0f);
    s.nearby(s.mode == Mode::Walk ? s.me : s.eye, false);
    const Input held = s.fading == 2 ? Input{} : in;
    if (s.mode == Mode::Walk || apart(s.eye, s.me) < 300.0f) {
        const int n = std::max(1, static_cast<int>(std::ceil(dt / 0.034f)));
        for (int k = 0; k < n; ++k) { Input q = held; if (k) q.jump = false; s.walkMan(dt / static_cast<float>(n), q), s.walkDog(dt / static_cast<float>(n)); }
        if (s.cart.there && !s.cart.ridden) { s.fetchCart(dt); const float f = s.coming_ > 0.0f ? 0.0f : s.cart.speed; if (s.coming_ <= 0.0f) s.cart.speed *= std::exp(-dt * 1.5f); if (std::abs(f) > 0.02f) s.cart.p = go(s.cart.p, s.cart.yaw, f * dt); if (dt > 0.0f && apart(s.cart.p, s.me) < 250.0f) s.settleCart(dt); }
        s.gatherBodies(), s.stepBodies(dt);
    } else if (s.itself) {      // far off, he walks on: only his way counts
        s.along += static_cast<double>(dt * kPace); s.handled += dt;
    }
    s.cameraStep(dt, held);
    s.hear();
    s.bellClock += dt;
    if (const float h = s.light.hour, m = h - std::floor(h); m < 0.03f && s.bellClock > 20.0f && h > 6.0f && h < 21.5f) s.bellClock = 0.0f, ++s.heard.bells;
}
void World::settle() { p_->settleNow = true; }

void World::draw(const Looks* looks, int n, int w, int h, const unsigned* to, float fade, float narrow) {
    Impl& s = *p_;
    s.scene.x = s.eye.x, s.scene.y = s.eyeY, s.scene.z = s.eye.z, s.scene.time = s.time, s.scene.light = s.light, s.scene.fade = fade, s.scene.narrow = narrow, s.scene.drink = {s.lean.x * -1.0f, s.lean.y * -1.0f, s.second, s.stirred}, s.scene.close = s.own || s.headset ? 0.25f : 0.95f;
    if (s.mode == Mode::Film && s.fading == 0) {      // the next picture's place, before it is shown
        D2 p; double y; float a, b;
        s.filmEye(s.shot + 1, 0.0f, p, y, a, b), s.renderer->ahead(p.x, p.z);
    }
    s.share = s.renderer->gather(s.scene.x, s.scene.z, s.settleNow), s.settleNow = false;
    s.puffs();
    const std::size_t was = s.scene.puffs.size();
    s.everybody();
    if (s.scene.puffs.size() > was) std::sort(s.scene.puffs.begin(), s.scene.puffs.end(), [](const Puff& a, const Puff& b) { return dot(a.at, a.at) > dot(b.at, b.at); });
    for (int k = 0; k < n; ++k) s.last[k] = looks[k];
    s.lastN = n;
    s.renderer->draw(s.scene, looks, n, w, h, to);
}
const HeadShape* World::headShape() const { return p_->lib.head.get(); }
void World::shirt(int layer, const std::uint8_t* sheet) { p_->renderer->ornament(layer, sheet); }
std::vector<Xf> World::lab(const LabScene& v, const Looks& look, int w, int h) {
    Impl& s = *p_;
    Scene& c = s.scene;
    constexpr float kHigh = 2000.0f;      // (well above everything that is)
    c.actors.clear(), c.bones.clear(), c.puffs.clear();
    c.x = v.eye.x, c.y = kHigh + v.eye.y, c.z = v.eye.z, c.time = v.time, c.light = v.light, c.fade = 1.0f, c.narrow = 0.0f, c.close = 0.02f;
    c.studio = true, c.wire = v.wire, c.over = v.over, c.view = v.view, c.backdrop = v.backdrop, c.drink = {0, 0, 0, 0};
    std::vector<Xf> out;
    s.headsOnly = true, s.bare = !v.dress;
    for (const LabHead& q : v.heads) {
        // whose hair and head-dress it wears: the nearest of the cast in sex, childhood and years, by its number among equals
        const bool she = q.face.woman > 0.5f, child = q.face.child > 0.5f;
        std::vector<std::pair<float, const Folk*>> fit;
        for (const std::vector<Folk>* g : {&s.lib.men, &s.lib.women}) for (const Folk& e : *g) fit.push_back({(e.she != she ? 10.0f : 0.0f) + (e.child != child ? 20.0f : 0.0f) + std::abs(e.age - q.face.age), &e});
        std::sort(fit.begin(), fit.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        std::size_t equal = 1;
        while (equal < fit.size() && fit[equal].first < fit[0].first + 0.25f) ++equal;
        const Folk& f = *fit[static_cast<std::size_t>(q.face.seed % equal)].second;
        HumanProfile who;
        who.face = q.face, who.hair = {q.face.hair.x / std::max(f.locks.x, 0.002f), q.face.hair.y / std::max(f.locks.y, 0.002f), q.face.hair.z / std::max(f.locks.z, 0.002f)};
        std::array<float, kMoves> moves{};
        moves[MGazeX] = q.gazeX, moves[MGazeY] = q.gazeY;
        const Vec3 rel = q.at - v.eye;
        const Xf root = at(rel - Vec3{0, f.face * f.size, 0}, kPi + q.turn) * grow(f.size);      // (a child's head is right only at a child's size)
        Pose p;
        p.turn = q.headTurn, p.nod = q.headNod;
        s.neckAs = q.own ? &q.neck : nullptr;
        s.figure(f, root, p, {0.5f, 0.5f, 0.5f}, 0.3f, false, nullptr, &who, moves, &q.face, &q.expr);
        s.neckAs = nullptr;
        Xf bone[kTrue];
        bonesOf(f, p, bone, nullptr);
        out.push_back(root * bone[BHead] * f.back[static_cast<std::size_t>(BHead)] * move(0, f.face, -0.012f));
    }
    s.headsOnly = false, s.bare = false;
    for (const LabBody& q : v.bodies) {
        if (s.lib.plain.size() < 3) break;
        const Folk& f = s.lib.plain[static_cast<std::size_t>(std::clamp(q.wearer, 0, 2))];
        const float N = f.hip + f.neck;
        // what is looked at, in the body's own places
        const Vec3 held = q.look == 6 ? Vec3{0.245f, f.hip - 0.17f, 0} : q.look == 5 ? Vec3{0, f.hip * 0.97f, 0} : q.look == 4 ? Vec3{0, N + 0.02f, 0} : q.look == 1 ? Vec3{f.wide + 0.02f, N - 0.19f, 0} : q.look == 2 ? Vec3{0, N - 0.04f, -0.05f} : q.look == 3 ? Vec3{f.wide + 0.07f, f.hip + 0.02f, 0} : Vec3{0, N - 0.24f, 0};
        const Xf turned = at({0, 0, 0}, kPi + q.turn) * grow(f.size);
        const Xf root = at(q.at - v.eye - turned.point(held), kPi + q.turn) * grow(f.size);
        const Face face = q.own ? q.face : faceOfSeed(0u, q.wearer == 1, q.wearer == 2 ? 0.0f : 0.25f, q.wearer == 2 ? 1.0f : 0.0f);
        HumanProfile who;
        who.face = face;
        const Expression still{};
        s.shirtAs = q.own ? -1 : q.shirt;
        s.neckAs = q.own ? &q.neck : nullptr;
        Pose posed;
        posed.turn = q.headTurn, posed.nod = q.headNod;
        s.figure(f, root, posed, {0.5f, 0.5f, 0.5f}, 0.3f, false, nullptr, &who, std::array<float, kMoves>{}, &face, &still);
        s.shirtAs = -1, s.neckAs = nullptr;
    }
    const unsigned to = 0;
    s.renderer->draw(c, &look, 1, w, h, &to);
    c.studio = c.wire = c.over = false, c.view = 0;
    return out;
}
Looks World::look(float aspect, float zoom) const {
    Looks l;
    l.basis = basisFromYawPitch(p_->camYaw, p_->camPitch), l.head = {0, 0, 0};
    const float t = std::tan(27.5f * kDegree) / zoom;
    l.up = t, l.down = -t, l.right = t * aspect, l.left = -l.right;
    return l;
}

void World::choose(int c) {
    Impl& s = *p_;
    if (c == 1) {
        if (s.mode == Mode::Walk) { s.own = !s.own; return; }
        s.cam = 1;
        const auto to = [&s] { s.mode = Mode::Walk, s.cam = 1; if (s.itself && apart(s.wayAt(s.along), s.me) > 40.0f) { float f; const D2 a = s.wayAt(s.along, &f); s.putMan(go(a, f, 0, 0.55f), f); } s.eye = s.me; s.camYaw = s.yaw, s.camPitch = -0.05f; };
        if (apart(s.eye, s.me) < 25.0f) to(); else s.cut(to);
        return;
    }
    s.cut([&s, c] { s.mode = Mode::Place, s.cam = c, s.shotTime = 0.0f; const Impl::Shot q = s.placeShot(c); s.eye = q.at; });
}
void World::toFilm() { Impl& s = *p_; if (s.mode == Mode::Film) { s.cut([&s] { ++s.shot, s.shotTime = 0.0f; }); return; } s.cut([&s] { s.film(); }); }
void World::seize() { Impl& s = *p_; if (s.fading) return; s.mode = Mode::Free, s.cam = -1, s.idle = 0.0f, s.flyV = {0, 0, 0}; }
const char* World::onward() {
    Impl& s = *p_;
    if (s.mode != Mode::Walk) { choose(1); s.itself = true; return "The walk goes on by itself"; }
    if (!s.itself) { s.itself = true, s.cart.ridden = false; float off; s.along = s.nearestOnWay(s.me, &off); return "The walk goes on by itself. F again: to the next place"; }
    const double at_ = wrapTo(s.along, s.wayLong());
    std::size_t k = 0;
    while (k < s.stops.size() && s.stops[k].first < at_ + 160.0) ++k;
    k %= s.stops.size();
    const double to = wrapTo(s.stops[k].first - 110.0, s.wayLong());
    s.cut([&s, to] { s.along = to; float f; const D2 a = s.wayAt(to, &f); s.putMan(go(a, f, 0, 0.55f), f), s.eye = s.me; });
    return Land::loop()[static_cast<std::size_t>(s.stops[k].second)].name;
}
void World::nextHour() { p_->ahead = std::min(p_->ahead + 2.0, 24.0); }
void World::setHour(float h) { p_->day = std::floor(p_->day) + static_cast<double>(h) / 24.0; }
float World::hour() const { return p_->light.hour; }
void World::slower() { p_->flySpeed = std::max(p_->flySpeed / 1.5f, 0.8f); }
void World::faster() { p_->flySpeed = std::min(p_->flySpeed * 1.5f, 260.0f); }
void World::nearer(float by) { Impl& s = *p_; s.dist = clampf(s.dist * std::exp(-0.16f * by), 1.3f, 14.0f); }
const char* World::use() {
    Impl& s = *p_;
    if (s.mode != Mode::Walk) return nullptr;
    s.itself = false, s.handled = 0.0f;
    if (s.cart.ridden) { s.cart.ridden = false; s.me = go(s.cart.p, s.cart.yaw, 0.0f, -1.5f), s.y = static_cast<double>(s.floorAt(s.me, static_cast<float>(s.cart.y) + 0.4f)); return nullptr; }
    if (s.held >= 0) { Body& b = s.bodies[static_cast<std::size_t>(s.held)]; b.v = {s.v.x, 0, s.v.y}, s.held = -1; return nullptr; }
    int best = -1; float d = 1.9f;
    for (std::size_t k = 0; k < s.bodies.size(); ++k) { const Body& b = s.bodies[k]; const float r = std::max(b.half.x, b.half.z), e = apart(b.p, go(s.me, s.yaw, 0.6f)) - r; if (e < d && std::abs(static_cast<float>(b.y - s.y)) < 1.7f && b.weight < 70.0f) d = e, best = static_cast<int>(k); }
    if (s.cart.there && apart(s.cart.p, s.me) < 3.2f && (best < 0 || d > 0.6f)) { s.cart.ridden = true; return "W A S D - drive, Shift - faster, E - get off"; }
    if (best >= 0) { s.held = best, s.bodies[static_cast<std::size_t>(best)].sleeps = false; return "Left button - throw it, E - put it down"; }
    for (const auto& b : s.renderer->around(s.me.x, s.me.z, 6.0)) for (const Beast& a : b->beasts) if (a.kind == Kin_::Autocart && apart(a.at, s.me) < 3.2f) return call();
    return "Nothing here to take. C calls the cart";
}
const char* World::call() {
    Impl& s = *p_;
    if (s.mode != Mode::Walk || s.cart.ridden) return nullptr;
    s.handled = 0.0f;
    const D2 back = go(s.me, s.camYaw, -9.0f);
    RoadNear r = s.land->road(*s.local, s.me.x, s.me.z);
    D2 p = back; float yaw = s.camYaw;
    if (r.d < 14.0f) {      // on the road, a little way back, looking the way he does
        float best = 1e9f;
        for (const auto& g : s.local->segs) { const Road& q = *g.road; const float d = apart(q.p[static_cast<std::size_t>(g.k)], back); if (d < best) best = d, p = q.p[static_cast<std::size_t>(g.k)], yaw = std::atan2(static_cast<float>(q.p[static_cast<std::size_t>(g.k) + 1].x - p.x), static_cast<float>(p.z - q.p[static_cast<std::size_t>(g.k) + 1].z)); }
        if (std::cos(yaw - s.camYaw) < 0.0f) yaw += kPi;
    }
    s.pushOut(p, s.ground(p), 1.0f, 1.5f);
    if (s.ground(p) < s.water(p) - 0.4f) return "There is no way here for the cart";
    s.cart = {}, s.cart.p = p, s.cart.yaw = yaw, s.cart.y = static_cast<double>(s.path(p)), s.cart.there = true, s.cart.speed = 0.0f, s.coming_ = 12.0f;
    return "The cart is coming up behind you. E beside it - ride it";
}
Mode World::mode() const { return p_->mode; }
int World::camera() const { return p_->cam; }
int World::cuts() const { return p_->cuts; }
float World::cameraYaw() const { return p_->camYaw; }
float World::speed() const { return p_->heard.speed; }
float World::lit() const { return smoothstep(0.0f, 1.0f, p_->fade); }
bool World::riding() const { return p_->cart.ridden; }
bool World::autopilot() const { return p_->itself; }
Cues World::cues() const { return p_->heard; }
double World::x() const { return p_->eye.x; }
double World::z() const { return p_->eye.z; }
void World::log() const { const Impl& s = *p_; logMessage("lany: hour %.1f, camera at %.0f, %.1f, %.0f looking %.2f %.2f; %d actors, %d puffs, %d loose, %d merged of %d; near %s", static_cast<double>(s.light.hour), s.eye.x, s.eyeY, s.eye.z, static_cast<double>(s.camYaw), static_cast<double>(s.camPitch), static_cast<int>(s.scene.actors.size()), static_cast<int>(s.scene.puffs.size()), static_cast<int>(s.bodies.size()), s.merged(), static_cast<int>(s.crowdNext.size()), whereabouts().c_str()); s.renderer->log(); }
std::string World::whereabouts() const {
    const Impl& s = *p_;
    const int i = Land::cellI(s.eye.x), j = s.land->cellJ(s.eye.x, s.eye.z);
    std::string name; float d = 1e9f;
    for (int a = -2; a <= 2; ++a) for (int b = std::max(j - 2, 0); b <= j + 2; ++b) { const auto c = s.land->cell(i + a, b); if (c->site.gone) continue; const float e = apart(c->site.at, s.eye); if (e < d) d = e, name = c->site.name.empty() ? nameOf(c->site.kind) : c->site.name; }
    return name;
}
void World::put(double x, double y, double z, float yaw, float pitch) { Impl& s = *p_; s.mode = Mode::Free, s.cam = -1, s.eye = {x, z}, s.camYaw = yaw, s.camPitch = pitch, s.flyV = {0, 0, 0}, s.idle = 0.0f, s.fading = 0, s.fade = 1.0f; s.nearby(s.eye, true); s.eyeY = static_cast<double>(std::max(s.path(s.eye), 0.0f)) + y; s.settleNow = true; }
void World::place(double x, double z, float yaw) { Impl& s = *p_; s.mode = Mode::Walk, s.cam = 1, s.fading = 0, s.fade = 1.0f, s.putMan({x, z}, yaw), s.itself = false, s.handled = 0.0f, s.eye = s.me, s.settleNow = true; }
void World::weather(float r, float c) { p_->setRain = r, p_->setCover = c; if (r >= 0.0f) p_->wet = r; }

void World::survey(const char*) {      // (development) the whole loop on foot, with the same steps as before the eyes, but no picture
    Impl& s = *p_;
    const Uint64 t0 = SDL_GetTicksNS();
    const double whole = s.wayLong();
    double done = 0.0, last = s.along, lost = 0.0; int stuck = 0; float worst = 0.0f, deepest = 0.0f; float fall = 0.0f;
    Input none;
    std::vector<std::string> told;
    float still = 0.0f; D2 was = s.me; double wasY = s.y;
    for (std::int64_t k = 0; k < 4000000 && done < whole; ++k) {
        const float dt = 1.0f / 30.0f;
        if (k % 60 == 0) s.renderer->things(s.me.x, s.me.z);
        s.time += static_cast<double>(dt), s.nearby(s.me, false), s.waits = std::min(s.waits, 0.0f), s.walkMan(dt, none), s.walkDog(dt);
        done += s.along - last, last = s.along;
        float off; off = apart(s.wayAt(s.along), s.me), worst = std::max(worst, off), deepest = std::max(deepest, s.water(s.me) - static_cast<float>(s.y));
        const float step = apart(was, s.me), drop = static_cast<float>(wasY - s.y); fall = std::max(fall, drop);
        still = step < 0.3f * kPace * dt ? still + dt : 0.0f;
        if (std::abs(still - 4.0f) < dt * 0.5f) { ++stuck; char b[160]; std::snprintf(b, sizeof b, "stands still at %.0f, %.0f (%.0f m on)", s.me.x, s.me.z, s.along); told.push_back(b); }
        was = s.me, wasY = s.y, lost = std::max(lost, static_cast<double>(off));
    }
    logMessage("walk: %.2f km of %.2f, in %.0f s; furthest from the road %.1f m, deepest in water %.2f m, biggest drop in one step %.2f m, stuck %d times", done / 1000.0, whole / 1000.0, static_cast<double>(SDL_GetTicksNS() - t0) * 1e-9, static_cast<double>(worst), static_cast<double>(deepest), static_cast<double>(fall), stuck);
    for (const auto& t : told) logMessage("walk: %s", t.c_str());
}

}  // namespace lany
