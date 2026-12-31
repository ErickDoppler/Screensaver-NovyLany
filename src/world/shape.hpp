// Shapes: what everything here is built of. Boxes, beams, lathed and lofted things, cards with leaves on them, each with a material and a colour of its own.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>

#include "core/mathx.hpp"
#include "core/rng.hpp"

namespace lany {

using mc::Vec2;
using mc::Vec3;
using mc::Rng;

// What a thing is made of (the shader knows how each looks).
enum Mat : std::uint8_t {
    Plain = 0, Whitewash, Thatch, Wood, Masonry, Rock, Leaf, Bark, Cloth, Metal, Window, Glow, Brick, Skin, Embroidery, Copper, Hair, Engine, Shingle, Straw, Haze, Glass, Fleece, Drink, Dress, Eye, Flesh
};

struct Vertex {
    Vec3 at;
    std::int8_t normal[4];
    float u, v;
    std::uint8_t tint[4];             // colour (its square root, for the dark ones' sake), and how much of the sky it sees
    std::uint8_t mat, sway, layer, spare;
    std::uint8_t bone[4], much[4];    // which bones it hangs on, for what has any
    std::uint16_t corner, spare2;     // the corner of the shared head it moves with (one more than its number; 0: none)
};
static_assert(sizeof(Vertex) == 44);

struct Solid { Vec3 at, half; float yaw = 0.0f; bool round = false; };   // what stops a walker, in the model's own frame

struct Xf {   // a turn, a size, a place
    Vec3 x{1, 0, 0}, y{0, 1, 0}, z{0, 0, 1}, o{0, 0, 0};
    Vec3 point(Vec3 p) const { return x * p.x + y * p.y + z * p.z + o; }
    Vec3 way(Vec3 p) const { return x * p.x + y * p.y + z * p.z; }
    Xf operator*(const Xf& b) const { return {way(b.x), way(b.y), way(b.z), point(b.o)}; }
};
inline Xf move(Vec3 t) { Xf r; r.o = t; return r; }
inline Xf move(float x, float y, float z) { return move(Vec3{x, y, z}); }
inline Xf turnY(float a) { const float s = std::sin(a), c = std::cos(a); Xf r; r.x = {c, 0, s}, r.z = {-s, 0, c}; return r; }   // (as a yaw: from north to the east)
inline Xf turnX(float a) { const float s = std::sin(a), c = std::cos(a); Xf r; r.y = {0, c, s}, r.z = {0, -s, c}; return r; }
inline Xf turnZ(float a) { const float s = std::sin(a), c = std::cos(a); Xf r; r.x = {c, s, 0}, r.y = {-s, c, 0}; return r; }
inline Xf grow(float x, float y, float z) { Xf r; r.x.x = x, r.y.y = y, r.z.z = z; return r; }
inline Xf grow(float s) { return grow(s, s, s); }

struct Mesh {
    std::vector<Vertex> v;
    std::vector<std::uint32_t> i;
    Xf at;                            // where the next piece goes
    Mat mat = Plain;
    Vec3 tint{0.5f, 0.5f, 0.5f};
    float ao = 1.0f, sway = 0.0f;
    int layer = 0;
    bool dye = false;                 // the one who places it gives it its colour

    Mesh& of(Mat m, Vec3 c) { mat = m, tint = c; return *this; }
    std::uint32_t put(Vec3 p, Vec3 n, float u, float w, float shade = 1.0f, float bends = -1.0f) {
        Vertex q{};
        q.at = at.point(p);
        const Vec3 m = mc::normalize(at.way(n));   // (good enough for what is not stretched much)
        q.normal[0] = static_cast<std::int8_t>(std::lround(m.x * 127.0f)), q.normal[1] = static_cast<std::int8_t>(std::lround(m.y * 127.0f)), q.normal[2] = static_cast<std::int8_t>(std::lround(m.z * 127.0f));
        q.u = u, q.v = w;
        const auto root = [](float c) { return static_cast<std::uint8_t>(std::lround(255.0f * std::sqrt(mc::saturate(c)))); };
        q.tint[0] = root(tint.x), q.tint[1] = root(tint.y), q.tint[2] = root(tint.z), q.tint[3] = static_cast<std::uint8_t>(255.0f * mc::saturate(ao * shade));
        q.mat = mat, q.sway = static_cast<std::uint8_t>(255.0f * mc::saturate(bends < 0.0f ? sway : bends)), q.layer = static_cast<std::uint8_t>(layer), q.spare = dye ? 255 : 0;
        v.push_back(q);
        return static_cast<std::uint32_t>(v.size() - 1);
    }
    void tri(std::uint32_t a, std::uint32_t b, std::uint32_t c) { i.push_back(a), i.push_back(b), i.push_back(c); }
    // Four corners, against the clock as one looks at it; u and v in metres.
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, float sa = 1.0f, float sb = 1.0f, float sc = 1.0f, float sd = 1.0f) {
        const Vec3 n = mc::normalize(mc::cross(c - a, d - b));
        const float w = 0.5f * (mc::length(b - a) + mc::length(c - d)), h = 0.5f * (mc::length(d - a) + mc::length(c - b));
        const auto p = put(a, n, 0, 0, sa), q = put(b, n, w, 0, sb), r = put(c, n, w, h, sc), s = put(d, n, 0, h, sd);
        tri(p, q, r), tri(p, r, s);
    }
    void face(Vec3 a, Vec3 b, Vec3 c) {
        const Vec3 n = mc::normalize(mc::cross(b - a, c - a));
        const float w = mc::length(b - a);
        const Vec3 e = (b - a) * (1.0f / std::max(w, 1e-6f));
        const float cu = mc::dot(c - a, e);
        const auto p = put(a, n, 0, 0), q = put(b, n, w, 0), r = put(c, n, cu, mc::length(c - a - e * cu));
        tri(p, q, r);
    }
    void box(Vec3 lo, Vec3 hi, bool bottom = false) {
        const Vec3 a{lo.x, lo.y, hi.z}, b{hi.x, lo.y, hi.z}, c{hi.x, lo.y, lo.z}, d{lo.x, lo.y, lo.z}, e{lo.x, hi.y, hi.z}, f{hi.x, hi.y, hi.z}, g{hi.x, hi.y, lo.z}, h{lo.x, hi.y, lo.z};
        quad(a, b, f, e), quad(b, c, g, f), quad(c, d, h, g), quad(d, a, e, h), quad(e, f, g, h);
        if (bottom) quad(d, c, b, a);
    }
    void crate(Vec3 mid, Vec3 size) { box(mid - size * 0.5f, mid + size * 0.5f, true); }
    // A squared timber from a to b.
    void beam(Vec3 a, Vec3 b, float w, float h, Vec3 up = {0, 1, 0}) {
        const Vec3 f = mc::normalize(b - a);
        if (std::abs(mc::dot(f, up)) > 0.97f) up = {1, 0, 0};
        const Vec3 r = mc::normalize(mc::cross(f, up)) * (w * 0.5f), u = mc::normalize(mc::cross(r, f)) * (h * 0.5f);
        const Vec3 p[8] = {a - r - u, a + r - u, a + r + u, a - r + u, b - r - u, b + r - u, b + r + u, b - r + u};
        const float l = mc::length(b - a);
        const auto side = [&](int k, int m, Vec3 n, float wide) {   // (the grain runs along it)
            const auto q0 = put(p[k], n, 0, 0), q1 = put(p[m], n, wide, 0), q2 = put(p[m + 4], n, wide, l), q3 = put(p[k + 4], n, 0, l);
            tri(q0, q1, q2), tri(q0, q2, q3);
        };
        side(1, 0, u * -1.0f, w), side(2, 1, r, h), side(3, 2, u, w), side(0, 3, r * -1.0f, h);
        quad(p[0], p[1], p[2], p[3]), quad(p[5], p[4], p[7], p[6]);
    }
    // Something round along a way: its middle and its half width at each point.
    void tube(const std::vector<Vec3>& p, const std::vector<float>& r, int sides, bool caps = true, float flat = 1.0f, const std::vector<float>* bends = nullptr) {
        const std::size_t n = p.size();
        std::vector<std::uint32_t> first;
        Vec3 side{0, 0, 0};
        float along = 0.0f;
        for (std::size_t k = 0; k < n; ++k) {
            const Vec3 f = mc::normalize(p[std::min(k + 1, n - 1)] - p[k ? k - 1 : 0]);
            if (k == 0) side = mc::normalize(mc::cross(std::abs(f.y) > 0.9f ? Vec3{0, 0, 1} : Vec3{0, 1, 0}, f));
            else side = mc::normalize(side - f * mc::dot(side, f)), along += mc::length(p[k] - p[k - 1]);
            const Vec3 up = mc::cross(f, side);
            const float slope = k + 1 < n ? (r[k] - r[k + 1]) / std::max(mc::length(p[k + 1] - p[k]), 1e-4f) : (r[k - 1] - r[k]) / std::max(mc::length(p[k] - p[k - 1]), 1e-4f);
            for (int q = 0; q <= sides; ++q) {
                const float a = mc::kTau * static_cast<float>(q) / static_cast<float>(sides);
                const Vec3 o = side * std::cos(a) + up * (std::sin(a) * flat);
                const auto id = put(p[k] + o * r[k], o + f * std::clamp(slope, -2.0f, 2.0f), static_cast<float>(q) / static_cast<float>(sides) * mc::kTau * std::max(r[0], 0.05f), along, 1.0f, bends ? (*bends)[k] : -1.0f);
                if (q == 0) first.push_back(id);
            }
        }
        for (std::size_t k = 0; k + 1 < n; ++k) for (int q = 0; q < sides; ++q) {
            const std::uint32_t a = first[k] + static_cast<std::uint32_t>(q), b = first[k + 1] + static_cast<std::uint32_t>(q);
            tri(a, a + 1, b + 1), tri(a, b + 1, b);
        }
        if (caps) for (const std::size_t k : {std::size_t{0}, n - 1}) {
            if (r[k] < 1e-3f) continue;
            const Vec3 f = mc::normalize(k ? p[k] - p[k - 1] : p[0] - p[1]);
            const auto c = put(p[k], f, 0, 0);
            std::uint32_t was = 0;
            for (int q = 0; q <= sides; ++q) {
                const Vertex& e = v[first[k] + static_cast<std::uint32_t>(q)];
                Vertex w = e;
                const Vec3 m = mc::normalize(at.way(f));
                w.normal[0] = static_cast<std::int8_t>(m.x * 127.0f), w.normal[1] = static_cast<std::int8_t>(m.y * 127.0f), w.normal[2] = static_cast<std::int8_t>(m.z * 127.0f);
                w.u = std::cos(mc::kTau * static_cast<float>(q) / static_cast<float>(sides)) * r[k], w.v = std::sin(mc::kTau * static_cast<float>(q) / static_cast<float>(sides)) * r[k];
                v.push_back(w);
                const auto id = static_cast<std::uint32_t>(v.size() - 1);
                if (q) { if (k) tri(c, was, id); else tri(c, id, was); }
                was = id;
            }
        }
    }
    void rod(Vec3 a, Vec3 b, float r, int sides = 6, bool caps = true) { tube({a, b}, {r, r}, sides, caps); }
    // Turned on a lathe about y: half width and height, from the foot up. sx, sz: pressed flat; facets: with flat sides, as a tower with eight of them has.
    void lathe(const std::vector<Vec2>& p, int sides, float sx = 1.0f, float sz = 1.0f, bool facets = false, float turn = 0.0f) {
        const std::size_t n = p.size();
        float along = 0.0f, most = 0.05f;
        for (const Vec2& q : p) most = std::max(most, q.x);
        const auto normalAt = [&](std::size_t k, bool below) {
            Vec2 d{0, 0};
            if (k > 0 && (below || !sharp(p, k))) d = d + mc::normalize(p[k] - p[k - 1]);
            if (k + 1 < n && (!below || !sharp(p, k))) d = d + mc::normalize(p[k + 1] - p[k]);
            return mc::normalize(Vec2{d.y, -d.x});
        };
        for (std::size_t k = 0; k + 1 < n; ++k) {
            const Vec2 na = normalAt(k, false), nb = normalAt(k + 1, true);
            const float next = along + mc::length(p[k + 1] - p[k]);
            if (next - along < 1e-6f) continue;
            const auto ring = [&](std::size_t m, Vec2 nn, float a, float normalA, float w) {
                const float c = std::cos(a), s = std::sin(a), cn = std::cos(normalA), sn = std::sin(normalA);
                return put({p[m].x * c * sx, p[m].y, p[m].x * s * sz}, Vec3{nn.x * cn / sx, nn.y, nn.x * sn / sz}, a * most, w);
            };
            std::uint32_t wa = 0, wb = 0;
            for (int q = 0; q <= sides; ++q) {
                const float a = turn + mc::kTau * static_cast<float>(q) / static_cast<float>(sides);
                if (facets) {
                    if (q == sides) break;
                    const float b = a + mc::kTau / static_cast<float>(sides), m = 0.5f * (a + b);
                    const auto e = ring(k, na, a, m, along), f = ring(k, na, b, m, along), g = ring(k + 1, nb, b, m, next), h = ring(k + 1, nb, a, m, next);
                    tri(e, g, f), tri(e, h, g);
                } else {
                    const auto e = ring(k, na, a, a, along), f = ring(k + 1, nb, a, a, next);
                    if (q) tri(wa, wb, e), tri(e, wb, f);
                    wa = e, wb = f;
                }
            }
            along = next;
        }
    }
    static bool sharp(const std::vector<Vec2>& p, std::size_t k) { return k > 0 && k + 1 < p.size() && mc::dot(mc::normalize(p[k] - p[k - 1]), mc::normalize(p[k + 1] - p[k])) < 0.72f; }
    // A lump: a ball pressed to size, its surface moved in and out by `bump` (which is given the direction).
    void blob(Vec3 mid, Vec3 half, int rings, int sides, const std::function<float(Vec3)>& bump = {}) {
        std::vector<std::uint32_t> id;
        const auto spot = [&](float a, float b) { const Vec3 d{std::cos(a) * std::sin(b), std::cos(b), std::sin(a) * std::sin(b)}; const float g = bump ? bump(d) : 1.0f; return Vec3{d.x * half.x * g, d.y * half.y * g, d.z * half.z * g}; };
        for (int k = 0; k <= rings; ++k) for (int q = 0; q <= sides; ++q) {
            const float b = mc::kPi * static_cast<float>(k) / static_cast<float>(rings), a = mc::kTau * static_cast<float>(q == sides ? 0 : q) / static_cast<float>(sides);
            const Vec3 p = spot(a, b);
            Vec3 n;
            if (bump) {
                const float e = 0.08f, bb = mc::clampf(b, e, mc::kPi - e);
                n = mc::cross(spot(a, bb + e) - spot(a, bb - e), spot(a + e, bb) - spot(a - e, bb)) * -1.0f;
                if (mc::dot(n, p) < 0.0f) n = n * -1.0f;
            } else n = {p.x / (half.x * half.x), p.y / (half.y * half.y), p.z / (half.z * half.z)};
            id.push_back(put(mid + p, n, static_cast<float>(q) / static_cast<float>(sides) * mc::kTau * half.x, b * half.y));
        }
        const auto w = static_cast<std::size_t>(sides + 1);
        for (int k = 0; k < rings; ++k) for (int q = 0; q < sides; ++q) {
            const std::size_t a = static_cast<std::size_t>(k) * w + static_cast<std::size_t>(q);
            tri(id[a], id[a + 1], id[a + w]), tri(id[a + 1], id[a + w + 1], id[a + w]);
        }
    }
    // A picture (its layer of the plants' pictures) on a card; the normal is given, for a crown is lit as a whole.
    void card(Vec3 mid, Vec3 right, Vec3 up, Vec3 n, float shade = 1.0f, float low = -1.0f, float high = -1.0f) {
        const auto a = put(mid - right - up, n, 0, 1, shade, low), b = put(mid + right - up, n, 1, 1, shade, low), c = put(mid + right + up, n, 1, 0, shade, high), d = put(mid - right + up, n, 0, 0, shade, high);
        tri(a, b, c), tri(a, c, d);
    }
    // A sheet through rows of points, smooth all over; closed: each row runs into its own beginning.
    void sheet(const std::vector<std::vector<Vec3>>& rows, bool closed, bool flip = false, const std::vector<float>* shade = nullptr) {
        const std::size_t n = rows.size(), m = rows[0].size();
        std::vector<std::uint32_t> id;
        float down = 0.0f;
        for (std::size_t k = 0; k < n; ++k) {
            float along = 0.0f;
            if (k) down += mc::length(rows[k][m / 2] - rows[k - 1][m / 2]);
            for (std::size_t q = 0; q < m + (closed ? 1 : 0); ++q) {
                const std::size_t c = q % m, l = closed ? (c + m - 1) % m : (c ? c - 1 : 0), r = closed ? (c + 1) % m : std::min(c + 1, m - 1);
                if (q) along += mc::length(rows[0][c] - rows[0][(q - 1) % m]);
                const std::size_t a = k ? k - 1 : 0, b = std::min(k + 1, n - 1);
                Vec3 across = rows[k][r] - rows[k][l];
                if (mc::length(across) < 1e-4f) across = rows[a][r] - rows[a][l];
                Vec3 nn = mc::normalize(mc::cross(across, rows[b][c] - rows[a][c]));
                id.push_back(put(rows[k][c], flip ? nn * -1.0f : nn, along, down, shade ? (*shade)[k] : 1.0f));
            }
        }
        const std::size_t w = m + (closed ? 1 : 0);
        for (std::size_t k = 0; k + 1 < n; ++k) for (std::size_t q = 0; q + 1 < w; ++q) tri(id[k * w + q], id[k * w + q + 1], id[(k + 1) * w + q + 1]), tri(id[k * w + q], id[(k + 1) * w + q + 1], id[(k + 1) * w + q]);
    }
    void add(const Mesh& m, const Xf& x) {
        const auto base = static_cast<std::uint32_t>(v.size());
        const Xf t = at * x;
        for (Vertex q : m.v) {
            const Vec3 n = mc::normalize(t.way({static_cast<float>(q.normal[0]), static_cast<float>(q.normal[1]), static_cast<float>(q.normal[2])}));
            q.at = t.point(q.at), q.normal[0] = static_cast<std::int8_t>(std::lround(n.x * 127.0f)), q.normal[1] = static_cast<std::int8_t>(std::lround(n.y * 127.0f)), q.normal[2] = static_cast<std::int8_t>(std::lround(n.z * 127.0f));
            v.push_back(q);
        }
        for (const std::uint32_t k : m.i) i.push_back(base + k);
    }
};

struct Model {
    Mesh lod[4];                      // near, further, far (empty: the one before does)
    std::vector<Solid> solids;
    Vec3 chimney{0, -1, 0};           // where smoke comes out, if above 0
    float see = 400.0f;               // metres it is drawn to
    float reach[2] = {40.0f, 160.0f}; // where the first and the second give over
    bool shadow = true, leafy = false;   // leafy: its shadow may be of a coarser form
    float radius = 1.0f, low = 0.0f, high = 1.0f;   // filled in when the library is closed
};

}  // namespace lany
