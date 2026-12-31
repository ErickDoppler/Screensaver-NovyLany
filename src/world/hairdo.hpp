#pragma once
// The women's hair: plaits of three strands, wound about the head or hanging over the breast, with their ribbons and flowers.
// Laid directly on the head as it is drawn (metres about its middle, looking along -z) and on the clothes as they are made, so nothing has to be refitted.
#include "world/head.hpp"
#include "world/maker.hpp"

namespace lany {
namespace shaping {

struct Plaiter {
    static constexpr float tau = 6.28318531f;
    Mesh& m;
    const Maker& mk;
    const Who& w;
    const HeadShape& head;
    const std::vector<Vec3>& facing;
    int form;                                   // 0 near, 1 farther, 2 far

    struct Knot { Vec3 at, out; };              // a place on a plait's way, and which way is away from what it lies on
    Vec3 centre() const { return {0.0f, 0.012f, 0.008f}; }
    Vec3 base() const { return {0.0f, mk.N + 0.150f, -0.012f}; }      // the middle of the head, in the body's measure

    // where a ray from the head's middle leaves the skin, and which way the skin faces there
    Knot onSkull(Vec3 way, float lift) const {
        const Vec3 d = normalize(way), o = centre();
        float far = 0.0f;
        Vec3 n = d;
        const auto& t = head.net[0];
        for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
            if (head.corner[t[k]].part != 0) continue;
            const Vec3 a = head.at[t[k]], e1 = head.at[t[k + 1]] - a, e2 = head.at[t[k + 2]] - a, p = cross(d, e2);
            const float det = dot(e1, p);
            if (std::abs(det) < 1e-12f) continue;
            const Vec3 s = o - a, q = cross(s, e1);
            const float u = dot(s, p) / det, v = dot(d, q) / det, r = dot(e2, q) / det;
            if (u < 0.0f || v < 0.0f || u + v > 1.0f || r <= far) continue;
            far = r, n = normalize(facing[t[k]] * (1.0f - u - v) + facing[t[k + 1]] * u + facing[t[k + 2]] * v);
        }
        if (far <= 0.0f) far = 0.095f;
        n = normalize(n + d * 0.7f);
        return {o + d * far + n * lift, n};
    }
    // the same place pushed out of the clothes, for what hangs
    Vec3 clear(Vec3 h, float by) const {
        const auto dist = [&](Vec3 p) { return mk.outer(p); };
        Vec3 p = h + base();
        for (int k = 0; k < 6; ++k) {
            const float d = dist(p);
            if (d >= by) break;
            constexpr float e = 0.003f;
            const Vec3 g{dist(p + Vec3{e, 0, 0}) - dist(p - Vec3{e, 0, 0}), dist(p + Vec3{0, e, 0}) - dist(p - Vec3{0, e, 0}), dist(p + Vec3{0, 0, e}) - dist(p - Vec3{0, 0, e})};
            if (length(g) < 1e-6f) break;
            p = p + normalize(g) * (by - d);
        }
        return p - base();
    }

    // a smooth way through the knots, at even steps
    static std::vector<Knot> smooth(const std::vector<Knot>& k, float step) {
        std::vector<Knot> out;
        const auto at_ = [&](int i) { return k[static_cast<std::size_t>(std::clamp(i, 0, static_cast<int>(k.size()) - 1))]; };
        float left = 0.0f;
        Vec3 was = k.front().at;
        out.push_back(k.front());
        for (int s = 0; s + 1 < static_cast<int>(k.size()); ++s) {
            for (int q = 1; q <= 40; ++q) {
                const float t = static_cast<float>(q) / 40.0f, t2 = t * t, t3 = t2 * t;
                const Vec3 p0 = at_(s - 1).at, p1 = at_(s).at, p2 = at_(s + 1).at, p3 = at_(s + 2).at;
                const Vec3 p = (p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2 + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * t3) * 0.5f;
                left += length(p - was), was = p;
                if (left >= step) left -= step, out.push_back({p, normalize(at_(s).out * (1.0f - t) + at_(s + 1).out * t)});
            }
        }
        return out;
    }

    int strands_ = 0;
    void locks(float shade) { m.of(Hair, mk.salted(static_cast<float>(++strands_)) * shade), m.layer = 0; }

    // A lock as it is seen: many fine hairs along one way, over a thin dark middle that keeps the skin from showing through.
    void fibres(const std::vector<Vec3>& p, const std::vector<float>& r, float shade, float flat, int count) {
        const std::size_t n = p.size();
        if (n < 2) return;
        std::vector<Vec3> across(n), out(n);
        for (std::size_t k = 0; k < n; ++k) {
            const Vec3 f = normalize(p[std::min(k + 1, n - 1)] - p[k ? k - 1 : 0]), away = p[k] - centre();
            out[k] = normalize(away - f * dot(away, f)), across[k] = cross(out[k], f);
        }
        std::vector<float> core = r;
        for (float& x : core) x *= 0.55f;
        m.of(Hair, mk.salted(static_cast<float>(++strands_)) * (shade * 0.70f)), m.layer = 0;
        m.tube(p, core, form == 0 ? 5 : 3, false, flat * 0.7f);
        const std::size_t step = n > 5 ? 2 : 1;
        for (int s = 0; s < count; ++s) {
            const int key = ++strands_ * 3 + s;
            const float u = 2.0f * odd(key, 41) - 1.0f, v = odd(key, 42), ph = tau * odd(key, 44);
            const float fine = (form == 0 ? 0.00062f : 0.0012f) * (0.75f + 0.5f * odd(key, 45)), short_ = 0.82f + 0.30f * odd(key, 46);      // (no two end together)
            std::vector<Vec3> q;
            std::vector<float> t;
            for (std::size_t k = 0;; k += step) {
                const std::size_t i = std::min(k, n - 1);
                const float along = static_cast<float>(i) / static_cast<float>(n - 1), wave = std::sin(along * 11.0f + ph) * 0.0009f;
                const Vec3 o = across[i] * (u * r[i] * 1.20f + wave) + out[i] * (r[i] * flat * (0.4f + 0.9f * v) + 0.0004f);
                q.push_back(p[i] + o), t.push_back(fine * (along > 0.75f ? 1.0f - 3.4f * (along - 0.75f) : 1.0f));
                if (i == n - 1) break;
            }
            if (q.size() > 2) q.back() = q[q.size() - 2] + (q.back() - q[q.size() - 2]) * short_;
            m.of(Hair, mk.salted(static_cast<float>(key)) * (shade * (0.72f + 0.66f * odd(key, 47)))), m.layer = 0;
            m.tube(q, t, 3, false);
        }
    }
    // One strand of a plait: a bundle of hairs, all of them turning a little about its middle, so that it is round and full and never a smooth band.
    void bundle(const std::vector<Vec3>& p, const std::vector<float>& r, float shade) {
        const std::size_t n = p.size();
        if (n < 2) return;
        std::vector<Vec3> across(n), out(n);
        std::vector<float> along(n, 0.0f);
        for (std::size_t k = 0; k < n; ++k) {
            const Vec3 f = normalize(p[std::min(k + 1, n - 1)] - p[k ? k - 1 : 0]), away = p[k] - centre();
            out[k] = normalize(away - f * dot(away, f)), across[k] = cross(out[k], f);
            if (k) along[k] = along[k - 1] + length(p[k] - p[k - 1]);
        }
        std::vector<float> core = r;
        for (float& x : core) x *= 0.66f;
        m.of(Hair, mk.salted(static_cast<float>(++strands_)) * (shade * 0.55f)), m.layer = 0;
        m.tube(p, core, form == 0 ? 6 : 4, true);
        const int count = form == 0 ? 52 : 14;
        for (int s = 0; s < count; ++s) {
            const int key = ++strands_ * 3 + s;
            const float a0 = tau * (static_cast<float>(s) + 0.7f * odd(key, 43)) / static_cast<float>(count), deep = 0.80f + 0.26f * odd(key, 42);
            const float fine = (form == 0 ? 0.00056f : 0.0012f) * (0.7f + 0.6f * odd(key, 45)), loose = s % 13 == 5 ? 0.0016f : 0.0f;      // (a few stand out of it)
            std::vector<Vec3> q;
            std::vector<float> t;
            for (std::size_t k = 0; k < n; ++k) {
                const float a = a0 + along[k] * 22.0f, far = r[k] * deep + loose * std::sin(along[k] * 90.0f + a0) * std::sin(along[k] * 37.0f);
                q.push_back(p[k] + across[k] * (std::cos(a) * far) + out[k] * (std::sin(a) * far)), t.push_back(fine);
            }
            m.of(Hair, mk.salted(static_cast<float>(key)) * (shade * (0.70f + 0.62f * odd(key, 47)))), m.layer = 0;
            m.tube(q, t, 3, false);
        }
    }
    // A woman's hair before it is plaited: drawn smooth from the parting down to either side and back, hair by hair.
    void swept() {
        if (form == 2) return;
        const int n = form == 0 ? 2000 : 520;
        for (int k = 0; k < n; ++k) {
            const float side = k % 2 ? 1.0f : -1.0f, a = 0.30f + (tau * 0.5f - 0.30f) * (static_cast<float>(k / 2) + odd(k, 61)) / static_cast<float>(n / 2);
            float z = -0.80f * std::cos(a * 0.95f) - 0.08f + 0.30f * (odd(k, 62) - 0.5f);
            if (a > 2.0f && k % 3 == 0) z = lerp(z, 1.60f, odd(k, 68));      // (the back of the crown is covered too)
            const float mid = z < 0.30f || w.hairdo == TwoBraids ? side * 0.045f : 0.30f * (odd(k, 69) - 0.5f);      // (no parting behind, under a wound plait)
            const Vec3 from = normalize(Vec3{mid, std::cos(z), std::sin(z)}), to = edge(side * a, 0.002f + 0.012f * odd(k, 63) * odd(k, 64));
            const float lift = 0.0006f + 0.0016f * odd(k, 65), fine = (form == 0 ? 0.00068f : 0.0015f) * (0.7f + 0.6f * odd(k, 66));
            std::vector<Vec3> q;
            std::vector<float> t;
            for (int i = 0; i <= 8; ++i) {
                const float u = static_cast<float>(i) / 8.0f;
                const Vec3 p = onHair(from * (1.0f - u) + to * u, lift * (0.3f + 0.7f * std::sin(3.14159265f * std::min(u * 0.9f + 0.05f, 1.0f)))).at;
                if (under(p)) continue;
                q.push_back(p), t.push_back(fine * (i == 0 || i == 8 ? 0.25f : 1.0f));
            }
            if (q.size() < 2) continue;
            m.of(Hair, mk.salted(static_cast<float>(k) + 3000.0f) * (0.74f + 0.56f * odd(k, 67))), m.layer = 0;
            m.tube(q, t, 3, false);
        }
    }
    // over the close hair of the head (which alone looks moulded): short fine hairs lying the way the cut is combed
    void fuzz(Hairdo c) {
        if (form == 2 || c == Oseledets || c == Zaporozhets) return;
        const int n = form == 0 ? 2600 : 600;
        const Vec3 top = onHair({0.05f, 1.0f, 0.30f}, 0.0f).at;
        for (int k = 0; k < n; ++k) {
            const float y = 1.0f - 1.60f * (static_cast<float>(k) + 0.5f) / static_cast<float>(n), a = 2.39996f * static_cast<float>(k), s = std::sqrt(1.0f - y * y);
            const Knot q = onHair({std::sin(a) * s, y, -std::cos(a) * s}, 0.0f);
            if (q.at.y < mk.hairLine(q.at.z) + 0.006f || (q.at.z < -0.055f && q.at.y < 0.066f + 0.016f * (odd(k, 9) - 0.5f)) || under(q.at)) continue;
            Vec3 go = q.at - top;
            if (c == Polka || c == Wave) go = {q.at.x > -0.031f ? 1.0f : -1.0f, -0.45f, -0.10f};
            else if (c == Elder) go = go + Vec3{0.0f, -0.02f, 0.10f};
            go = go + Vec3{odd(k, 51) - 0.5f, odd(k, 52) - 0.5f, odd(k, 53) - 0.5f} * (c == Curly ? 0.05f : 0.012f);
            go = normalize(go - q.out * dot(go, q.out));
            const float len = 0.016f + 0.018f * odd(k, 54), r = form == 0 ? 0.00065f : 0.0013f;
            const Vec3 root = q.at - q.out * 0.0012f;
            m.of(Hair, mk.salted(static_cast<float>(k) + 7000.0f) * (0.75f + 0.60f * odd(k, 55))), m.layer = 0;
            m.tube({root, root + go * (len * 0.5f) + q.out * 0.0026f, root + go * len + q.out * 0.0016f}, {r, r * 0.8f, r * 0.12f}, 3, false);
        }
    }

    // Three strands, each crossing over to the middle in turn: across the way in one wave, in and out in a wave twice as quick.
    // wide: the half width of the plait; taper: what is left of it at its end
    void plait(const std::vector<Knot>& knots, float wide, float taper) {
        const float pitch = wide * 4.6f, step = pitch / (form == 0 ? 14.0f : form == 1 ? 7.0f : 3.0f);
        const std::vector<Knot> way = smooth(knots, step);
        const std::size_t n = way.size();
        if (n < 3) return;
        const int strands = form == 2 ? 1 : 3;
        for (int s = 0; s < strands; ++s) {
            std::vector<Vec3> p;
            std::vector<float> r;
            float along = 0.0f;
            for (std::size_t k = 0; k < n; ++k) {
                if (k) along += length(way[k].at - way[k - 1].at);
                const Vec3 f = normalize(way[std::min(k + 1, n - 1)].at - way[k ? k - 1 : 0].at);
                const Vec3 out = normalize(way[k].out - f * dot(way[k].out, f)), side = cross(f, out);
                const float u = static_cast<float>(k) / static_cast<float>(n - 1), thin = lerp(1.0f, taper, u), a = tau * (along / pitch + static_cast<float>(s) / 3.0f);
                if (strands == 1) p.push_back(way[k].at), r.push_back(wide * 0.95f * thin);
                else p.push_back(way[k].at + side * (wide * 0.54f * thin * std::sin(a)) + out * (wide * 0.34f * thin * std::sin(2.0f * a))), r.push_back(wide * (0.45f + 0.11f * std::sin(2.0f * a)) * thin);      // (full where it lies over, drawn in where it dives under)
            }
            if (form == 2) locks(0.90f), m.tube(p, r, 4, true);
            else bundle(p, r, 0.92f + 0.07f * static_cast<float>(s));
        }
    }

    void ribbon(Vec3 at, Vec3 down, Vec3 out, float wide, Vec3 colour) {
        m.of(Plain, colour), m.layer = 0;
        const Vec3 side = normalize(cross(down, out));
        std::vector<Vec3> ring;
        for (int k = 0; k <= 12; ++k) { const float a = tau * static_cast<float>(k) / 12.0f; ring.push_back(at + side * (wide * 0.92f * std::cos(a)) + out * (wide * 0.80f * std::sin(a))); }
        m.tube(ring, std::vector<float>(ring.size(), 0.0042f), form ? 4 : 7, false);
        if (form == 2) return;
        for (const float s : {-1.0f, 1.0f}) {      // the bow's two loops and two tails
            const Vec3 knot = at + out * (wide * 0.95f);
            m.tube({knot, knot + side * (s * 0.018f) + down * -0.008f + out * 0.004f, knot + side * (s * 0.024f) + down * 0.006f, knot + side * (s * 0.008f) + down * 0.006f}, {0.0022f, 0.0050f, 0.0055f, 0.0022f}, 5, true, 0.30f);
            m.tube({knot, knot + side * (s * 0.009f) + down * 0.028f + out * 0.003f, knot + side * (s * 0.014f) + down * 0.058f}, {0.0030f, 0.0048f, 0.0056f}, 5, true, 0.22f);
        }
    }

    void flower(Knot k, int kind, float size) {
        const Vec3 n = k.out, a = normalize(cross(n, std::abs(n.y) > 0.9f ? Vec3{1, 0, 0} : Vec3{0, 1, 0})), b = cross(n, a);
        const int petals = kind ? 5 : 11;
        const float long_ = size * (kind ? 0.0085f : 0.0115f);
        m.of(Plain, kind ? Vec3{0.085f, 0.115f, 0.52f} : Vec3{0.78f, 0.77f, 0.70f});
        for (int q = 0; q < petals; ++q) {
            const float t = tau * (static_cast<float>(q) + 0.3f * static_cast<float>(kind)) / static_cast<float>(petals);
            const Vec3 r = a * std::cos(t) + b * std::sin(t);
            m.tube({k.at, k.at + r * (long_ * 0.6f) + n * 0.0022f, k.at + r * long_ + n * 0.0012f}, {0.0010f, long_ * (kind ? 0.34f : 0.19f), 0.0007f}, form ? 3 : 4, true, 0.35f);
        }
        m.of(Plain, kind ? Vec3{0.75f, 0.70f, 0.45f} : Vec3{0.80f, 0.46f, 0.030f});
        m.blob(k.at + n * 0.0018f, Vec3{1, 1, 1} * (size * (kind ? 0.0022f : 0.0036f)), 3, 6);
    }
    void leaf(Vec3 at, Vec3 to, float size) {
        m.of(Plain, {0.065f, 0.15f, 0.035f});
        m.tube({at, at + (to - at) * 0.55f, to}, {0.0008f, 0.0050f * size, 0.0006f}, 4, true, 0.22f);
    }

    // a ring about the head, its front higher than its back: the way a plait is wound
    std::vector<Knot> ring(float frontY, float backY, float lift, float from, float to, int knots) const {
        std::vector<Knot> out;
        for (int k = 0; k <= knots; ++k) {
            const float a = from + (to - from) * static_cast<float>(k) / static_cast<float>(knots);      // 0 before, half a turn behind
            const float c = std::cos(a), y = lerp(backY, frontY, 0.5f + 0.5f * c);
            out.push_back(onSkull({std::sin(a) * 0.090f, y - centre().y, -c * 0.095f}, lift));
        }
        return out;
    }
    // the rest of the length, coiled flat at the back of the head
    void coil(float size) {
        const Knot mid = onSkull({0.0f, -0.20f, 1.0f}, 0.0f);
        std::vector<Knot> way;
        for (int k = 0; k <= 30; ++k) {
            const float u = static_cast<float>(k) / 30.0f, a = tau * 2.1f * u, r = 0.046f * size * (1.0f - 0.82f * u);
            const Vec3 to = mid.at + Vec3{std::sin(a) * r, -std::cos(a) * r * 0.82f, 0.0f} - centre();
            way.push_back(onSkull(to, (0.0085f + 0.014f * u) * size));
        }
        plait(way, 0.0145f * size, 0.75f);
    }

    void crown(bool flowers, float size) {
        const float wide = 0.0178f * size;
        plait(ring(0.098f, 0.000f, wide * 0.62f, -3.05f, 3.25f, 30), wide, 1.0f);
        coil(size);
        if (!flowers || form == 2) return;
        static const float at[11] = {-2.05f, -1.78f, -1.50f, -1.22f, -0.95f, 0.62f, 0.90f, 1.18f, 1.46f, 1.74f, 2.02f};
        for (int k = 0; k < 11; ++k) {
            const float a = at[k], c = std::cos(a), up = (k % 3 - 1) * 0.006f, y = lerp(0.000f, 0.098f, 0.5f + 0.5f * c) + up;
            const Knot q = onSkull({std::sin(a) * 0.090f, y - centre().y, -c * 0.095f}, wide * 1.30f);
            flower(q, k % 3 == 1 ? 1 : 0, size * (0.9f + 0.1f * static_cast<float>(k % 3)));
            const Vec3 along = normalize(cross(q.out, {0, 1, 0}));
            leaf(q.at - q.out * 0.003f, q.at + along * (k % 2 ? 0.022f : -0.022f) + Vec3{0, 0.006f * static_cast<float>(k % 3 - 1), 0}, size);
        }
    }

    void two(float size, Vec3 tie) {
        const float H = mk.H, N = mk.N, wide = 0.0215f * size, low = H + (w.child > 0.0f ? 0.29f : 0.20f);
        const Vec3 b = base();
        for (const float s : {-1.0f, 1.0f}) {
            std::vector<Knot> way;
            way.push_back(onSkull({s * 0.060f, -0.030f, 0.075f}, 0.004f));
            way.push_back(onSkull({s * 0.072f, -0.070f, 0.040f}, wide * 0.8f));
            const auto hang = [&](float x, float y, float z) {
                const Vec3 p = clear(Vec3{s * x, y, z}, wide * 0.95f);
                way.push_back({p, normalize(Vec3{s * 0.25f, 0.15f, p.z < 0.0f ? -1.0f : 0.3f})});
            };
            hang(0.074f, -0.112f, -0.002f);
            const auto front = [&](float x, float y) {
                const Vec3 q = mk.front([&](Vec3 p) { return mk.outer(p); }, s * x, y);
                hang(x, y - b.y, q.z - b.z - wide * 0.9f);
            };
            front(0.078f, N - 0.055f);
            front(0.090f, lerp(low, N - 0.055f, 0.66f));
            front(0.098f, lerp(low, N - 0.055f, 0.33f));
            front(0.096f, low);
            plait(way, wide, 0.62f);
            const Vec3 end = way.back().at, down = normalize(end - way[way.size() - 2].at);
            fibres({end, end + down * 0.022f, end + down * 0.040f, end + down * (0.058f * size), end + down * (0.078f * size)}, {wide * 0.55f, wide * 0.68f, wide * 0.56f, wide * 0.36f, 0.0015f}, 0.92f, 0.60f, form ? 8 : 26);      // the loose end below the tie
            ribbon(end, down, {0, 0, -1}, wide * 0.72f, tie);
        }
    }

    // ---- the men's ----
    // How far the hair (or, where there is none, the skin) stands from the head's middle, by direction: the locks are laid on it.
    static constexpr int kRound = 96, kUp = 48;
    std::vector<float> out_;
    static void place_(Vec3 d, float& a, float& b) { a = (std::atan2(d.x, -d.z) / tau + 0.5f) * kRound, b = (std::asin(std::clamp(d.y, -1.0f, 1.0f)) / 3.14159265f + 0.5f) * kUp; }
    void measure(const Mesh& hair) {
        out_.assign(kRound * kUp, 0.0f);
        const auto put_ = [&](Vec3 h) {
            const Vec3 d = h - centre(); const float l = length(d);
            if (l < 1e-4f || l > 0.20f) return;
            float a, b; place_(d * (1.0f / l), a, b);
            float& c = out_[static_cast<std::size_t>(std::clamp(static_cast<int>(b), 0, kUp - 1) * kRound + (static_cast<int>(a) % kRound + kRound) % kRound)];
            c = std::max(c, l);
        };
        for (std::size_t k = 0; k < head.at.size() - 2; ++k) if (head.corner[k].part == 0) put_(head.at[k]);
        for (const Vertex& q : hair.v) if (q.mat == Hair) put_(q.at - base());
        for (int pass = 0; pass < 6; ++pass) {      // the places nothing fell into take from those beside them
            const std::vector<float> was = out_;
            for (int j = 0; j < kUp; ++j) for (int i = 0; i < kRound; ++i) {
                if (was[static_cast<std::size_t>(j * kRound + i)] > 0.0f) continue;
                float sum = 0.0f; int n = 0;
                for (int q = 0; q < 4; ++q) { const int x = (i + (q == 0) - (q == 1) + kRound) % kRound, y = std::clamp(j + (q == 2) - (q == 3), 0, kUp - 1); const float v = was[static_cast<std::size_t>(y * kRound + x)]; if (v > 0.0f) sum += v, ++n; }
                if (n) out_[static_cast<std::size_t>(j * kRound + i)] = sum / static_cast<float>(n);
            }
        }
    }
    Knot onHair(Vec3 way, float lift) const {
        const Vec3 d = normalize(way);
        float a, b; place_(d, a, b);
        a -= 0.5f, b = std::clamp(b - 0.5f, 0.0f, kUp - 1.001f);
        const int i = static_cast<int>(std::floor(a)), j = static_cast<int>(b);
        const float u = a - static_cast<float>(i), v = b - static_cast<float>(j);
        const auto at_ = [&](int x, int y) { return out_[static_cast<std::size_t>(y * kRound + (x % kRound + kRound) % kRound)]; };
        const float r = lerp(lerp(at_(i, j), at_(i + 1, j), u), lerp(at_(i, j + 1), at_(i + 1, j + 1), u), v);
        return {centre() + d * (r + lift), d};
    }
    bool under(Vec3 h) const { return w.hat != HNone && (w.hat == HPriest ? h.y > 0.028f - 0.30f * h.z : h.y > 0.058f && h.z > -0.070f); }      // (a hat or cap lies there)
    static float odd(int k, int salt) { const float x = std::sin(static_cast<float>(k * 127 + salt * 311)) * 43758.55f; return x - std::floor(x); }

    // one lock: a flat strand that thins to its end
    void lock(const std::vector<Knot>& knots, float thick, float shade) {
        std::vector<Knot> shown;
        for (const Knot& k : knots) if (!under(k.at)) shown.push_back(k);
        if (shown.size() < 2) return;
        const std::vector<Knot> way = smooth(shown, form == 0 ? 0.008f : 0.016f);
        if (way.size() < 2) return;
        std::vector<Vec3> p; std::vector<float> r;
        for (std::size_t k = 0; k < way.size(); ++k) { const float u = static_cast<float>(k) / static_cast<float>(way.size() - 1); p.push_back(way[k].at); r.push_back(thick * (u < 0.15f ? 0.55f + 3.0f * u : u > 0.6f ? 1.0f - 2.2f * (u - 0.6f) : 1.0f)); }
        fibres(p, r, shade, 0.30f, form == 0 ? 9 : 4);
    }
    // a lock combed from one direction to another, lying on the hair; bow: how far it swings aside on the way
    void comb(Vec3 from, Vec3 to, float lift, float bow, float thick, float shade, float crest = 0.0f) {
        std::vector<Knot> k;
        const Vec3 a = normalize(from), b = normalize(to), side = normalize(cross(a, b));
        for (int i = 0; i <= 6; ++i) { const float u = static_cast<float>(i) / 6.0f, s = std::sin(3.14159265f * u); k.push_back(onHair(a * (1.0f - u) + b * u + side * (bow * s), lift * (0.4f + 0.6f * u) + crest * s)); }
        lock(k, thick, shade);
    }
    // the direction toward where the hair ends, round the head by a (0 before, half a turn behind)
    Vec3 edge(float a, float above) const {
        float lo = -0.9f, hi = 1.4f;
        for (int k = 0; k < 14; ++k) {
            const float e = 0.5f * (lo + hi);
            const Vec3 h = onHair({std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)}, 0.0f).at;
            if (h.y > mk.hairLine(h.z) + above) hi = e; else lo = e;
        }
        return {std::sin(a) * std::cos(hi), std::sin(hi), -std::cos(a) * std::cos(hi)};
    }

    // a head shaved: the skin darkened by the stubble, laid on the head's own triangles so it covers it exactly
    void shaved() {
        const auto& t = head.net[static_cast<std::size_t>(form)];
        std::vector<int> at_(head.at.size(), -1);
        const Vec3 dense = w.skin * 0.66f + w.hair * 0.22f;
        // how thick the stubble grows at a place: thinning out to bare skin at the hair's line and about the ears
        const auto grows = [&](Vec3 h) {
            float c = smoothstep(-0.008f, 0.022f, h.y - (mk.hairLine(h.z) + 0.010f));
            if (h.z > -0.010f) c *= 1.0f - smoothstep(0.068f, 0.076f, std::abs(h.x)) * smoothstep(0.030f, 0.012f, h.y);
            return c;
        };
        const auto vert = [&](std::uint32_t c) {
            if (at_[c] < 0) {
                const Vec3 h = head.at[c];
                const float g = grows(h);
                m.of(Plain, lerp(w.skin * 0.90f, dense, g) * (0.93f + 0.14f * noise(h.x * 600.0f, h.y * 600.0f, h.z * 600.0f))), m.layer = 0;
                at_[c] = static_cast<int>(m.put(h + facing[c] * (0.0004f * g - 0.0001f), facing[c], h.x, h.y));
                m.v.back().corner = static_cast<std::uint16_t>(c + 1);
            }
            return static_cast<std::uint32_t>(at_[c]);
        };
        for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
            bool skin = true, any = false;
            for (int e = 0; e < 3; ++e) { const std::uint32_t c = t[k + static_cast<std::size_t>(e)]; skin = skin && head.corner[c].part == 0; any = any || (skin && grows(head.at[c]) > 0.0f); }
            if (skin && any) m.tri(vert(t[k]), vert(t[k + 1]), vert(t[k + 2]));
        }
        if (form != 0) return;
        const auto& fine = head.net[0];
        float due = 0.0f;
        int n = 0;
        for (std::size_t k = 0; k + 2 < fine.size(); k += 3) {
            const std::uint32_t i = fine[k], j = fine[k + 1], l = fine[k + 2];
            if (head.corner[i].part != 0 || head.corner[j].part != 0 || head.corner[l].part != 0 || grows((head.at[i] + head.at[j] + head.at[l]) / 3.0f) < 0.03f) continue;
            due += 0.5f * length(cross(head.at[j] - head.at[i], head.at[l] - head.at[i]));
            while (due > 1.0f / 90000.0f) {
                due -= 1.0f / 90000.0f, ++n;
                float u = odd(n, 61), v = odd(n, 62);
                if (u + v > 1.0f) u = 1.0f - u, v = 1.0f - v;
                const Vec3 root = head.at[i] * (1.0f - u - v) + head.at[j] * u + head.at[l] * v, out = normalize(facing[i] + facing[j] + facing[l]);
                if (odd(n, 63) > grows(root)) continue;
                const Vec3 back = Vec3{0.0f, -0.4f, 1.0f} - out * dot(Vec3{0.0f, -0.4f, 1.0f}, out), go = normalize(normalize(back) + out * 0.7f);
                m.of(Hair, mk.salted(static_cast<float>(n + 9000)) * (0.9f + 0.6f * odd(n, 64))), m.layer = 0;
                m.tube({root - out * 0.0004f, root + go * (0.0024f + 0.0018f * odd(n, 65))}, {0.00028f, 0.00006f}, 3, false);
            }
        }
    }
    // A bowl cut's close cap hung out as a thick shell: a black wall under the fringe, torn at the temple. Once the locks' places have been
    // measured on it, it goes, and one even sheet hangs from the crown to the cut's edge within the locks: closed from without and from
    // within, so that nothing shows through under the fringe or at the sides.
    void bowlBacking(std::size_t made) {      // made: where the locks begin, which are not to be cleared with the cap
        const Vec3 b = base();
        const auto cap = [&](std::uint32_t i) { const Vertex& q = m.v[i]; const Vec3 h = q.at - b; return q.mat == Hair && (h.y > 0.0365f || std::abs(h.x) > 0.060f || h.z > -0.040f); };
        std::size_t n = 0;
        for (std::size_t k = 0; k + 2 < m.i.size(); k += 3) {
            if (m.i[k] < made && cap(m.i[k]) && cap(m.i[k + 1]) && cap(m.i[k + 2])) continue;
            for (std::size_t e = 0; e < 3; ++e) m.i[n++] = m.i[k + e];
        }
        m.i.resize(n);
        const int round_ = form == 0 ? 96 : form == 1 ? 40 : 20, down = form == 0 ? 16 : 7;
        const Vec3 crown_ = normalize({0.006f, 1.0f, 0.35f});
        for (const bool inner : {false, true}) {
            std::vector<std::uint32_t> at_(static_cast<std::size_t>((round_ + 1) * (down + 1)));
            m.of(Hair, mk.salted(2.0f) * (inner ? 0.45f : 0.70f)), m.layer = 0;
            for (int i = 0; i <= round_; ++i) {
                const Vec3 end = edge(tau * static_cast<float>(i % round_) / static_cast<float>(round_), 0.003f);
                for (int j = 0; j <= down; ++j) {
                    const float u = static_cast<float>(j) / static_cast<float>(down);
                    const Knot q = onHair(lerp(crown_, end, 0.78f * u), inner ? -0.0085f : -0.0075f);
                    at_[static_cast<std::size_t>(i * (down + 1) + j)] = static_cast<std::uint32_t>(m.put(q.at, inner ? q.out * -1.0f : q.out, std::atan2(q.at.x, -q.at.z) * 0.085f, -q.at.y));
                }
            }
            for (int i = 0; i < round_; ++i) for (int j = 0; j < down; ++j) {
                const auto v = [&](int x, int y) { return at_[static_cast<std::size_t>(x * (down + 1) + y)]; };
                const std::uint32_t p0 = v(i, j), p1 = v(i + 1, j), p2 = v(i + 1, j + 1), p3 = v(i, j + 1);
                if (inner) m.tri(p0, p1, p2), m.tri(p0, p2, p3);
                else m.tri(p0, p2, p1), m.tri(p0, p3, p2);
            }
        }
    }
    void rooted() {
        const auto& t = head.net[static_cast<std::size_t>(form)];
        std::vector<int> at_(head.at.size(), -1);
        const auto vert = [&](std::uint32_t c) {
            if (at_[c] < 0) {
                const Vec3 h = head.at[c];
                const float g = smoothstep(-0.002f, 0.024f, h.y - mk.hairLine(h.z));
                m.of(Plain, lerp(w.skin * 0.80f, mk.salted(1.0f) * 0.75f, g)), m.layer = 0;
                at_[c] = static_cast<int>(m.put(h + facing[c] * (0.0006f * g), facing[c], h.x, h.y));
                m.v.back().corner = static_cast<std::uint16_t>(c + 1);
            }
            return static_cast<std::uint32_t>(at_[c]);
        };
        for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
            bool on = true;
            for (int e = 0; e < 3; ++e) { const std::uint32_t c = t[k + static_cast<std::size_t>(e)]; const Vec3 h = head.at[c]; on = on && head.corner[c].part == 0 && h.y > mk.hairLine(h.z) - 0.004f && !(std::abs(h.x) > 0.072f && h.y < 0.016f && h.z > 0.0f); }
            if (on) m.tri(vert(t[k]), vert(t[k + 1]), vert(t[k + 2]));
        }
    }
    // a way that stays on the head: from place to place round it, never cutting across the air
    std::vector<Knot> hug(const std::vector<Vec3>& way, const std::vector<float>& lift) const {
        std::vector<Knot> out;
        for (std::size_t k = 0; k + 1 < way.size(); ++k) for (int q = 0; q < 4 || (k + 2 == way.size() && q == 4); ++q) {
            const float u = static_cast<float>(q) / 4.0f;
            out.push_back(onSkull(lerp(normalize(way[k]), normalize(way[k + 1]), u), lerp(lift[k], lift[k + 1], u)));
        }
        return out;
    }
    // ---- the face's hair ----
    // the skin as one meets it coming from before, at a height and a distance from the middle
    Knot onFace(float x, float y) const {
        float best = 1.0f;
        Vec3 n{0, 0, -1};
        const auto& t = head.net[0];
        for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
            if (head.corner[t[k]].part != 0) continue;
            const Vec3 a = head.at[t[k]], b = head.at[t[k + 1]], c = head.at[t[k + 2]];
            const float det = (b.y - c.y) * (a.x - c.x) + (c.x - b.x) * (a.y - c.y);
            if (std::abs(det) < 1e-12f) continue;
            const float u = ((b.y - c.y) * (x - c.x) + (c.x - b.x) * (y - c.y)) / det, v = ((c.y - a.y) * (x - c.x) + (a.x - c.x) * (y - c.y)) / det, q = 1.0f - u - v;
            if (u < 0.0f || v < 0.0f || q < 0.0f) continue;
            const float z = a.z * u + b.z * v + c.z * q;
            if (z < best) best = z, n = normalize(facing[t[k]] * u + facing[t[k + 1]] * v + facing[t[k + 2]] * q);
        }
        return {{x, y, best > 0.5f ? -0.082f : best}, n};
    }
    // One moustache, a single growth from tip to tip, thinning without a break to fine ends; loose hairs lie along it and make it bushy.
    void moustache(Vus kind) {
        // half its way (from the middle of the lip), and at each place how thick it is
        struct At { float x, y, r; };
        static const At trimmed[] = {{0.0005f, -0.0505f, 0.0036f}, {0.0080f, -0.0505f, 0.0052f}, {0.0160f, -0.0535f, 0.0044f}, {0.0220f, -0.0575f, 0.0027f}, {0.0265f, -0.0615f, 0.0006f}};
        static const At bushy[] = {{0.0005f, -0.0495f, 0.0060f}, {0.0090f, -0.0500f, 0.0095f}, {0.0190f, -0.0550f, 0.0090f}, {0.0270f, -0.0625f, 0.0065f}, {0.0330f, -0.0715f, 0.0012f}};
        static const At swept[] = {{0.0005f, -0.0495f, 0.0054f}, {0.0090f, -0.0500f, 0.0084f}, {0.0200f, -0.0555f, 0.0077f}, {0.0290f, -0.0650f, 0.0058f}, {0.0350f, -0.0770f, 0.0036f}, {0.0390f, -0.0880f, 0.0008f}};
        static const At cossack[] = {{0.0005f, -0.0495f, 0.0060f}, {0.0090f, -0.0500f, 0.0094f}, {0.0200f, -0.0560f, 0.0088f}, {0.0300f, -0.0680f, 0.0074f}, {0.0355f, -0.0850f, 0.0064f}, {0.0390f, -0.1040f, 0.0055f}, {0.0420f, -0.1240f, 0.0038f}, {0.0440f, -0.1420f, 0.0008f}};
        const At* shape = kind == Trimmed ? trimmed : kind == Bushy ? bushy : kind == Swept ? swept : cossack;
        const int count = kind == Cossack ? 8 : kind == Swept ? 6 : 5;
        const float lift = w.beard == Full ? 0.009f : w.beard == Short ? 0.003f : 0.0f;      // (it lies over a beard, not in it)
        struct Ring { Vec3 at, out; float r; };
        std::vector<Ring> half;
        float below = 0.0f;
        for (int k = 0; k < count; ++k) {
            Knot f = onFace(shape[k].x, std::max(shape[k].y, -0.112f));
            if (shape[k].y < -0.112f) f.at.y = shape[k].y, f.at.z -= 0.004f * ++below;      // (past the chin it hangs free)
            half.push_back({f.at + f.out * (shape[k].r * 0.34f + lift), f.out, shape[k].r});
        }
        std::vector<Ring> whole;      // left tip, through the middle, right tip
        for (std::size_t k = half.size(); k-- > 1;) { Ring q = half[k]; q.at.x = -q.at.x, q.out.x = -q.out.x; whole.push_back(q); }
        for (const Ring& q : half) whole.push_back(q);
        std::vector<Ring> way;
        const int fine = form == 0 ? 8 : form == 1 ? 3 : 1;
        const auto at_ = [&](int i) { return whole[static_cast<std::size_t>(std::clamp(i, 0, static_cast<int>(whole.size()) - 1))]; };
        for (int k = 0; k + 1 < static_cast<int>(whole.size()); ++k) for (int q = 0; q < fine || (k + 2 == static_cast<int>(whole.size()) && q == fine); ++q) {
            const float t = static_cast<float>(q) / static_cast<float>(fine), t2 = t * t, t3 = t2 * t;
            const Vec3 p0 = at_(k - 1).at, p1 = at_(k).at, p2 = at_(k + 1).at, p3 = at_(k + 2).at;
            way.push_back({(p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2 + (p1 * 3.0f - p0 - p2 * 3.0f + p3) * t3) * 0.5f, normalize(lerp(at_(k).out, at_(k + 1).out, t)), lerp(at_(k).r, at_(k + 1).r, t)});
        }
        const std::size_t n = way.size();
        const int sides = form == 0 ? 14 : form == 1 ? 8 : 5;
        std::vector<std::uint32_t> first;
        std::vector<Vec3> along_(n), out_at(n), across_(n);
        float along = 0.0f;
        for (std::size_t k = 0; k < n; ++k) {
            if (k) along += length(way[k].at - way[k - 1].at);
            const Vec3 f = normalize(way[std::min(k + 1, n - 1)].at - way[k ? k - 1 : 0].at), out = normalize(way[k].out - f * dot(way[k].out, f)), across = cross(out, f);
            along_[k] = f, out_at[k] = out, across_[k] = across;
            for (int q = 0; q <= sides; ++q) {
                const float a = tau * static_cast<float>(q) / static_cast<float>(sides), comb_ = 1.0f + 0.16f * (noise(along * 420.0f, static_cast<float>(q % sides) * 1.7f, 3.0f) - 0.5f);
                const Vec3 o = across * (std::cos(a) * way[k].r * comb_) + out * (std::sin(a) * way[k].r * 0.55f * comb_);
                m.of(Hair, mk.salted(static_cast<float>(q % sides) * 7.3f + 31.0f) * (0.80f + 0.30f * noise(along * 300.0f, a * 2.0f, 1.0f))), m.layer = 0;
                const auto id = m.put(way[k].at + o, normalize(across * (std::cos(a) * 0.55f) + out * std::sin(a)), static_cast<float>(q) / static_cast<float>(sides) * 0.04f, along);
                if (q == 0) first.push_back(id);
            }
        }
        for (std::size_t k = 0; k + 1 < n; ++k) for (int q = 0; q < sides; ++q) {
            const std::uint32_t a = first[k] + static_cast<std::uint32_t>(q), b = first[k + 1] + static_cast<std::uint32_t>(q);
            m.tri(a, a + 1, b + 1), m.tri(a, b + 1, b);
        }
        if (form == 2) return;
        // the hairs: rooted on its upper face, running outward and down, lying close
        const int hairs = (form == 0 ? 420 : 110) * (kind == Cossack ? 3 : 2) / 2;
        for (int h = 0; h < hairs; ++h) {
            const std::size_t k = std::min(n - 1, static_cast<std::size_t>(odd(h, 11) * static_cast<float>(n)));
            const float u = std::abs(2.0f * static_cast<float>(k) / static_cast<float>(n - 1) - 1.0f), a = lerp(-0.2f, 3.3f, odd(h, 12));
            const Vec3 root = way[k].at + across_[k] * (std::cos(a) * way[k].r * 0.85f) + out_at[k] * (std::sin(a) * way[k].r * 0.50f);
            const Vec3 away = along_[k] * (static_cast<float>(k) * 2.0f < static_cast<float>(n - 1) ? -1.0f : 1.0f);      // from the middle toward the nearer tip
            const Vec3 go = normalize(away + Vec3{0.0f, kind == Trimmed ? -0.45f : -0.75f, -0.05f});
            const float len = (kind == Trimmed ? 0.0045f : 0.0085f) * (0.6f + 0.8f * odd(h, 13)) * (1.0f - 0.3f * u);
            m.of(Hair, mk.salted(static_cast<float>(h) + 400.0f) * (0.75f + 0.6f * odd(h, 14))), m.layer = 0;
            m.tube({root, root + go * (len * 0.55f) + out_at[k] * 0.0011f, root + go * len}, {0.00052f, 0.00040f, 0.00008f}, 3, false);
        }
    }
    // A beard of one of the atlas's cuts is one surface: columns run from the cheek's line (or the upper lip) down over the jaw, on past the
    // chin to the beard's end and back under it. Above the jaw it lies on the face; its moustache is a part of it; loose hairs lie over all.
    void beard(Broda cut) {
        const float cheek = cut == Rounded ? 0.0060f : cut == Squared ? 0.0080f : 0.0125f, chinful = cut == Rounded ? 0.0140f : cut == Squared ? 0.0165f : 0.0230f;
        const auto cover = [&](Vec3 h) {
            const float x = std::abs(h.x), line = -0.055f + 0.050f * smoothstep(0.042f, 0.072f, x);
            // the rear edge: a narrow sideburn before the ear, turning forward at the angle of the jaw to follow it
            const float rear = (h.y > -0.045f ? 0.006f : h.y > -0.096f ? lerp(0.006f, -0.004f, (-0.045f - h.y) / 0.051f) : lerp(-0.004f, -0.044f, std::min((-0.096f - h.y) / 0.028f, 1.0f)))
                             + 0.005f * (noise(h.x * 140.0f, h.y * 140.0f, h.z * 60.0f) - 0.5f);
            const float burn = 0.026f * smoothstep(-0.030f, -0.012f, h.z) * smoothstep(0.064f, 0.075f, x);      // (the sideburn goes up into the hair)
            float c = smoothstep(line + burn + 0.009f, line + burn - 0.030f, h.y) * smoothstep(rear + 0.004f, rear - 0.028f, h.z);
            c *= 1.0f - smoothstep(-0.112f, -0.132f, h.y) * smoothstep(-0.078f, -0.050f, h.z);      // (not down the neck)
            c *= smoothstep(-0.152f, -0.136f, h.y);
            c *= smoothstep(0.85f, 1.45f, std::hypot(x / 0.027f, (h.y + 0.0645f) / 0.0105f));         // (the lips are bare)
            if (h.z < -0.055f && x < 0.048f) {      // over the upper lip and down into the rest
                const float mid = -0.0500f - 12.0f * x * x, deep = 0.0130f * (1.0f - std::pow(x / 0.050f, 2.0f)) + 0.003f;
                float top = smoothstep(1.0f, 0.25f, std::abs(h.y - mid) / deep);
                if (x < 0.022f) top *= smoothstep(-0.0635f, -0.0590f, h.y);
                c = std::max(c, top);
            }
            return c;
        };
        // where a level ray from the middle of the head, turned by phi from straight ahead, leaves the face
        const Vec3 axis{0.0f, 0.0f, -0.015f};
        std::vector<std::array<Vec3, 3>> low;
        const auto& fine = head.net[0];
        for (std::size_t k = 0; k + 2 < fine.size(); k += 3) {
            if (head.corner[fine[k]].part != 0) continue;
            const Vec3 p = head.at[fine[k]], q = head.at[fine[k + 1]], r = head.at[fine[k + 2]];
            if (std::min({p.y, q.y, r.y}) > 0.005f || std::max({p.y, q.y, r.y}) < -0.140f || std::min({p.z, q.z, r.z}) > 0.040f) continue;
            low.push_back({p, q, r});
        }
        const auto reach = [&](float phi, float y) {
            const Vec3 o{axis.x, y, axis.z}, d{std::sin(phi), 0.0f, -std::cos(phi)};
            float best = 0.0f;
            for (const auto& t : low) {
                const Vec3 e1 = t[1] - t[0], e2 = t[2] - t[0], p = cross(d, e2);
                const float det = dot(e1, p);
                if (std::abs(det) < 1e-12f) continue;
                const Vec3 from = o - t[0], q = cross(from, e1);
                const float u = dot(from, p) / det, v = dot(d, q) / det;
                if (u < 0.0f || v < 0.0f || u + v > 1.0f) continue;
                best = std::max(best, dot(e2, q) / det);
            }
            return best;
        };
        const float drop = cut == Squared ? 0.026f : cut == Rounded ? 0.028f : cut == Village ? 0.066f : cut == Forked ? 0.070f : 0.155f;
        const int cols = form == 0 ? 88 : form == 1 ? 44 : 24, rows = form == 0 ? 46 : form == 1 ? 24 : 13, back = form == 0 ? 6 : 3;
        const int high = rows + back + 1;
        std::vector<Vec3> at_(static_cast<std::size_t>((cols + 1) * high));
        std::vector<float> much(at_.size(), 0.0f);
        const auto id = [&](int i, int j) { return static_cast<std::size_t>(i * high + j); };
        for (int i = 0; i <= cols; ++i) {
            const float phi = lerp(-1.75f, 1.75f, static_cast<float>(i) / static_cast<float>(cols)), a = std::abs(phi);
            const float top = lerp(-0.040f, 0.022f, smoothstep(0.65f, 1.45f, a));
            // the lower edge of the jaw, at this turn of the head
            const float under = a < 0.5f ? lerp(-0.129f, -0.127f, a / 0.5f) : a < 0.9f ? lerp(-0.127f, -0.119f, (a - 0.5f) / 0.4f) : a < 1.2f ? lerp(-0.119f, -0.105f, (a - 0.9f) / 0.3f) : lerp(-0.105f, -0.045f, std::min((a - 1.2f) / 0.45f, 1.0f));
            const float jaw = under + 0.013f;      // (below this it hangs free)
            float long_;      // how far down this column goes past the jaw, 0..1
            if (cut == Squared) long_ = smoothstep(1.25f, 0.85f, a);
            else if (cut == Village || cut == Rounded) long_ = std::pow(std::max(1.0f - std::pow(a / 1.30f, 4.0f), 0.0f), 0.9f) * (1.0f - 0.10f * a * a);
            else if (cut == Clerical) long_ = std::max(1.0f - std::pow(a / 1.20f, 2.6f), 0.0f) * (1.0f - 0.12f * a * a);
            else long_ = std::max(1.0f - std::pow(a / 1.25f, 4.0f), 0.0f) * (0.68f + 0.32f * std::exp(-std::pow((a - 0.36f) / 0.24f, 2.0f)));      // (broad, parted into two blunt points)
            const float end = lerp(under - 0.002f, -0.122f - drop, long_) + 0.011f * long_ * (noise(phi * 21.0f, 2.0f, 7.0f) - 0.5f);      // (a ragged end)
            const float rooted = cover(axis + Vec3{std::sin(phi), 0.0f, -std::cos(phi)} * reach(phi, jaw) + Vec3{0.0f, jaw, 0.0f});      // (does it grow this far back at all)
            const float out = std::max(reach(phi, jaw), 0.030f) + lerp(cheek, chinful, smoothstep(1.0f, 0.3f, a)) * (1.0f - 0.74f * smoothstep(0.35f, 1.35f, a));
            const Vec3 d{std::sin(phi), 0.0f, -std::cos(phi)};
            // the column's length is shared between the face and what hangs
            const float onFace_ = top - jaw, free_ = jaw - end, share = std::clamp(onFace_ / (onFace_ + free_), 0.35f, 0.80f);
            for (int j = 0; j <= rows; ++j) {
                const float t = static_cast<float>(j) / static_cast<float>(rows);
                const float y = t <= share ? lerp(top, jaw, t / share) : lerp(jaw, end, (t - share) / (1.0f - share));
                const float down = t <= share ? 0.0f : (t - share) / (1.0f - share);
                Vec3 p;
                float c = rooted;
                const float rough = noise(phi * 24.0f, y * 38.0f, 4.0f) - 0.5f;      // (drawn out downward, as locks lie)
                if (t <= share) {
                    const float r = reach(phi, y);
                    const Vec3 h = axis + d * r + Vec3{0.0f, y, 0.0f};
                    c = cover(h);
                    const float chin = smoothstep(-0.078f, -0.108f, y) * smoothstep(0.9f, 0.25f, a);
                    const float lip = smoothstep(-0.062f, -0.052f, y) * smoothstep(0.040f, 0.020f, std::abs(h.x));
                    const float thick = (lerp(cheek, chinful, chin) + 0.0060f * lip) * (1.0f + 0.55f * rough) * (1.0f - 0.74f * smoothstep(0.35f, 1.35f, a));
                    const float sunk = std::hypot(h.x / 0.030f, (y + 0.0645f) / 0.013f) < 1.3f ? 0.0025f : 0.0004f;      // (deep only about the lips)
                    p = axis + d * (r + thick * c * c - sunk * (1.0f - c)) + Vec3{0.0f, y, 0.0f};
                } else {
                    const float end2 = down * down * down * down, taper = cut == Squared ? 0.08f * end2 : cut == Village || cut == Rounded ? 0.22f * end2 : cut == Clerical ? 0.26f * end2 : 0.20f * end2;
                    const float swell = std::sin(2.6f * down) * (cut == Squared ? 0.10f : cut == Village ? 0.24f : cut == Rounded ? 0.02f : cut == Clerical ? 0.20f : 0.18f);
                    const float locks = noise(phi * 11.0f + 2.0f * std::sin(y * 75.0f), y * 22.0f, 9.0f) - 0.5f;
                    const float free = out * (1.0f - taper) * (1.0f + 0.07f * rough + 0.22f * locks * down) - 0.016f * (1.0f - long_) * down;      // (where nothing hangs it turns in under the jaw)
                    p = axis + d * lerp(out - chinful - 0.004f, free, rooted) + Vec3{0.0f, y, 0.0f};
                    p.x *= 1.0f + swell;
                    if (cut == Clerical) p.x *= 1.0f - 0.22f * down * down, p.z -= 0.034f * smoothstep(0.0f, 0.6f, down) * long_;
                    else p.z -= 0.008f * smoothstep(0.0f, 0.6f, down) * long_;
                }
                at_[id(i, j)] = p, much[id(i, j)] = c;
            }
            for (int pass = 0; pass < 40; ++pass) for (int j = 1; j < rows; ++j) {
                Vec3& p = at_[id(i, j)];
                if (p.y > -0.074f) continue;
                const auto wide = [&](Vec3 q) { return std::hypot(q.x - axis.x, q.z - axis.z); };
                const float now = wide(p), mean = 0.5f * (wide(at_[id(i, j - 1)]) + wide(at_[id(i, j + 1)]));
                if (mean > now && now > 1e-4f) p.x = axis.x + (p.x - axis.x) * mean / now, p.z = axis.z + (p.z - axis.z) * mean / now;
            }
            // and back under, to close it
            const Vec3 last = at_[id(i, rows)], in = axis + d * 0.030f + Vec3{0.0f, std::max(end + 0.010f, -0.112f), 0.0f};
            for (int j = 1; j <= back; ++j) at_[id(i, rows + j)] = lerp(last, in, static_cast<float>(j) / static_cast<float>(back)), much[id(i, rows + j)] = rooted;
        }
        const auto facingAt = [&](int i, int j) {
            const Vec3 n = cross(at_[id(std::min(i + 1, cols), j)] - at_[id(std::max(i - 1, 0), j)], at_[id(i, std::min(j + 1, high - 1))] - at_[id(i, std::max(j - 1, 0))]);
            const float phi = lerp(-1.75f, 1.75f, static_cast<float>(i) / static_cast<float>(cols));
            return length(n) > 1e-9f ? normalize(n) : Vec3{std::sin(phi), 0.0f, -std::cos(phi)};
        };
        std::vector<std::uint32_t> first;
        for (int i = 0; i <= cols; ++i) for (int j = 0; j < high; ++j) {
            const Vec3 p = at_[id(i, j)];
            m.of(Hair, mk.salted(std::floor(p.x * 330.0f) + 613.0f * std::floor(p.y * 40.0f)) * (0.80f + 0.36f * noise(p.x * 420.0f, p.y * 60.0f, p.z * 380.0f))), m.layer = 0;
            m.tint = lerp(w.skin * 0.88f, m.tint, smoothstep(0.15f, 1.0f, much[id(i, j)]));
            const auto v = m.put(p, facingAt(i, j), p.x, -p.y);
            if (j == 0) first.push_back(v);
        }
        for (int i = 0; i < cols; ++i) for (int j = 0; j + 1 < high; ++j) {
            if (much[id(i, j)] + much[id(i + 1, j)] + much[id(i, j + 1)] + much[id(i + 1, j + 1)] <= 0.0f) continue;      // (nothing grows here)
            const std::uint32_t u = first[static_cast<std::size_t>(i)] + static_cast<std::uint32_t>(j), v = first[static_cast<std::size_t>(i + 1)] + static_cast<std::uint32_t>(j);
            m.tri(u, v + 1, v), m.tri(u, u + 1, v + 1);
        }
        if (form == 2) return;
        // the loose hairs: the same kind over the whole of it, lying the way the columns run; sideways along the moustache
        const float each = form == 0 ? 1.0f / 100000.0f : 1.0f / 24000.0f;      // of a square metre to a hair
        float due = 0.0f;
        int n = 0;
        for (int i = 0; i < cols; ++i) for (int j = 0; j < rows; ++j) {
            const Vec3 p = at_[id(i, j)], q = at_[id(i + 1, j)], r = at_[id(i, j + 1)], t = at_[id(i + 1, j + 1)];
            const float c = 0.25f * (much[id(i, j)] + much[id(i + 1, j)] + much[id(i, j + 1)] + much[id(i + 1, j + 1)]);
            if (c < 0.015f) continue;
            due += 0.5f * (length(cross(q - p, r - p)) + length(cross(q - t, r - t)));
            while (due > each) {
                due -= each, ++n;
                const float u = odd(n, 21), v = odd(n, 22);
                const Vec3 root = lerp(lerp(p, q, u), lerp(r, t, u), v), out = facingAt(i, j), along = normalize(r - p + t - q);
                const bool lip = root.y > -0.062f && std::abs(root.x) < 0.038f && root.z < -0.070f;
                Vec3 go = lip ? Vec3{root.x < 0.0f ? -1.0f : 1.0f, -0.60f, 0.10f} : along + Vec3{0.35f * (odd(n, 23) - 0.5f), -0.35f, 0.0f};
                go = normalize(go - out * dot(go, out) + out * 0.11f);
                const float len = (cut == Rounded ? (lip ? 0.0140f : 0.0100f) : cut == Squared ? 0.0120f : lip ? 0.0200f : 0.0280f) * (0.6f + 0.8f * odd(n, 24)) * (0.4f + 0.6f * c)
                                  * (lip ? 1.0f : 1.0f - 0.76f * smoothstep(0.30f, 1.35f, std::abs(std::atan2(root.x, axis.z - root.z))));      // (longest at the chin, close by the ear)
                m.of(Hair, mk.salted(static_cast<float>(n + 1000)) * (0.72f + 0.62f * odd(n, 14))), m.layer = 0;
                const Vec3 from = root + out * (0.0026f * (1.0f - std::min(c * 1.6f, 1.0f)) - 0.0006f);      // (at the edges they stand on the skin itself)
                const Vec3 wave = normalize(cross(go, out)) * (len * 0.16f * (odd(n, 25) - 0.5f) * 2.0f);
                const float fine_ = 0.45f + 0.55f * std::min(c * 1.4f, 1.0f);
                m.tube({from, from + go * (len * 0.35f) + out * (len * 0.11f) + wave, from + go * (len * 0.68f) + out * (len * 0.13f) - wave * 0.6f, from + go * len + out * (len * 0.06f)}, {0.00060f * fine_, 0.00052f * fine_, 0.00036f * fine_, 0.00006f}, 3, false);
            }
        }
    }
    void curls() {
        if (form == 2) return;
        const int n = form == 0 ? 340 : 170;
        for (int k = 0; k < n; ++k) {
            const float y = 1.0f - 1.55f * (static_cast<float>(k) + 0.5f) / static_cast<float>(n), a = 2.39996f * static_cast<float>(k), c = std::sqrt(1.0f - y * y);
            const Knot q = onHair({std::sin(a) * c, y, -std::cos(a) * c}, -0.001f);
            if (q.at.y < mk.hairLine(q.at.z) + 0.010f || (q.at.z < -0.055f && q.at.y < 0.066f + 0.016f * (odd(k, 9) - 0.5f)) || under(q.at)) continue;
            const Vec3 n_ = q.out, down = normalize(Vec3{0, -1, 0.15f} - n_ * dot(Vec3{0, -1, 0.15f}, n_) + Vec3{odd(k, 4) - 0.5f, 0, odd(k, 5) - 0.5f} * 0.9f), side = cross(n_, down);
            const float big = 0.0085f + 0.0045f * odd(k, 6), ph = tau * odd(k, 7);
            std::vector<Vec3> p; std::vector<float> r;
            const int steps = form == 0 ? 18 : 8;
            for (int i = 0; i <= steps; ++i) { const float u = static_cast<float>(i) / static_cast<float>(steps), t = tau * 1.35f * u + ph; p.push_back(q.at + down * (0.042f * u - 0.012f) + side * (big * std::sin(t)) + n_ * (big * 0.30f * (1.0f - std::cos(t)))); r.push_back((form == 0 ? 0.0024f : 0.0050f) * (1.0f - 0.60f * u)); }
            fibres(p, r, 0.82f + 0.4f * odd(k, 8), 0.60f, form == 0 ? 6 : 2);
        }
    }

    // The pot cut: thick hair from a whorl behind the crown, lying in clumps that each have their own depth, wave and length, so that
    // the edge is ragged and there are partings between them; under it the nape cut short and thinning to the neck.
    void bowl() {
        const Vec3 crown_ = normalize({0.006f, 1.0f, 0.35f});
        const int clumps = form == 0 ? 40 : 32, each = form == 0 ? 6 : 4;
        for (int layer = 0; layer < 3; ++layer) for (int g = 0; g < clumps; ++g) {
            const int key = g + 200 * layer;
            const float a = tau * (static_cast<float>(g) + 0.37f * static_cast<float>(layer) + 0.5f * (odd(key, 71) - 0.5f)) / static_cast<float>(clumps);
            const float back = 0.5f + 0.5f * std::cos(a);                                   // 1 before the face
            const float stop = -0.006f + 0.008f * static_cast<float>(layer) + 0.017f * odd(key, 72) * odd(key, 72) + 0.003f * back * odd(key, 73);
            const float high = -0.0082f + 0.0020f * static_cast<float>(2 - layer) + 0.0062f * odd(key, 74);
            const float swirl = 0.07f + 0.10f * (odd(key, 75) - 0.5f), ph = tau * odd(key, 76), shade = 0.56f + 0.82f * odd(key, 77);
            for (int l = 0; l < each; ++l) {
                const int one = key * 11 + l;
                const float off = (static_cast<float>(l) / static_cast<float>(each - 1) - 0.5f) * 0.85f * tau / static_cast<float>(clumps);
                const Vec3 to = edge(a + off * (0.75f + 0.5f * odd(one, 78)), stop + 0.007f * odd(one, 79)), flat_ = normalize(Vec3{to.x, 0.0f, to.z}), from = normalize(crown_ - flat_ * (0.05f + 0.22f * odd(one, 88)));      // (starting beyond the whorl, so it is closed over)
                const Vec3 side = normalize(cross(from, to));
                std::vector<Knot> k;
                for (int i = 0; i <= 7; ++i) {
                    const float u = static_cast<float>(i) / 7.0f, sn = std::sin(3.14159265f * u);
                    const Vec3 way = from * (1.0f - u) + to * u + side * (swirl * sn + 0.075f * std::sin(u * 8.0f + ph) * u - off * 0.35f * u * u);
                    // (full over the crown, turned in at the ends)
                    k.push_back(onHair(way, -0.001f + (high + 0.001f) * smoothstep(0.0f, 0.35f, u) + 0.0012f * sn - 0.0030f * smoothstep(0.80f, 1.0f, u) + 0.0008f * odd(one, 80)));
                }
                const std::vector<Knot> way = smooth(k, form == 0 ? 0.008f : 0.016f);      // (cut hair: it keeps its body to near the end)
                std::vector<Vec3> p; std::vector<float> r;
                for (std::size_t i = 0; i < way.size(); ++i) { const float u = static_cast<float>(i) / static_cast<float>(way.size() - 1); p.push_back(way[i].at); r.push_back((form == 0 ? 0.0046f : 0.0066f) * (u < 0.10f ? 0.7f + 3.0f * u : u > 0.82f ? 1.0f - 4.4f * (u - 0.82f) : 1.0f)); }
                fibres(p, r, shade * (0.86f + 0.28f * odd(one, 81)), 0.34f, form == 0 ? 10 : 5);
            }
        }
        const int nape = form == 0 ? 90 : 36;
        for (int k = 0; k < nape; ++k) {
            const float a = 3.14159265f + 2.1f * ((static_cast<float>(k) + odd(k, 82)) / static_cast<float>(nape) - 0.5f);
            comb(edge(a, 0.022f + 0.008f * odd(k, 83)), edge(a + 0.05f * (odd(k, 84) - 0.5f), -0.016f - 0.012f * odd(k, 85)), 0.0009f, 0.02f * (odd(k, 86) - 0.5f), form == 0 ? 0.0024f : 0.0045f, 0.62f + 0.4f * odd(k, 87));
        }
    }

    void men(Hairdo c) {
        if (c == Curly) { curls(); return; }
        if (form == 2) { if (c == Oseledets || c == Zaporozhets) shaved(); return; }
        const int n = form == 0 ? 130 : 70;
        const float thick = form == 0 ? 0.0058f : 0.0085f;
        const Vec3 crown_{0.006f, 1.0f, 0.35f};
        if (c == Bowl || c == DeepBowl) {
            bowl();
        } else if (c == Polka || c == Wave) {
            for (int k = 0; k < n; ++k) {
                const float u = (static_cast<float>(k) + odd(k, 1)) / static_cast<float>(n), a = tau * u;
                const bool left = std::sin(a) < -0.45f;                                   // the lesser side of the parting is combed straight down
                const float z = -0.75f * std::cos(a + (left ? 0.0f : 0.25f)) - 0.10f + 0.12f * odd(k, 2);      // (neighbours start beside each other: locks that cross look like wire)
                const Vec3 part_{-0.36f, 0.93f * std::cos(z), 0.93f * std::sin(z)};
                if (c == Wave && std::cos(a) > 0.55f) comb(edge(a * 0.8f - 0.25f, 0.004f), {0.50f + 0.3f * odd(k, 6), 0.80f, 0.20f + 0.4f * odd(k, 7)}, 0.0010f, -0.06f, thick * 1.1f, 0.88f + 0.28f * odd(k, 5), 0.008f + 0.007f * odd(k, 8));
                else comb(left ? part_ + Vec3{-0.05f, 0, 0} : part_ + Vec3{0.06f, 0.02f, 0}, edge(a + (left ? 0.0f : 0.25f), 0.006f + 0.016f * odd(k, 3)), 0.0000f + 0.0008f * odd(k, 4), left ? 0.0f : 0.06f, thick * 1.05f, 0.90f + 0.20f * odd(k, 5));
            }
        } else if (c == Elder) {      // long, swept back without a parting, down to the collar
            for (int k = 0; k < n; ++k) {
                const float a = tau * (static_cast<float>(k) + odd(k, 1)) / static_cast<float>(n), s = std::sin(a), back = std::abs(a - 3.14159265f);
                const Vec3 from = std::cos(a) > 0.3f ? edge(a, 0.004f) : Vec3{s * 0.45f, 0.90f, 0.10f - 0.3f * std::cos(a)};
                Vec3 to = std::cos(a) > 0.3f ? Vec3{s * 1.1f + (s > 0 ? 0.2f : -0.2f), 0.05f - 0.4f * odd(k, 2), 0.75f} : edge(back < 1.3f ? 3.14159265f + (a - 3.14159265f) * 1.05f : a + (s > 0 ? 0.35f : -0.35f), 0.0f) + Vec3{0, -0.06f * odd(k, 2), 0.05f};
                comb(from, to, 0.0006f + 0.0024f * odd(k, 3), 0.09f * std::sin(9.0f * odd(k, 4)), thick * 1.1f, 0.88f + 0.28f * odd(k, 5));
                // and their ends, waved, down the nape to the collar
                if (std::cos(a) < 0.35f && k % 2 == 0) {
                    std::vector<Knot> tail;
                    const Vec3 root = onHair(edge(a, 0.012f), 0.001f).at;
                    for (int i = 0; i <= 5; ++i) { const float u = static_cast<float>(i) / 5.0f, wv = std::sin(u * 7.0f + tau * odd(k, 6)) * 0.006f * u; const Vec3 h = root + Vec3{wv * std::cos(a), -0.050f * u, wv * std::sin(a) + 0.006f * u}; const Vec3 away = normalize(Vec3{h.x, 0.0f, h.z - 0.02f}); tail.push_back({h + away * (0.008f * std::sin(u * 3.14f)), away}); }
                    lock(tail, thick * 0.8f, 0.86f + 0.3f * odd(k, 7));
                }
            }
        } else if (c == Oseledets) {      // the head shaved but for a broad lock on top, swept forward and hanging by the right cheek
            shaved();
            forelock(1.0f, -0.050f);
        } else if (c == Zaporozhets) {      // the same, longer, and worn to the left
            shaved();
            forelock(-1.0f, -0.082f);
        }
    }
    // The Cossack's forelock (oseledets): loose, never a plait at the back. Rooted in a long patch on top, drawn forward and aside
    // over the temple, then hanging free beside the face with its end turned in. side: +1 the man's right; low: where it ends
    void forelock(float side, float low) {
        const int n = form == 0 ? 460 : 110;
        for (int k = 0; k < n; ++k) {
            const int c = k % 8;      // eight strands, each going its own way, with air between them
            const bool stray = k % 19 == 0;      // and single hairs that have got loose of them
            const float co = (static_cast<float>(c) + 0.5f) / 8.0f - 0.5f, cq = odd(c, 12) - 0.5f, o = odd(k, 1) - 0.5f, q = odd(k, 2) - 0.5f, along = odd(k, 3), in = odd(k, 6);
            const float loose = stray ? 0.012f : 0.0f, sx = loose * (odd(k, 21) - 0.5f), sz = loose * 1.6f * (odd(k, 22) - 0.5f);
            const Vec3 root{o * 0.68f, 1.0f, lerp(-0.52f, 0.36f, along)};      // (the front of the patch stands back from the brow)
            std::vector<Knot> way = hug({root, {side * 0.18f + o * 0.36f + co * 0.16f, 0.96f, lerp(-0.66f, -0.10f, along)}, {side * (0.36f + 0.22f * cq) + o * 0.06f, 0.70f, -0.82f + co * 0.46f + q * 0.04f}, {side * (0.70f + 0.08f * cq), 0.46f + cq * 0.20f, -0.66f + co * 0.62f + q * 0.05f}},
                                        {0.0004f, 0.0050f + 0.0140f * in + loose * 0.4f, 0.0070f + 0.0140f * in + loose * 0.6f, 0.0050f + 0.0100f * in + loose * 0.5f});
            // hanging, each strand closes upon itself to a point; one in eight goes furthest, to the fine curled end
            const float x = 0.076f + 0.013f * in + 0.008f * odd(c, 23) + sx, z = -0.050f + co * 0.070f + q * 0.004f + sz, wave = (0.0045f + 0.004f * odd(c, 24)) * std::sin(tau * odd(c, 14));
            const float reach = c == 2 ? 1.0f : 0.45f + 0.45f * odd(c, 25);
            const Vec3 tip{0.068f + 0.010f * odd(c, 26) + 0.0014f * q + sx, lerp(0.022f, low, reach) + 0.008f * odd(k, 4) * odd(k, 4), -0.066f + co * 0.034f + 0.0014f * o + sz};
            const auto free_ = [&](Vec3 own, float closed, float y) {
                const Vec3 p = lerp(own, Vec3{tip.x, y, tip.z}, closed);
                way.push_back({{side * p.x, y, p.z}, normalize(Vec3{side, 0.15f, -0.4f})});
            };
            free_({x + 0.002f, 0.0f, z}, 0.0f, 0.022f + q * 0.008f);
            free_({x + wave + 0.005f * (odd(k, 17) - 0.5f), 0.0f, z - 0.006f + 0.008f * (odd(k, 18) - 0.5f)}, 0.22f, lerp(0.022f, tip.y, 0.45f));
            free_({x - 0.002f - wave + 0.004f * (odd(k, 19) - 0.5f), 0.0f, z - 0.010f - wave}, 0.60f, lerp(0.022f, tip.y, 0.80f));
            if (k % 7 >= 2) free_(tip, 0.90f + 0.10f * odd(k, 8), lerp(0.022f, tip.y, 0.90f + 0.08f * odd(k, 9)));
            if (k % 7 >= 5) free_(tip, 1.0f, tip.y);
            if (c == 2 && k % 7 == 6) {
                way.push_back({{side * (tip.x - 0.005f), tip.y - 0.004f, tip.z - 0.005f}, normalize(Vec3{side, 0.15f, -0.4f})});
                way.push_back({{side * (tip.x - 0.011f), tip.y + 0.001f, tip.z - 0.008f}, normalize(Vec3{side, 0.15f, -0.4f})});
            }
            lock(way, stray ? 0.00045f : 0.0011f, (0.66f + 0.56f * odd(c, 16)) * (0.82f + 0.36f * odd(k, 7)));
        }
    }

    // what is new in the mesh goes with the head where it lies on it, with the body where it hangs below
    void hang(std::size_t from, bool hangs = true, float low = -0.135f, float high = -0.055f) const {
        for (std::size_t i = from; i < m.v.size(); ++i) {
            Vertex& q = m.v[i];
            const Vec3 h = q.at;
            q.at = h + base();
            const float t = hangs ? smoothstep(low, high, h.y) : 1.0f;
            const auto body = mk.weigh(q.at, false);
            float much[kTrue] = {}, sum = 0.0f, best[4];
            for (std::size_t e = 0; e < 4; ++e) much[body.bone[e]] += static_cast<float>(body.much[e]) / 255.0f * (1.0f - t);
            much[BHead] += t;
            for (std::size_t e = 0; e < 4; ++e) { int top = 0; for (int k = 1; k < kTrue; ++k) if (much[k] > much[top]) top = k; q.bone[e] = static_cast<std::uint8_t>(top), best[e] = much[top], sum += much[top], much[top] = 0.0f; }
            int rest = 255;
            for (std::size_t e = 3; e > 0; --e) q.much[e] = static_cast<std::uint8_t>(std::lround(255.0f * best[e] / std::max(sum, 1e-6f))), rest -= q.much[e];
            q.much[0] = static_cast<std::uint8_t>(std::max(rest, 0));
        }
    }
};

template <class Near> void hairdoOn(Mesh& m, int form, const Maker& mk, const Who& w, const HeadShape& head, const std::vector<Vec3>& facing, const Near& near_) {
    const Hairdo c = mk.style();
    if (c == NoDo || (c == Tucked && w.hat != HNone)) return;      // (a married woman's plaits are under her kerchief)
    Plaiter p{m, mk, w, head, facing, form, 0, {}};
    const auto seat = [&](std::size_t from, bool hangs) {      // with the head's shapes and faces where it lies against them, and on its bones
        for (std::size_t i = from; i < m.v.size(); ++i) {
            const Vec3 h = m.v[i].at;
            const int k = h.y > (w.she ? -0.045f : -0.150f) ? near_.find(h) : -1;
            m.v[i].corner = k >= 0 && length(head.at[static_cast<std::size_t>(k)] - h) < 0.045f ? static_cast<std::uint16_t>(k + 1) : 0;
        }
        p.hang(from, hangs);
    };
    const float size = w.child > 0.0f ? 0.82f : 1.0f;
    p.measure(m);
    const std::size_t from = m.v.size();
    if (!w.she) p.men(c);
    else if (c == TwoBraids) p.two(size, {0.36f, 0.022f, 0.026f});
    else p.crown(c == Wreath, size);
    if (!w.she && (c == Bowl || c == DeepBowl)) p.bowlBacking(from), p.rooted();
    if (w.she) p.swept();
    else p.fuzz(c);
    seat(from, w.she);
    if (!w.she && (w.moustache || w.beard >= Short)) {
        const std::size_t chin = m.v.size();
        const bool bearded = w.beard >= Short;
        if (bearded) p.beard(w.broda != ByWear ? w.broda : w.beard == Full ? Village : Squared);      // (the face's corners are the head's own)
        else p.moustache(w.vus != ByAge ? w.vus : c == Oseledets || c == Zaporozhets ? Cossack : w.age < 0.30f ? Trimmed : w.age < 0.80f ? Bushy : Swept);
        for (std::size_t i = chin; i < m.v.size(); ++i) {
            if (m.v[i].corner != 0) continue;
            const Vec3 h = m.v[i].at;
            const int k = h.y > -0.150f ? near_.find(h) : -1;
            m.v[i].corner = k >= 0 && length(head.at[static_cast<std::size_t>(k)] - h) < 0.030f ? static_cast<std::uint16_t>(k + 1) : 0;
        }
        p.hang(chin, bearded, -0.260f, -0.125f);      // (only the end of a long beard stays with the chest)
    }
}

}  // namespace shaping
}  // namespace lany
