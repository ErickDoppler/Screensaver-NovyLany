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

    void locks(float shade) { m.of(Hair, w.hair * shade), m.layer = 0; }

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
                else p.push_back(way[k].at + side * (wide * 0.56f * thin * std::sin(a)) + out * (wide * 0.26f * thin * std::sin(2.0f * a))), r.push_back(wide * 0.50f * thin);
            }
            locks(0.84f + 0.13f * static_cast<float>(s));
            m.tube(p, r, form == 0 ? 9 : form == 1 ? 6 : 4, true);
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
            locks(0.92f);      // the loose end below the tie
            m.tube({end, end + down * 0.030f, end + down * (0.075f * size)}, {wide * 0.55f, wide * 0.68f, 0.0015f}, form ? 5 : 9, true, 0.6f);
            ribbon(end, down, {0, 0, -1}, wide * 0.72f, tie);
        }
    }

    // what is new in the mesh goes with the head where it lies on it, with the body where it hangs below
    void hang(std::size_t from) const {
        for (std::size_t i = from; i < m.v.size(); ++i) {
            Vertex& q = m.v[i];
            const Vec3 h = q.at;
            q.at = h + base();
            const float t = smoothstep(-0.135f, -0.055f, h.y);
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
    if (w.hairdo == NoDo || (w.hairdo == Tucked && w.hat != HNone)) return;      // (a married woman's plaits are under her kerchief)
    Plaiter p{m, mk, w, head, facing, form};
    const std::size_t from = m.v.size();
    const float size = w.child > 0.0f ? 0.82f : 1.0f;
    if (w.hairdo == TwoBraids) p.two(size, {0.36f, 0.022f, 0.026f});
    else p.crown(w.hairdo == Wreath, size);
    for (std::size_t i = from; i < m.v.size(); ++i) {      // and with the head's shapes and faces where it lies against them
        const Vec3 h = m.v[i].at;
        const int c = h.y > -0.045f ? near_.find(h) : -1;
        m.v[i].corner = c >= 0 && length(head.at[static_cast<std::size_t>(c)] - h) < 0.045f ? static_cast<std::uint16_t>(c + 1) : 0;
    }
    p.hang(from);
}

}  // namespace shaping
}  // namespace lany
