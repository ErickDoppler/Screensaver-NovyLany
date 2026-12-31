// Composing a shirt's embroidery: garment part, band or panel, repeated motif, stitches. Motifs: geometric ones are built by rule about their middle,
// flowers and branches are drawn square by square here. docs/EMBROIDERY.md.
#include "world/ornament.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <thread>

#include "core/rng.hpp"

namespace lany {

const char* const kRegionName[kOrnRegions] = {"Polissia", "Volyn", "Kyiv region", "Chernihiv region", "Podillia", "Hutsul region", "Pokuttia", "Bukovyna", "Lemko region", "Boyko region", "Zakarpattia",
                                              "Central Ukraine", "Southern Ukraine", "Eastern Ukraine"};

namespace {

// ---- threads ----
const mc::Vec3 kRed{0.36f, 0.018f, 0.016f}, kDeepRed{0.17f, 0.008f, 0.014f}, kBlack{0.012f, 0.010f, 0.011f}, kBlue{0.018f, 0.050f, 0.22f}, kSky{0.09f, 0.19f, 0.36f}, kGreen{0.032f, 0.14f, 0.040f},
    kOlive{0.11f, 0.13f, 0.030f}, kOrange{0.55f, 0.17f, 0.012f}, kYellow{0.62f, 0.40f, 0.035f}, kWhite{0.78f, 0.76f, 0.70f}, kGrey{0.35f, 0.34f, 0.31f}, kBrown{0.11f, 0.040f, 0.014f}, kPlum{0.12f, 0.018f, 0.070f},
    kEcru{0.42f, 0.30f, 0.16f};
struct Palette { const char* name; mc::Vec3 a, b, c; };      // the first rules, the second answers, the third is used sparingly
const Palette kPalettes[] = {
    {"red", kRed, kDeepRed, kRed},                          // 0
    {"red and black", kRed, kBlack, kRed},                  // 1
    {"black and red", kBlack, kRed, kYellow},               // 2
    {"black and white-grey", kBlack, kGrey, kBlack},        // 3
    {"blue", kBlue, kSky, kBlue},                           // 4
    {"blue and red", kBlue, kRed, kSky},                    // 5
    {"red and green", kRed, kGreen, kYellow},               // 6
    {"floral", kRed, kGreen, kBlue},                        // 7
    {"white on white", kWhite, kGrey, kWhite},              // 8
    {"brown and ochre", kBrown, kEcru, kOrange},            // 9
    {"orange and green", kOrange, kGreen, kYellow},         // 10
    {"cherry and black", kDeepRed, kBlack, kOlive},         // 11
    {"red, black and yellow", kRed, kBlack, kYellow},       // 12
    {"plum and green", kPlum, kGreen, kRed},                // 13
};

// Tendencies only, not rules of any village or year: colours (indices above), how often flowers rather than geometry, density, stitch, and the stitch's size in mm.
struct Region { int colours[4]; float floral; int density, stitch; float mm; int chest[2], sleeve[2]; };
const Region kRegions[kOrnRegions] = {
    {{0, 0, 1, 0}, 0.05f, 0, 1, 2.3f, {0, 3}, {0, 0}},       // Polissia: red, level geometric bands, much bare cloth
    {{0, 1, 0, 5}, 0.15f, 0, 1, 2.3f, {0, 3}, {0, 1}},       // Volyn
    {{1, 1, 7, 0}, 0.60f, 1, 1, 2.1f, {1, 0}, {1, 2}},       // Kyiv: red and black, vine and rose
    {{8, 1, 0, 8}, 0.30f, 1, 3, 2.2f, {1, 2}, {1, 0}},       // Chernihiv: white on white, satin
    {{2, 11, 2, 3}, 0.10f, 2, 3, 2.0f, {0, 2}, {2, 3}},      // Podillia: black leading, full sleeves
    {{10, 12, 10, 6}, 0.02f, 2, 1, 2.0f, {2, 0}, {3, 2}},    // Hutsul: warm, close, many-coloured geometry
    {{11, 9, 12, 1}, 0.10f, 2, 3, 2.0f, {0, 2}, {2, 3}},     // Pokuttia
    {{12, 13, 2, 7}, 0.40f, 2, 3, 1.9f, {1, 2}, {3, 2}},     // Bukovyna
    {{5, 6, 5, 4}, 0.20f, 0, 1, 2.0f, {3, 0}, {0, 0}},       // Lemko: small and bright
    {{12, 6, 1, 9}, 0.05f, 1, 1, 2.1f, {0, 3}, {0, 1}},      // Boyko: narrow bands
    {{10, 6, 5, 12}, 0.10f, 1, 1, 2.1f, {0, 2}, {1, 0}},     // Zakarpattia
    {{1, 7, 1, 0}, 0.55f, 1, 1, 2.2f, {1, 0}, {1, 2}},       // Central
    {{7, 13, 1, 5}, 0.75f, 1, 3, 2.3f, {1, 3}, {1, 2}},      // Southern: flowers
    {{1, 4, 8, 6}, 0.50f, 1, 1, 2.2f, {1, 0}, {2, 1}},       // Eastern
};

// ---- a motif: thread numbers 0 (bare) .. 3 ----
struct Motif {
    int w = 0, h = 0;
    std::vector<std::uint8_t> t;
    Motif() = default;
    Motif(int w_, int h_) : w(w_), h(h_), t(static_cast<std::size_t>(w_ * h_), 0) {}
    std::uint8_t at(int x, int y) const { return x < 0 || y < 0 || x >= w || y >= h ? 0 : t[static_cast<std::size_t>(y * w + x)]; }
    void set(int x, int y, int v) { if (x >= 0 && y >= 0 && x < w && y < h) t[static_cast<std::size_t>(y * w + x)] = static_cast<std::uint8_t>(v); }
};
template <class F> Motif about(int R, const F& f) {      // by rule about the middle
    Motif m(2 * R + 1, 2 * R + 1);
    for (int y = -R; y <= R; ++y) for (int x = -R; x <= R; ++x) m.set(x + R, y + R, f(x, y));
    return m;
}

// ---- 24 geometric motifs ----
constexpr int kGeo = 24;
Motif geometric(int k, int R) {
    const int L = std::max(R / 2, 2);
    return about(R, [&](int x, int y) -> int {
        const int ax = std::abs(x), ay = std::abs(y), u = std::max(ax, ay), v = std::min(ax, ay), d = ax + ay, turn = (x >= 0) == (y >= 0) ? 1 : 0;
        const bool star = u - v <= L && v <= L;                        // the eight-pointed star: eight equal lozenges
        const int point = ax >= ay ? 1 : 2;
        switch (k % kGeo) {
            case 0: return star && !(v == 0 && u > 1) && u != v ? (u > L ? 1 : 2) : u + v == 0 ? 3 : 0;
            case 1: return star && (u - v >= L - 1 || v >= L - 1 || v == 0 || u == v) ? 1 : d <= 1 ? 2 : 0;
            case 2: return d > R ? 0 : (R - d) % 4 == 0 ? 1 : (R - d) % 4 == 2 ? 2 : d <= 1 ? 3 : 0;
            case 3: { const int s = (ax + 1) / 2 * 2 + (ay + 1) / 2 * 2; return s == R / 2 * 2 ? 1 : s == R / 2 * 2 - 4 ? 2 : s <= 2 ? 1 : 0; }
            case 4: return d > R ? 0 : d >= R - 1 ? 1 : d <= R / 3 ? 2 : (ax == 0 || ay == 0) ? 1 : 0;
            case 5: return v <= 1 && u <= R ? (u > R - 3 ? 2 : 1) : u == v && u <= R / 2 ? 3 : 0;
            case 6: return (v == 0 && u <= R - 3) || std::abs(u - (R - 2)) + v <= 2 ? (d <= 2 ? 2 : 1) : d == R / 2 ? 3 : 0;
            case 7: return u <= R && std::abs(ax - ay) <= 1 ? (u > R - 3 ? 2 : 1) : d <= R / 3 ? 3 : 0;
            case 8: return d == R - 2 || d == R - 3 ? 1 : (u > R - 3 && v > 0 && v <= 3 && (u == R || v == 3)) ? 2 : d <= R / 3 ? ((x + y) & 1 ? 1 : 2) : 0;
            case 9: return u == R * 3 / 4 || u == R * 3 / 4 - 1 ? 1 : u == R / 2 - 1 ? 2 : d <= 2 ? 3 : (u == v && u < R * 3 / 4) ? 2 : 0;
            case 10: return d > R ? 0 : d >= R - 1 ? 1 : (((ax / 2) + (ay / 2)) & 1) ? 2 : 0;
            case 11: { const int c = R * 3 / 5, p = std::abs(u - c) + v; return p <= R - c ? (p >= R - c - 1 ? 1 : 2) : d <= 2 ? 3 : 0; }
            case 12: { const int c = R * 3 / 5, p = std::abs(u - c) + v, q = std::abs(ax - c * 3 / 4) + std::abs(ay - c * 3 / 4); return p <= R - c ? 1 : q <= R - c - 1 ? 2 : d <= 1 ? 3 : 0; }
            case 13: { const int rx = x >= 0 && y > 0 ? y : x < 0 && y >= 0 ? -x : x <= 0 ? -y : x, ry = x >= 0 && y > 0 ? x : x < 0 && y >= 0 ? y : x <= 0 ? -x : -y;      // turned by quarters: a whirl
                return rx > 0 && rx <= R && ry >= 0 && ry <= rx && rx + ry <= R + R / 3 ? (ry < rx / 2 ? 1 : 2) : d == 0 ? 3 : 0; }
            case 14: return ay >= ax && ay <= R && d <= R + R / 2 ? (ay >= R - 1 ? 1 : 1 + turn) : ax > ay && ax <= R * 2 / 3 && (ax - ay) % 2 == 0 ? 2 : 0;
            case 15: return d <= R - 2 ? (d >= R - 3 ? 1 : d <= 2 ? 2 : 0) : d == R && (u & 1) ? 1 : 0;
            case 16: return (ax == 0 && ay <= R) || (std::abs(ax - ay) <= 0 && u <= R / 2) ? 1 : ay == 0 && ax <= R / 3 ? 2 : (ay > 1 && ax == (R - ay) / 2 + 1 && (ay % 3) == 0) || (ax > 0 && ax <= R / 2 && ay == R - ax - 1) ? 2 : 0;
            case 17: return (v == 0 && u <= R) || (v == u - R / 2 && u > R / 2 && u <= R - 1) || (v == u - R * 3 / 4 + 1 && u <= R) ? point : d <= 2 ? 3 : 0;
            case 18: return u <= R && d <= R * 3 / 2 && (u >= R - 1 || d >= R * 3 / 2 - 1) ? 1 : star && u <= R - 3 ? 2 : 0;
            case 19: return u <= R && d <= R * 4 / 3 && (u >= R - 1 || d >= R * 4 / 3 - 1) ? 1 : d <= R / 2 ? (d % 2 ? 2 : 3) : (v == 0 && u < R - 2) ? 1 : 0;
            case 20: { if (u > R) return 0; const int ring = R - u; return (ring % 4 < 2 && !(ay == u && x > 0 && y < 0)) ? (ring % 8 < 4 ? 1 : 2) : 0; }
            case 21: { const int c = R / 2, p = std::abs(ax - c) + std::abs(ay), q = std::abs(ay - c) + std::abs(ax); return std::min(p, q) == c - 1 ? 1 : std::min(p, q) <= 1 ? 2 : d == R ? 1 : 0; }
            case 22: return d == R || d == R - 1 ? 1 : (ax <= 1 && ay > R && ay <= R) || (std::abs(d - R - 2) == 0 && v <= 2 && v > 0) ? 2 : d <= R / 2 ? ((d & 1) ? 1 : 0) : 0;
            default: return d > R ? 0 : d >= R - 1 ? 1 : (u - v <= (R - 3) / 2 && v <= (R - 3) / 2) ? 2 : 0;
        }
    });
}

// ---- 12 geometric borders: period by height ----
constexpr int kGeoEdge = 12;
Motif geoEdge(int k) {
    static const int period[kGeoEdge] = {8, 10, 8, 6, 4, 4, 8, 6, 6, 12, 8, 10}, high[kGeoEdge] = {5, 7, 5, 4, 3, 4, 7, 5, 5, 6, 5, 7};
    k %= kGeoEdge;
    Motif m(period[k], high[k]);
    for (int y = 0; y < m.h; ++y) for (int x = 0; x < m.w; ++x) {
        const int P = m.w, H = m.h, tri = std::abs(x - P / 2), cy = std::abs(y - H / 2), cx = std::abs(x - P / 2);
        int v = 0;
        switch (k) {
            case 0: v = y == tri || y == tri + 1 ? 1 : 0; break;                                   // zigzag
            case 1: v = y == tri ? 1 : y == tri + 2 ? 2 : 0; break;                                // doubled
            case 2: v = (y == 0 && x < 6) || (x == 5 && y < 4) || (y == 3 && x > 1 && x < 6) || (x == 2 && y > 1 && y < 4) || y == 4 ? 1 : 0; break;      // meander
            case 3: v = y >= H - 1 - (x % P) / 2 - (x > P / 2 ? 0 : 0) && y >= std::abs(x - 3) ? 1 : 0; break;      // teeth
            case 4: v = y == 1 && x < 2 ? 1 : (x == 2 && y != 1) ? 2 : 0; break;                   // beads
            case 5: v = ((x / 2) + (y / 2)) & 1 ? 1 : 2 * (y == 0 || y == H - 1); break;           // checks
            case 6: v = cx + cy == 3 ? 1 : cx + cy <= 1 ? 2 : (y == H / 2 && x == 0) ? 2 : 0; break;      // linked lozenges
            case 7: v = (cx == 0 && cy <= 2) || (cy == 0 && cx <= 2) ? 1 : (x == 0 && cy == 0) ? 2 : 0; break;      // crosses
            case 8: v = std::abs(cx - cy) == 0 && cx <= 2 ? 1 : (x == 0 && cy == 0) ? 2 : 0; break;      // saltires
            case 9: v = y == std::min(x, P - 1 - x) || (x > 3 && x < 8 && y == 1) ? 1 : y == H - 1 ? 2 : 0; break;      // stepped wave
            case 10: v = cy == std::abs(x - 3) && x < 4 ? 1 : cy == std::abs(x - 7) && x >= 4 && x < 8 ? 2 : 0; break;      // arrows
            default: v = cx + cy == 3 || (std::min(x, P - x) + cy) == 3 ? 1 : cx + cy == 0 ? 2 : 0; break;      // interlaced
        }
        m.set(x, y, v);
    }
    return m;
}

// ---- drawn motifs: '.' cloth, '1' '2' '3' threads ----
Motif drawn(const char* const* rows, int n, bool mirrorX, bool mirrorY) {
    int w = 0;
    while (rows[0][w]) ++w;
    Motif m(mirrorX ? 2 * w - 1 : w, mirrorY ? 2 * n - 1 : n);
    for (int y = 0; y < n; ++y) for (int x = 0; x < w; ++x) {
        const int v = rows[y][x] >= '1' && rows[y][x] <= '3' ? rows[y][x] - '0' : 0;
        m.set(x, y, v);
        if (mirrorX) m.set(m.w - 1 - x, y, v);
        if (mirrorY) m.set(x, m.h - 1 - y, v);
        if (mirrorX && mirrorY) m.set(m.w - 1 - x, m.h - 1 - y, v);
    }
    return m;
}
#define ART(name, ...) const char* const name[] = {__VA_ARGS__};
// 16 flowers: the left half, the last column its middle
ART(kRose, "......111", "....11111", "...112221", "..1122112", ".11221122", ".11212211", ".11212233", "..1122123", "...112211", "22..11111", "222...11.", ".2222...2", "..2222..2", "....22222", "........2")
ART(kPoppy, ".....1111", "...111111", "..1111111", ".11111113", ".11111133", "..1111333", "...111133", "....11111", ".......22", "..22....2", ".2222...2", "..22222.2", "....22222", "........2")
ART(kCornflower, "......1..", "..1..11.1", "..11.1111", "...111111", ".1.111111", ".11111133", "..1111133", "....11111", "......222", "......222", "..2....22", "..22....2", "...2222.2", ".......22")
ART(kPeriwinkle, "....111", "...1111", "11.1111", "1111.11", "1111113", ".111133", "...1111", "...1111", ".22.111", ".222..2", "..222.2", "....222")
ART(kTulip, "...1....1", "...11..11", "...111.11", "...111111", "...113111", "...113311", "....13331", ".....1111", "........2", ".22.....2", ".222....2", "..222...2", "...222..2", "....222.2", "......222")
ART(kBell, ".....11", "....111", "...1111", "...1131", "..11131", "..11111", ".111111", ".1.11.1", "......2", "2.....2", "22....2", ".222..2", "...2222")
ART(kDaisy, "......33", "..11..11", ".1111.11", ".1111.11", "..11111.", "....1122", "3111.222", "3111.223", "........", "....3...")
ART(kGuelder, "....11...", "...1111..", "...1111.1", "11..11.11", "1111..111", "1111.2.11", ".11..22..", "....2.2..", "..22..222", ".2222...2", "..222...2", "......222")
ART(kSunflower, ".....1.1", "..1..111", "..11.111", "...11133", ".1111333", "..113323", "11133232", "..113323", ".1111333", "...11133", "..11.111", "..1..1.1", ".......2", "...22222")
ART(kMallow, ".....1111", "...111.11", "..11..111", "..1..1111", ".11.11113", ".1.111133", ".11111333", "..1111333", "...111111", ".22..1111", "2222....2", ".2222...2", "...222222")
ART(kBud, "......1", ".....11", "....111", "....131", "...1131", "...1111", "2..1111", "22..111", ".22.222", "..22.22", "...2222", "......2")
ART(kLily, "....1...1", "...11..11", "..111..11", "..111.111", "..1111111", "...113113", "....11133", "......222", "..2.....2", "..22....2", "...222..2", ".....2222")
ART(kClover, ".....11", "....111", "....111", ".11..11", "1111..2", "1111.22", ".1122.2", "......2", "...3..2", "..33..2", "...3222")
ART(kAster, "..1...1", "..11..1", "...11.1", "1...111", "11..133", ".111333", "...1333", "111.133", "....11.", "...11..", "..1....", "......2", "....222")
ART(kCarnation, "..1.1.1", "..11111", ".111111", ".1.1111", "...1111", "....111", ".....22", "..2...2", "..22..2", "...22.2", "....222", "......2")
ART(kThistle, ".....1.", "...1.11", "....111", "..1.111", "...1113", ".....33", "....222", "2..2222", "22..222", ".22...2", "..22222", "......2")
struct Art { const char* const* rows; int n; };
#define A(x) {x, static_cast<int>(sizeof x / sizeof x[0])}
const Art kFlowers[] = {A(kRose), A(kPoppy), A(kCornflower), A(kPeriwinkle), A(kTulip), A(kBell), A(kDaisy), A(kGuelder), A(kSunflower), A(kMallow), A(kBud), A(kLily), A(kClover), A(kAster), A(kCarnation), A(kThistle)};
constexpr int kFlower = 16;
Motif floral(int k) { const Art& a = kFlowers[k % kFlower]; return drawn(a.rows, a.n, true, false); }

// 12 botanical borders: one length of a running branch, repeated
ART(kVine, "......11....", ".....1111...", "......11....", "......2.....", "22...2......", ".22222....22", ".....22..22.", "......2222..", "...11.......", "..1111......", "...11.......")
ART(kHop, "..11........", ".1111.......", "..112.......", ".....2....2.", "......2..2..", ".......22...", "......2..2..", "....22....2.", "..22.....11.", ".11.....1111", "..........11")
ART(kBarvinok, "...1......", "..111.....", ".11311....", "..111..22.", "...1..2222", "......222.", "2222222222", ".222......", "2222......", ".22.......")
ART(kGrape, "....22....", "...2222...", "....222...", "2222222222", "....2.....", "...1.1....", "..1.1.1...", "...1.1....", "....1.....")
ART(kOak, ".....2....", "..2.222...", "..22222.2.", "...222222.", ".22222222.", "....2.....", "1111111111", "....2..33.", ".....2.33.")
ART(kBuds, "..1.........", ".111........", ".111........", "..2.........", "..2.....2...", "222222222222", "........2...", "..2.....2...", "...2...111..", ".......111..", "........1...")
ART(kRowan, "....2.......", "...22.11....", "..22.1111...", "..2...11....", "222222222222", "......2...2.", "....11.2.22.", "...1111..22.", "....11......")
ART(kFern, "2......2", ".2....2.", "..2..2..", "2..22..2", ".2.22.2.", "..2222..", "11122111", "..2222..", ".2.22.2.", "2..22..2")
ART(kRunningRose, "...111......", "..11311.....", "..13331.....", "..11311.....", "...111...2..", "....2...222.", "....22.22.2.", "......222...", ".....2.2....", "....22......")
ART(kWheat, "....1.....", "..1.1.1...", "...111....", "..1.1.1...", "...111....", "....2.....", "2222222222", "....3.....", "...333....")
ART(kCherry, "......2.....", ".....2.22...", "....2.222...", "...2...2....", "..2.....2...", ".11.....11..", "1111...1111.", ".11.....11..")
ART(kIvy, "..2.2.....", ".22222....", "..222.....", "...2......", "....2.....", ".....2....", "......2...", ".....222..", "....22222.", ".....2.2..")
const Art kBranches[] = {A(kVine), A(kHop), A(kBarvinok), A(kGrape), A(kOak), A(kBuds), A(kRowan), A(kFern), A(kRunningRose), A(kWheat), A(kCherry), A(kIvy)};
constexpr int kBranch = 12;
Motif botanicalEdge(int k) { const Art& a = kBranches[k % kBranch]; return drawn(a.rows, a.n, false, false); }

// 12 small supporting motifs: a quarter, the last row and column the middle
ART(kS0, "..1", ".12", "123")
ART(kS1, "..1", "..1", "112")
ART(kS2, "1..", ".1.", "..2")
ART(kS3, ".11", "1..", "1.3")
ART(kS4, "...1", "..11", ".1..", "11.2")
ART(kS5, "22..", "22..", "..1.", "...1")
ART(kS6, "..11", "..11", "11..", "11.3")
ART(kS7, "...2", ".1.2", "..12", "2223")
ART(kS8, ".1", "12")
ART(kS9, "1.1", ".2.", "1.3")
ART(kS10, "...1", "...1", "....", "11.2")
ART(kS11, ".11.", "1221", "12..", ".1.3")
const Art kSmalls[] = {A(kS0), A(kS1), A(kS2), A(kS3), A(kS4), A(kS5), A(kS6), A(kS7), A(kS8), A(kS9), A(kS10), A(kS11)};
constexpr int kSmall = 12;
Motif small(int k) { const Art& a = kSmalls[k % kSmall]; return drawn(a.rows, a.n, true, true); }
#undef A
#undef ART

void stamp(Motif& to, const Motif& m, int x0, int y0) {
    for (int y = 0; y < m.h; ++y) for (int x = 0; x < m.w; ++x) if (m.at(x, y)) to.set(x0 + x, y0 + y, m.at(x, y));
}

// ---- 12 central compositions: a heart, its frame, and what attends it at the corners ----
constexpr int kCentral = 12;
Motif central(int k, int R, bool flowers) {
    static const int heart[kCentral] = {0, 2, 9, 11, 18, 19, 5, 12, 23, 8, 1, 14}, frame[kCentral] = {0, 1, 2, 0, 3, 1, 2, 3, 0, 1, 2, 3}, corner[kCentral] = {0, 8, 3, 6, 11, 0, 4, 9, 7, 2, 5, 1};
    k %= kCentral;
    Motif m(2 * R + 1, 2 * R + 1);
    const int in = R * 2 / 3;
    if (flowers) { const Motif f = floral(k); stamp(m, f, R - f.w / 2, R - f.h / 2); }
    else stamp(m, geometric(heart[k], in), R - in, R - in);
    if (frame[k] && !flowers) {
        for (int y = -R; y <= R; ++y) for (int x = -R; x <= R; ++x) {
            const int ax = std::abs(x), ay = std::abs(y), d = ax + ay;
            const bool on = frame[k] == 1 ? d == R : frame[k] == 2 ? d == R && (ax % 2 == 0) : std::max(ax, ay) == R && std::min(ax, ay) < R - 3;
            if (on) m.set(x + R, y + R, 2);
        }
    }
    const Motif c = small(corner[k]);
    for (const int sx : {0, 2 * R + 1 - c.w}) for (const int sy : {0, 2 * R + 1 - c.h}) stamp(m, c, sx, sy);
    return m;
}

// ---- the sheet ----
struct Sheet {
    const Design& d;
    std::uint8_t* px;
    // stitch: 1 cross, 2 laid upright, 3 laid level, 4 and 5 laid on the slant
    void put(int x, int y, int thread, int stitch) {
        if (x < 0 || y < 0 || x >= kOrnW || y >= kOrnH || thread < 1) return;
        std::uint8_t* p = px + (y * kOrnW + x) * 4;
        const mc::Vec3 c = d.thread[thread - 1];
        const std::uint32_t h = static_cast<std::uint32_t>(x * 7919 + y * 104729) ^ static_cast<std::uint32_t>(d.seed);
        const float v = 0.93f + 0.14f * static_cast<float>((h * 2654435761u) >> 24) / 255.0f;      // (skeins differ a little)
        const auto b = [&](float f) { return static_cast<std::uint8_t>(std::clamp(std::sqrt(f * v) * 255.0f, 0.0f, 255.0f)); };
        p[0] = b(c.x), p[1] = b(c.y), p[2] = b(c.z), p[3] = static_cast<std::uint8_t>(stitch);
    }
    int stitchAt(int lx, int ly) const {      // for a place in a motif, from its middle
        if (d.stitch == 1) return 1;
        const bool slant = std::abs(lx) > 1 && std::abs(ly) > 1;
        const int satin = slant ? ((lx > 0) == (ly > 0) ? 5 : 4) : std::abs(lx) > std::abs(ly) ? 3 : 2;
        return d.stitch == 2 ? satin : (std::abs(lx) + std::abs(ly) <= 3 || slant) ? satin : 1;
    }
    void motif(const Motif& m, int x0, int y0, bool filled = true) {
        for (int y = 0; y < m.h; ++y) for (int x = 0; x < m.w; ++x) if (m.at(x, y)) put(x0 + x, y0 + y, m.at(x, y), filled ? stitchAt(x - m.w / 2, y - m.h / 2) : 1);
    }
    void line(int x0, int x1, int y, int thread) { for (int x = x0; x < x1; ++x) put(x, y, thread, d.stitch == 1 ? 1 : 3); }
    // a level band W stitches round (one repeat), its rows from y0: borders and motifs; returns how high it came out
    int band(int y0, int W, const Motif& edge, const Motif* a, const Motif* b, int cellsAt) {
        int y = y0;
        const auto border = [&](bool flipped) {
            for (int j = 0; j < edge.h; ++j) for (int x = 0; x < W; ++x) if (const int t = edge.at(x % edge.w, flipped ? edge.h - 1 - j : j)) put(cellsAt + x, y + j, t, 1);
            y += edge.h + 1;
        };
        border(false);
        if (a) {
            const int high = std::max(a->h, b ? b->h : 0), slot = W / 2;
            motif(*a, cellsAt + (slot - a->w) / 2, y + (high - a->h) / 2);
            if (b) motif(*b, cellsAt + slot + (slot - b->w) / 2, y + (high - b->h) / 2);
            y += high + 1;
            border(true);
        }
        return y - y0;
    }
};

int lcm(int a, int b) { int x = a, y = b; while (y) { const int t = x % y; x = y, y = t; } return a / x * b; }
int period(int need, int unit) { const int p = (need + unit - 1) / unit * unit; return p; }

}  // namespace

int motifCount(int family) { static const int n[6] = {kGeo, kGeoEdge, kFlower, kBranch, kCentral, kSmall}; return family >= 0 && family < 6 ? n[family] : 0; }

Design designOf(std::uint64_t seed, int wearer, int region) {
    mc::Rng dice(seed ^ 0x7679736879766b61ull, 33);
    Design d;
    d.seed = seed, d.wearer = wearer;
    d.region = region >= 0 ? region % kOrnRegions : static_cast<int>(dice.below(kOrnRegions));
    const Region& r = kRegions[d.region];
    d.palette = r.colours[dice.below(4)];
    d.density = std::clamp(r.density + (dice.range(0.0f, 1.0f) < 0.25f ? 1 : 0) - (dice.range(0.0f, 1.0f) < 0.25f ? 1 : 0), 0, 2);
    d.cell = 0.001f * r.mm * dice.range(0.94f, 1.08f) * (wearer == kForChild ? 0.86f : 1.0f);
    d.stitch = dice.range(0.0f, 1.0f) < 0.3f ? 1 : r.stitch;
    const bool flowers = dice.range(0.0f, 1.0f) < r.floral;
    d.chest = r.chest[dice.below(2)], d.sleeve = r.sleeve[dice.below(2)];
    if (wearer == kForMan) d.sleeve = 0;                                         // a man's work is on the breast, the collar and the cuffs
    if (wearer == kForWoman && d.sleeve == 0 && d.density > 0) d.sleeve = 1;     // a woman's above all on the sleeves
    if (wearer == kForChild) d.density = std::min(d.density, 1);
    d.main = flowers ? kGeo + static_cast<int>(dice.below(kFlower)) : static_cast<int>(dice.below(kGeo));
    d.second = static_cast<int>(dice.below(kGeo));
    d.edge = flowers && dice.range(0.0f, 1.0f) < 0.6f ? kGeoEdge + static_cast<int>(dice.below(kBranch)) : static_cast<int>(dice.below(kGeoEdge));
    d.small = static_cast<int>(dice.below(kSmall));
    const Palette& p = kPalettes[d.palette];
    d.thread[0] = p.a, d.thread[1] = p.b, d.thread[2] = p.c;
    return d;
}

void paletteThreads(Design& d) { const Palette& p = kPalettes[d.palette]; d.thread[0] = p.a, d.thread[1] = p.b, d.thread[2] = p.c; }

void paintDesign(const Design& d, std::uint8_t* rgba) {
    std::fill(rgba, rgba + static_cast<std::size_t>(kOrnW) * kOrnH * 4, std::uint8_t{0});
    Sheet s{d, rgba};
    const bool flowers = d.main >= kGeo, branches = d.edge >= kGeoEdge;
    const int R = d.density == 0 ? 7 : d.density == 1 ? 9 : 11;
    const Motif main_ = flowers ? floral(d.main - kGeo) : geometric(d.main, R);
    const Motif other = geometric(d.second, std::max(R * 2 / 3, 5));
    const Motif little = small(d.small);
    const Motif narrow = geoEdge(branches ? d.edge - kGeoEdge : d.edge);
    const Motif edge = branches ? botanicalEdge(d.edge - kGeoEdge) : narrow;
    int meta[6][3] = {};

    // ---- the breast: mirrored about the opening ----
    {
        const int mid = kChestWide / 2;
        const int deep = d.wearer == kForChild ? 84 : d.density == 0 ? 96 : 132;
        const auto mirrored = [&](const Motif& m, int off, int y0, bool filled = true) {      // off: stitches out from the opening
            for (int y = 0; y < m.h; ++y) for (int x = 0; x < m.w; ++x) if (const int t = m.at(x, y)) {
                const int st = filled ? s.stitchAt(x - m.w / 2, y - m.h / 2) : 1, mirrorSt = st == 4 ? 5 : st == 5 ? 4 : st;
                s.put(mid + off + x, y0 + y, t, st), s.put(mid - 1 - off - x, y0 + y, t, mirrorSt);
            }
        };
        const auto upright = [&](const Motif& e, int off, int y0, int y1) {      // a border stood on end, out from the opening
            for (int y = y0; y < y1; ++y) for (int i = 0; i < e.h; ++i) if (const int t = e.at((y - y0) % e.w, i)) s.put(mid + off + i, y, t, 1), s.put(mid - 1 - off - i, y, t, 1);
        };
        const auto closing = [&](int y) { const Motif& e = narrow; for (int j = 0; j < e.h; ++j) for (int x = 0; x < 30; ++x) if (const int t = e.at(x % e.w, j)) s.put(mid + x, y + j, t, 1), s.put(mid - 1 - x, y + j, t, 1); };
        if (d.density == 0 && d.chest != 3) {
            upright(narrow, 3, 0, deep - 12), closing(deep - 10);
        } else if (d.chest == 0) {             // two upright bands of work and a closing one
            upright(edge, 3, 0, deep);
            const int off = 3 + edge.h + 2;
            const Motif m = flowers ? main_ : geometric(d.main, std::min(R, (mid - off - narrow.h - 3) / 2));
            for (int y = 2; y + m.h <= deep; y += m.h + 4) {
                mirrored(m, off, y);
                if (y + m.h + 4 + m.h <= deep) mirrored(little, off + (m.w - little.w) / 2, y + m.h + 2 - little.h / 2);
            }
            upright(narrow, off + m.w + 2, 0, deep);
        } else if (d.chest == 1) {             // large figures one below another, halved by the opening
            upright(narrow, 2, 0, deep);
            const int off = 2 + narrow.h + 2;
            const Motif m = central(d.main % kCentral, std::min(R + 3, (mid - off - 2) / 2), flowers);
            for (int y = 3; y + m.h <= deep; y += m.h + 5) mirrored(m, off, y);
            for (int y = 3 + m.h + 2; y + little.h < deep; y += m.h + 5) mirrored(little, off + 3, y - little.h / 2);
        } else if (d.chest == 2) {             // a broad panel: rows of figures to either side
            upright(narrow, 2, 0, deep);
            const Motif m = flowers ? main_ : geometric(d.second, 6);
            const int off = 2 + narrow.h + 2;
            int row = 0;
            for (int y = 2; y + m.h <= deep; y += m.h + 2, ++row) for (int x = off; x + m.w <= mid - 1; x += m.w + 2) mirrored((x - off) / (m.w + 2) % 2 == row % 2 ? m : little, x, y);
            closing(deep + 1);
        } else {                               // small: the opening edged, a figure at each side of the neck
            upright(narrow, 2, 0, 56);
            const Motif m = flowers ? main_ : geometric(d.main, 8);
            mirrored(m, 2 + narrow.h + 2, 4);
            closing(58);
        }
        meta[0][0] = deep;
    }
    // ---- the upper sleeve: a band, and under it sometimes a field ----
    {
        const int unit = edge.w, wide = std::max(main_.w, little.w) + std::max(other.w, little.w) + 8;
        const int W = std::min(period(wide, lcm(unit, 2)), kOrnW);
        const Motif* b = d.density > 0 ? &other : &little;
        int h = 0;
        if (d.sleeve == 0) h = d.density == 0 ? 0 : s.band(kBandAt, W, narrow, nullptr, nullptr, 0);
        else {
            h = s.band(kBandAt, W, edge, &main_, b, 0);
            if (d.sleeve >= 2 && h + little.h + 2 * narrow.h + 4 <= kBandHigh) h += 1 + s.band(kBandAt + h + 1, W, narrow, &little, &little, 0);
        }
        meta[1][0] = W, meta[1][1] = h;
        // the field below: figures set aslant, or upright stripes, or nothing
        int fw = 0, fh = 0;
        if (d.sleeve >= 2) {
            if (d.sleeve == 3) {               // upright stripes down the sleeve
                const Motif e = edge;
                fw = e.h + narrow.h + 14, fh = d.density == 2 ? 132 : 96;
                for (int y = 0; y < fh; ++y) {
                    for (int i = 0; i < e.h; ++i) if (const int t = e.at(y % e.w, i)) s.put(2 + i, kFieldAt + y, t, 1);
                    for (int i = 0; i < narrow.h; ++i) if (const int t = narrow.at(y % narrow.w, i)) s.put(e.h + 9 + i, kFieldAt + y, t, 1);
                }
            } else {                           // scattered in a slant lattice
                const Motif m = d.density == 2 ? other : little;
                const int step = m.w + 9;
                fw = step * 2, fh = std::min((d.density == 2 ? 5 : 4) * (m.h + 6), kFieldHigh);
                for (int row = 0; (row + 1) * (m.h + 6) <= fh; ++row) for (int k = 0; k < 2; ++k) s.motif(m, k * step + (row & 1) * (step / 2), kFieldAt + row * (m.h + 6) + 3, d.density == 2);
                for (int row = 0; (row + 1) * (m.h + 6) <= fh; ++row) if (row & 1) for (int x = 2 * step; x < 2 * step + step / 2 + m.w; ++x) {      // what ran past the repeat comes round
                    for (int y = kFieldAt + row * (m.h + 6); y < kFieldAt + (row + 1) * (m.h + 6); ++y) {
                        std::uint8_t* from = rgba + (y * kOrnW + x) * 4;
                        if (x < kOrnW && from[3]) { std::copy(from, from + 4, rgba + (y * kOrnW + x - fw) * 4), std::fill(from, from + 4, std::uint8_t{0}); }
                    }
                }
            }
        }
        meta[2][0] = fw, meta[2][1] = fh;
    }
    // ---- the cuff and the collar ----
    {
        const Motif e = geoEdge(d.edge % kGeoEdge);
        const int W = e.w;
        int y = 0;
        y += s.band(kCuffAt, W, e, nullptr, nullptr, 0);
        if (d.density > 0) { const Motif e2 = geoEdge(d.second % kGeoEdge); const int W2 = lcm(W, e2.w); s.band(kCuffAt, W2, e, nullptr, nullptr, 0); if (y + e2.h < kCuffHigh) { y += s.band(kCuffAt + y, W2, e2, nullptr, nullptr, 0); } if (d.density == 2 && y + e.h < kCuffHigh) y += s.band(kCuffAt + y, W2, e, nullptr, nullptr, 0); meta[3][0] = W2; }
        else meta[3][0] = W;
        meta[3][1] = y;
        const Motif c = geoEdge((d.edge + 5) % kGeoEdge);
        const Motif collar = c.h <= 7 ? c : geoEdge(0);
        for (int x = 0; x < 160; ++x) for (int j = 0; j < collar.h; ++j) if (const int t = collar.at(x % collar.w, j)) s.put(x, kCollarAt + j, t, 1);
        meta[4][0] = 160, meta[4][1] = collar.h;
    }
    // what is left unworked
    if (!(d.parts & 2)) meta[0][0] = 0;
    if (!(d.parts & 4)) meta[1][1] = 0;
    if (!(d.parts & 8)) meta[2][1] = 0;
    if (!(d.parts & 16)) meta[3][1] = 0;
    if (!(d.parts & 1)) meta[4][1] = 0;
    // ---- the last row says how the rest is laid out ----
    const auto say = [&](int i, int a, int b, int c, int e) {
        std::uint8_t* p = rgba + ((kOrnH - 1) * kOrnW + i) * 4;
        p[0] = static_cast<std::uint8_t>(a), p[1] = static_cast<std::uint8_t>(b), p[2] = static_cast<std::uint8_t>(c), p[3] = static_cast<std::uint8_t>(e);
    };
    say(0, static_cast<int>(std::lround(d.cell * 1.0e5f)), meta[0][0], std::clamp(d.chestDown, 0, 80), 128 + std::clamp(d.bandDown, -40, 80));      // (the stitch in hundredths of a mm)
    for (int i = 1; i <= 4; ++i) say(i, meta[i][0] & 255, meta[i][0] >> 8, meta[i][1], 0);
}

std::vector<std::string> checkDesign(const Design& d, const std::uint8_t* rgba) {
    std::vector<std::string> bad;
    const auto on = [&](int x, int y) { return rgba[(y * kOrnW + x) * 4 + 3] != 0; };
    const auto covered = [&](int x0, int y0, int w, int h) { int n = 0; for (int y = y0; y < y0 + h; ++y) for (int x = x0; x < x0 + w; ++x) n += on(x, y); return w > 0 && h > 0 ? static_cast<float>(n) / static_cast<float>(w * h) : 0.0f; };
    const std::uint8_t* head = rgba + (kOrnH - 1) * kOrnW * 4;
    const int deep = head[1];
    int off = 0, any = 0;
    for (int y = 0; y < kChestHigh; ++y) for (int x = 0; x < kChestWide; ++x) any += on(x, y), off += on(x, y) != on(kChestWide - 1 - x, y);
    if (off) bad.push_back("breast not the same to both sides");
    if (!any && (d.parts & 2)) bad.push_back("nothing on the breast");
    if (covered(0, 0, kChestWide, deep) > 0.62f) bad.push_back("breast too full: the cloth hardly shows");
    for (int y = 0; y < deep; ++y) if (on(kChestWide / 2, y) && y > 0 && d.chest == 1 && d.density > 0) { bad.push_back("work across the opening"); break; }
    const int bw = head[4] | head[5] << 8, bh = head[6], fw = head[8] | head[9] << 8, fh = head[10], cw = head[12] | head[13] << 8, ch = head[14];
    if (bh > kBandHigh || fh > kFieldHigh || ch > kCuffHigh) bad.push_back("a part is higher than its place");
    if (bw > kOrnW || fw > kOrnW || cw > kOrnW) bad.push_back("a repeat is wider than the sheet");
    for (int y = kFieldAt; y < kFieldAt + kFieldHigh && fw > 0; ++y) for (int x = fw; x < kOrnW; ++x) if (on(x, y)) { bad.push_back("field runs past its repeat"); y = kOrnH; break; }
    if ((cw <= 0 || ch <= 0) && (d.parts & 16)) bad.push_back("no cuff");
    return bad;
}

const char* paletteName(int k) { return kPalettes[k].name; }
const char* stitchName(int k) { static const char* const n[4] = {"", "cross", "satin", "cross and satin"}; return n[k]; }
const char* chestName(int k) { static const char* const n[4] = {"two upright bands", "large figures", "broad panel", "edged opening"}; return n[k]; }
const char* sleeveName(int k) { static const char* const n[4] = {"plain", "band", "band and figures", "band and stripes"}; return n[k]; }
std::string motifName(int k) {
    static const char* const f[kFlower] = {"rose", "poppy", "cornflower", "periwinkle", "tulip", "bell", "daisy", "guelder rose", "sunflower", "mallow", "bud", "lily", "clover", "aster", "carnation", "thistle"};
    return k < kGeo ? "geometric " + std::to_string(k + 1) : f[(k - kGeo) % kFlower];
}
std::string edgeName(int k) {
    static const char* const g[kGeoEdge] = {"zigzag", "double zigzag", "meander", "teeth", "beads", "checks", "linked rhombs", "crosses", "saltires", "stepped wave", "arrows", "interlace"};
    static const char* const b[kBranch] = {"vine", "hop", "periwinkle", "grape", "oak", "buds", "rowan", "fern", "roses", "wheat", "cherry", "ivy"};
    return k < kGeoEdge ? g[k] : b[(k - kGeoEdge) % kBranch];
}

std::string written(const Design& d) {
    char b[900];
    int n = std::snprintf(b, sizeof b, "embroidery 2\n# %s shirt, %s (inspired, not a documented pattern), %s, %s stitch, breast %s, sleeve %s, %s, %s border\n",
                          d.wearer == kForMan ? "man's" : d.wearer == kForWoman ? "woman's" : "child's", kRegionName[d.region], paletteName(d.palette), stitchName(d.stitch), chestName(d.chest), sleeveName(d.sleeve), motifName(d.main).c_str(), edgeName(d.edge).c_str());
    n += std::snprintf(b + n, sizeof b - static_cast<std::size_t>(n), "seed %llu\nwearer %d\nregion %d\npalette %d\ndensity %d\nmm %.5f\nstitch %d\nchest %d\nsleeve %d\nmain %d\nsecond %d\nedge %d\nsmall %d\nparts %d\nchestdown %d\nbanddown %d\n",
                       static_cast<unsigned long long>(d.seed), d.wearer, d.region, d.palette, d.density, 1000.0 * d.cell, d.stitch, d.chest, d.sleeve, d.main, d.second, d.edge, d.small, d.parts, d.chestDown, d.bandDown);
    for (int k = 0; k < 3; ++k) n += std::snprintf(b + n, sizeof b - static_cast<std::size_t>(n), "thread%d %.5f %.5f %.5f\n", k + 1, d.thread[k].x, d.thread[k].y, d.thread[k].z);
    return b;
}

bool readDesign(const std::string& text, Design& d) {
    std::istringstream in(text);
    std::string key, line;
    if (!std::getline(in, line) || line.rfind("embroidery 2", 0) != 0) return false;
    Design r = designOf(1, kForWoman, 0);
    int found = 0;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        if (!(l >> key) || key[0] == '#') continue;
        const auto whole = [&](int& v, int lo, int hi) { int x = 0; if (l >> x) v = std::clamp(x, lo, hi), ++found; };
        if (key == "seed") { unsigned long long x = 0; if (l >> x) r.seed = x, ++found; }
        else if (key == "wearer") whole(r.wearer, 0, 2);
        else if (key == "region") whole(r.region, 0, kOrnRegions - 1);
        else if (key == "palette") whole(r.palette, 0, kPalettesCount - 1);
        else if (key == "density") whole(r.density, 0, 2);
        else if (key == "mm") { float x = 0; if (l >> x) r.cell = 0.001f * std::clamp(x, 1.4f, 2.5f), ++found; }
        else if (key == "stitch") whole(r.stitch, 1, 3);
        else if (key == "chest") whole(r.chest, 0, 3);
        else if (key == "sleeve") whole(r.sleeve, 0, 3);
        else if (key == "main") whole(r.main, 0, kGeo + kFlower - 1);
        else if (key == "second") whole(r.second, 0, kGeo - 1);
        else if (key == "edge") whole(r.edge, 0, kGeoEdge + kBranch - 1);
        else if (key == "small") whole(r.small, 0, kSmall - 1);
        else if (key == "parts") whole(r.parts, 0, 31);
        else if (key == "chestdown") whole(r.chestDown, 0, 80);
        else if (key == "banddown") whole(r.bandDown, -40, 80);
        else if (key.size() == 7 && key.compare(0, 6, "thread") == 0 && key[6] >= '1' && key[6] <= '3') {
            mc::Vec3 c;
            if (l >> c.x >> c.y >> c.z) r.thread[key[6] - '1'] = {std::clamp(c.x, 0.0f, 0.85f), std::clamp(c.y, 0.0f, 0.85f), std::clamp(c.z, 0.0f, 0.85f)}, ++found;
        }
    }
    if (found < 14) return false;
    d = r;
    return true;
}

const char* const kMapName[kMaps] = {"colour", "mask", "height", "normal", "rough", "stitch"};

std::vector<std::uint8_t> mapOf(const std::uint8_t* squares, int width, int height, int map, int scale) {
    const int W = width * scale, H = height * scale;
    std::vector<float> high(static_cast<std::size_t>(W) * H, 0.0f), cover(high.size(), 0.0f);
    std::vector<mc::Vec3> colour(high.size());
    std::vector<int> kind(high.size(), 0);
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {      // the same threads the shader draws
        const std::size_t i = static_cast<std::size_t>(y) * W + x;
        const std::uint8_t* t = squares + ((y / scale) * width + x / scale) * 4;
        if (!t[3]) continue;
        const float sx = (x + 0.5f) / scale, sy = (y + 0.5f) / scale, fx = sx - std::floor(sx) - 0.5f, fy = sy - std::floor(sy) - 0.5f, soft = 0.7f / scale;
        const auto step_ = [soft](float edge, float v) { return std::clamp((v - edge + soft) / (2.0f * soft), 0.0f, 1.0f); };
        float m, h, twist;
        if (t[3] == 1) {
            const float a = std::fabs(fx - fy) * 0.7071f, b = std::fabs(fx + fy) * 0.7071f, on = 1.0f - step_(0.17f, a), over = 1.0f - step_(0.17f, b);
            m = std::max(on, over), h = std::max(on * (0.35f + 0.35f * std::max(1.0f - a * a / 0.036f, 0.0f)), over * (0.55f + 0.45f * std::max(1.0f - b * b / 0.036f, 0.0f)));
            twist = over > 0.5f ? fx - fy : fx + fy;
            if (over < 0.5f) m *= 0.86f;
        } else {
            const int k = t[3];
            const float across = k == 2 ? sx : k == 3 ? sy : (k == 4 ? sx + sy : sx - sy) * 0.7071f, along = k == 2 ? sy : k == 3 ? sx : (k == 4 ? sx - sy : sx + sy) * 0.7071f;
            const float v = across * 2.4f, a = std::fabs(v - std::floor(v) - 0.5f);
            m = 1.0f - step_(0.45f, a), h = std::max(1.0f - a * a * 4.0f, 0.0f), twist = along + across * 0.6f;
        }
        const float light = 0.86f + 0.16f * std::sin(twist * 17.0f) + 0.22f * h;
        colour[i] = {t[0] / 255.0f * t[0] / 255.0f * light, t[1] / 255.0f * t[1] / 255.0f * light, t[2] / 255.0f * t[2] / 255.0f * light};
        high[i] = h * m, cover[i] = m, kind[i] = t[3];
    }
    std::vector<std::uint8_t> out(high.size() * 3);
    const auto byte = [](float v) { return static_cast<std::uint8_t>(std::clamp(v * 255.0f + 0.5f, 0.0f, 255.0f)); };
    for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
        const std::size_t i = static_cast<std::size_t>(y) * W + x;
        float r = 0, g = 0, b = 0;
        if (map == 0) {
            const mc::Vec3 linen{0.73f, 0.68f, 0.55f};
            const float m = cover[i], shade = squares[((y / scale) * width + x / scale) * 4 + 3] ? 0.84f : 1.0f;
            const auto mix_ = [&](float l, float c) { return std::pow(l * shade * (1.0f - m) + c * m, 1.0f / 2.2f); };
            r = mix_(linen.x, colour[i].x), g = mix_(linen.y, colour[i].y), b = mix_(linen.z, colour[i].z);
        } else if (map == 1) r = g = b = cover[i];
        else if (map == 2) r = g = b = high[i];
        else if (map == 3) {
            const auto at_ = [&](int xx, int yy) { return high[static_cast<std::size_t>(std::clamp(yy, 0, H - 1)) * W + std::clamp(xx, 0, W - 1)]; };
            const float k = 0.18f * scale, dx = (at_(x + 1, y) - at_(x - 1, y)) * k, dy = (at_(x, y + 1) - at_(x, y - 1)) * k, len = std::sqrt(dx * dx + dy * dy + 1.0f);
            r = 0.5f - 0.5f * dx / len, g = 0.5f - 0.5f * dy / len, b = 0.5f + 0.5f / len;
        } else if (map == 4) r = g = b = 0.92f - (0.92f - 0.26f) * cover[i];      // (as the shader: cloth dull, thread with a little sheen)
        else {
            static const float c[6][3] = {{0.10f, 0.10f, 0.10f}, {0.85f, 0.25f, 0.20f}, {0.25f, 0.75f, 0.30f}, {0.25f, 0.45f, 0.90f}, {0.90f, 0.75f, 0.20f}, {0.70f, 0.30f, 0.80f}};
            const int k = cover[i] > 0.0f ? std::clamp(kind[i], 0, 5) : 0;
            r = c[k][0], g = c[k][1], b = c[k][2];
        }
        out[i * 3] = byte(r), out[i * 3 + 1] = byte(g), out[i * 3 + 2] = byte(b);
    }
    return out;
}

std::vector<std::uint8_t> flatPieces(const std::uint8_t* sheet) {
    std::vector<std::uint8_t> to(static_cast<std::size_t>(kFlatW) * kFlatH * 4, 0);
    const std::uint8_t* head = sheet + (kOrnH - 1) * kOrnW * 4;
    const auto piece = [&](int sx, int sy, int w, int h, int tx, int ty) {
        for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) if (tx + x < kFlatW && ty + y < kFlatH) std::copy_n(sheet + ((sy + y) * kOrnW + sx + x) * 4, 4, to.begin() + ((ty + y) * kFlatW + tx + x) * 4);
    };
    const int deep = std::min<int>(head[1], 150), bw = head[4] | head[5] << 8, bh = head[6], fw = head[8] | head[9] << 8, fh = head[10], qw = head[12] | head[13] << 8, qh = head[14], ch = head[18];
    piece(0, kChestAt, kChestWide, deep, 4, 14);
    for (int x = 0; x < 96 && bw > 0; x += bw) piece(0, kBandAt, std::min(bw, 96 - x), bh, 104 + x, 14);
    for (int x = 0; x < 96 && fw > 0; x += fw) piece(0, kFieldAt, std::min(fw, 96 - x), std::min(fh, 100), 104 + x, 18 + bh);
    for (int x = 0; x < 96 && qw > 0; x += qw) piece(0, kCuffAt, std::min(qw, 96 - x), qh, 104 + x, 146);
    for (int x = 0; x < 196; x += 160) piece(0, kCollarAt, std::min(160, 196 - x), ch, 4 + x, 2);
    return to;
}

std::vector<std::uint8_t> villageOrnaments() {
    constexpr std::size_t kSheet = static_cast<std::size_t>(kOrnW) * kOrnH * 4;
    std::vector<std::uint8_t> all(kSheet * kOrnDesigns);
    std::vector<std::thread> t;
    const unsigned n = std::clamp(std::thread::hardware_concurrency(), 1u, 16u);
    for (unsigned w = 0; w < n; ++w) t.emplace_back([&, w] {
        for (unsigned k = w; k < kOrnDesigns; k += n) {
            const int who = static_cast<int>(k) < kOrnMen ? kForMan : static_cast<int>(k) < kOrnMen + kOrnWomen ? kForWoman : kForChild;
            // (the regions go round, so that a village shows them all)
            paintDesign(designOf(0x6c616e79ull * (k + 1), who, static_cast<int>(k) % kOrnRegions), all.data() + kSheet * k);
        }
    });
    for (std::thread& e : t) e.join();
    return all;
}

}  // namespace lany
