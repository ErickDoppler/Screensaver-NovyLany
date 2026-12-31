// Looks at the shared head without the game: draws it from several sides, in several shapes, and checks its net.   lanyfaces out.png [shade|wire|normal|uv] [identity=weight,...] [expression=weight,...]
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <string>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#include "world/body.hpp"
#include "world/face.hpp"
#include "world/neck.hpp"
#include "world/ornament.hpp"

using namespace mc;
using namespace lany;
// ---- the neck, measured with the game's own code (docs/NECK.md) ----
namespace {
struct NeckMesh { HeadShape h; NeckMesh() { h.make(); } };
void necked(const HeadShape& h, const Face& face, const NeckProfile& n, std::vector<Vec3>& at, bool shapes) {
    shapeOf(h, face.shape, face.uneven, at);
    if (!shapes) return;
    const auto much = neckShapes(n);
    for (std::size_t t = 0; t < much.size() && t < h.neck.size(); ++t) for (std::size_t k = 0; k < at.size(); ++k) at[k] = at[k] + h.neck[t][k] * much[t];
}
// (the narrowest of the levels below the chin is the neck's girth: lower down a cut takes in the shoulders)
// Round the neck, across its forward lean: the hull of where that plane cuts the skin.
float aroundAt(const HeadShape& h, const std::vector<Vec3>& at, float level) {
    std::vector<std::pair<float, float>> p;
    const float lean = 0.36f;      // (about 20 degrees)
    const auto off = [&](Vec3 v) { return v.y - level - lean * (v.z - 0.02f); };
    for (std::size_t i = 0; i + 2 < h.net[0].size(); i += 3)
        for (int e = 0; e < 3; ++e) {
            const Vec3 a = at[h.net[0][i + e]], b = at[h.net[0][i + (e + 1) % 3]];
            const float da = off(a), db = off(b);
            if ((da < 0.0f) == (db < 0.0f)) continue;
            const Vec3 q = a + (b - a) * (da / (da - db));
            if (std::fabs(q.x) < 0.09f) p.push_back({q.x, (q.z - 0.02f) * std::sqrt(1.0f + lean * lean)});
        }
    if (p.size() < 3) return 0.0f;
    std::sort(p.begin(), p.end());
    std::vector<std::pair<float, float>> hull(p.size() * 2);
    std::size_t m = 0;
    const auto turns = [](std::pair<float, float> o, std::pair<float, float> a, std::pair<float, float> b) { return (a.first - o.first) * (b.second - o.second) - (a.second - o.second) * (b.first - o.first); };
    for (std::size_t i = 0; i < p.size(); ++i) { while (m >= 2 && turns(hull[m - 2], hull[m - 1], p[i]) <= 0) --m; hull[m++] = p[i]; }
    for (std::size_t i = p.size() - 1, low = m + 1; i-- > 0;) { while (m >= low && turns(hull[m - 2], hull[m - 1], p[i]) <= 0) --m; hull[m++] = p[i]; }
    float round = 0.0f;
    for (std::size_t i = 0; i + 1 < m; ++i) round += std::hypot(hull[i + 1].first - hull[i].first, hull[i + 1].second - hull[i].second);
    return round;
}
int neckChecks() {
    static NeckMesh mesh;
    const HeadShape& h = mesh.h;
    int failed = 0;
    const auto check = [&](bool ok, const char* what) { if (!ok) ++failed; std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what); };
    // 1: girth, mean of 40 people each, in millimetres at the size the village draws them
    struct Who { const char* name; float years, woman, child, size, want, within; };
    const Who kinds[] = {{"man of 30", 30, 0, 0, 1.013f, 385, 20}, {"woman of 30", 30, 1, 0, 0.979f, 322, 20}, {"child of 8", 8, 0, 1, 0.834f, 270, 25}};
    std::vector<Vec3> at;
    for (const Who& w : kinds) {
        float sum = 0.0f;
        for (int k = 0; k < 40; ++k) {
            const Face face = faceOfSeed(100u + k, w.woman > 0.5f, std::max(w.years - 18.0f, 0.0f) / 62.0f, w.child);
            necked(h, face, neckOf(100u + k, w.years, w.woman, 0.0f), at, true);
            float narrow = 1e9f;
            for (float y = -0.108f; y > -0.150f; y -= 0.006f) narrow = std::min(narrow, aroundAt(h, at, y));
            sum += narrow * w.size * 1000.0f;
        }
        char line[160];
        std::snprintf(line, sizeof line, "%-12s neck %.0f mm round (ANSUR II or child survey: %.0f +- %.0f)", w.name, sum / 40.0f, w.want, w.within);
        check(std::fabs(sum / 40.0f - w.want) <= w.within, line);
    }
    // 2: nothing turned inside out, over 600 people of every age, sex and build
    Rng dice(5, 1);
    int worst = 0, spoiled = 0;
    std::vector<Vec3> plain;
    for (int k = 0; k < 600; ++k) {
        const float years = dice.range(3.0f, 88.0f), woman = k % 2 ? 1.0f : 0.0f, build = dice.range(-1.0f, 1.0f);
        const Face face = faceOfSeed(5000u + k, woman > 0.5f, std::clamp((years - 18.0f) / 62.0f, 0.0f, 1.0f), 1.0f - smoothstep(8.0f, 19.0f, years));
        const NeckProfile n = neckOf(5000u + k, years, woman, build);
        necked(h, face, n, at, true), necked(h, face, n, plain, false);
        int turned = 0;
        for (std::size_t i = 0; i + 2 < h.net[0].size(); i += 3) {
            const std::uint32_t a = h.net[0][i], b = h.net[0][i + 1], c = h.net[0][i + 2];
            if (h.at[a].y < -0.19f || h.at[a].y > -0.07f) continue;
            turned += dot(cross(at[b] - at[a], at[c] - at[a]), cross(plain[b] - plain[a], plain[c] - plain[a])) < 0.0f;
        }
        worst = std::max(worst, turned), spoiled += turned > 0;
    }
    char line[160];
    std::snprintf(line, sizeof line, "600 necks: %d with any triangle turned over, the worst has %d", spoiled, worst);
    check(worst <= 4, line);
    // 3: the same number gives the same neck, and a saved one reads back
    const NeckProfile n = neckOf(77, 41.0f, 1.0f, 0.3f);
    NeckProfile back;
    check(written(neckOf(77, 41.0f, 1.0f, 0.3f)) == written(n) && readNeck(written(n), back) && written(back) == written(n), "same number, same neck; saved and read back unchanged");
    // 4: the head's place and its movements
    float low = 0.0f;
    for (int k = 0; k < 2000; ++k) low = std::max(low, neckDrop(neckOf(k, dice.range(1.0f, 90.0f), dice.unit(), dice.range(-1.0f, 1.0f))));
    std::snprintf(line, sizeof line, "the head is lowered %.0f mm at most (the neck's skin folds beyond about 45)", low * 1000.0f);
    check(low <= 0.040f, line);
    Folk f;
    f.hip = 0.92f, f.neck = 0.538f, f.wide = 0.178f, f.shoulder = 0.447f, f.armLong = 0.29f, f.hipWide = 0.09f, f.legLong = 0.86f;
    Xf o[kTrue];
    Pose p = bindPose(f);
    bonesOf(f, p, o);
    check(length(o[BHead].o - o[BNeck].o) < 1e-5f && length(o[BHead].x - o[BNeck].x) < 1e-5f, "at rest the neck's bone and the head's are one");
    p.turn = 1.0f;
    bonesOf(f, p, o);
    const float turnedNeck = std::acos(std::clamp(o[BNeck].x.x, -1.0f, 1.0f)), turnedHead = std::acos(std::clamp(o[BHead].x.x, -1.0f, 1.0f));
    std::snprintf(line, sizeof line, "a turn of 57 degrees: %.0f of it below the skull joint, %.0f in all", turnedNeck * 57.3f, turnedHead * 57.3f);
    check(std::fabs(turnedHead - 1.0f) < 0.03f && turnedNeck > 0.35f && turnedNeck < 0.55f, line);
    // 5: what it costs
    const auto t0 = std::chrono::steady_clock::now();
    float keep = 0.0f;
    for (int k = 0; k < 100000; ++k) keep += neckShapes(neckOf(k, 30.0f, 0.0f, 0.0f))[0];
    std::printf("      a neck's measures: %.2f microseconds each (%s)\n", std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count() / 100000.0, keep < 1e9f ? "once for a person a frame" : "");
    std::printf("%d failed\n", failed);
    return failed ? 1 : 0;
}
}  // namespace
int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "neck") return neckChecks();      // lanyfaces neck
    if (argc > 2 && std::string(argv[2]) == "embroidery") {      // lanyfaces sheet.png embroidery [N | seed wearer region]: designs laid out flat, and N of them checked
        using namespace lany;
        const bool one = argc > 5;
        const int many = one ? 1 : argc > 3 ? std::atoi(argv[3]) : 2000;
        std::vector<std::uint8_t> sheet(static_cast<std::size_t>(kOrnW) * kOrnH * 4);
        int failed = 0;
        const auto t0 = std::chrono::steady_clock::now();
        for (int k = 0; k < many && !one; ++k) {
            const Design d = designOf(1000 + k, k % 3, k % kOrnRegions);
            paintDesign(d, sheet.data());
            const auto bad = checkDesign(d, sheet.data());
            if (!bad.empty()) { ++failed; if (failed <= 12) std::printf("design %d (%s): %s\n", k, kRegionName[d.region], bad[0].c_str()); }
        }
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        if (!one) std::printf("%d of %d designs failed a check; %.3f ms each, %.1f MB for the village's %d\n", failed, many, ms / many, sheet.size() * kOrnDesigns / 1048576.0, kOrnDesigns);
        // the flat pieces, a region to a column, a woman's shirt: breast, sleeve band and field, cuff
        const int cols = one ? 1 : 7, rows = one ? 1 : 2, S = one ? 6 : 2, cw = 100 + 100, ch = 180;
        const int W = cols * cw * S, H = rows * ch * S;
        std::vector<std::uint8_t> px(static_cast<std::size_t>(W) * H * 3);
        for (std::size_t i = 0; i < px.size(); i += 3) px[i] = 222, px[i + 1] = 214, px[i + 2] = 196;
        for (int c = 0; c < cols * rows; ++c) {
            const Design d = one ? designOf(std::strtoull(argv[3], nullptr, 10), std::atoi(argv[4]), std::atoi(argv[5])) : designOf(77 + c * 13, kForWoman, c);
            paintDesign(d, sheet.data());
            std::printf("%s", written(d).c_str());
            const auto piece = [&](int sx, int sy, int w, int h, int tx, int ty) {
                for (int y = 0; y < h * S; ++y) for (int x = 0; x < w * S; ++x) {
                    const std::uint8_t* t = sheet.data() + ((sy + y / S) * kOrnW + sx + x / S) * 4;
                    const int X = (c % cols) * cw * S + tx * S + x, Y = (c / cols) * ch * S + ty * S + y;
                    if (!t[3] || X >= W || Y >= H) continue;
                    const float fx = (x % S + 0.5f) / S - 0.5f, fy = (y % S + 0.5f) / S - 0.5f;
                    if (S > 2 && t[3] == 1 && std::min(std::fabs(fx - fy), std::fabs(fx + fy)) > 0.24f) continue;
                    for (int k = 0; k < 3; ++k) px[(static_cast<std::size_t>(Y) * W + X) * 3 + k] = static_cast<std::uint8_t>(255.0f * std::pow(std::pow(t[k] / 255.0f, 2.0f), 1.0f / 2.2f));
                }
            };
            const std::uint8_t* head = sheet.data() + (kOrnH - 1) * kOrnW * 4;
            piece(0, 0, 96, std::min<int>(head[1], 140), 2, 4);
            const int bw = std::max(head[4] | head[5] << 8, 1), bh = head[6], fw = head[8] | head[9] << 8, fh = head[10], qw = std::max(head[12] | head[13] << 8, 1);
            for (int x = 0; x < 96; x += bw) piece(0, kBandAt, std::min(bw, 96 - x), bh, 102 + x, 4);
            for (int x = 0; x < 96 && fw > 0; x += fw) piece(0, kFieldAt, std::min(fw, 96 - x), std::min(fh, 90), 102 + x, 8 + bh);
            for (int x = 0; x < 96; x += qw) piece(0, kCuffAt, std::min(qw, 96 - x), head[14], 102 + x, 148);
        }
        stbi_write_png(argv[1], W, H, 3, px.data(), W * 3);
        return failed ? 1 : 0;
    }
    if (argc > 2 && std::string(argv[2]) == "through") {      // which expression alone makes skin pass through skin
        HeadShape h; h.make();
        for (std::size_t t = 0; t < kExpression; ++t) { Expression e{}; e[t] = 1.0f; const MeshReport r = meshReport(h, Face{}, e); if (r.through) std::printf("%s: %d edges through\n", kExpressionName[t], r.through); }
        return 0;
    }
    const auto t0 = std::chrono::steady_clock::now();
    HeadShape h; h.make();
    std::printf("%.2f s; %zu corners; %zu, %zu, %zu triangles\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count(), h.at.size(), h.net[0].size() / 3, h.net[1].size() / 3, h.net[2].size() / 3);
    const std::string mode = argc > 2 ? argv[2] : "shade";
    if (mode == "dump") {      // lanyfaces file dump [N]: a plain young woman's net and named places, then the named places of N women from numbers (metres)
        std::FILE* o = std::fopen(argv[1], "w"); if (!o) return 1;
        const auto marks = [&](const std::vector<Vec3>& at) { for (int m = 0; m < kLandmarks; ++m) { const Vec3 p = at[static_cast<std::size_t>(h.mark[static_cast<std::size_t>(m)])]; std::fprintf(o, "m %d %.6f %.6f %.6f\n", m, p.x, p.y, p.z); } };
        const bool men = argc > 4 && std::string(argv[4]) == "men";
        Face f; f.woman = men ? 0.0f : 1.0f, f.age = 0.25f; settle(f);
        std::vector<Vec3> at; shapeOf(h, f.shape, f.uneven, at);
        std::fprintf(o, "face base\n"); marks(at);
        for (std::size_t k = 0; k < at.size(); ++k) std::fprintf(o, "v %.6f %.6f %.6f %d\n", at[k].x, at[k].y, at[k].z, k < h.corner.size() ? h.corner[k].part : 9);
        for (std::size_t k = 0; k + 2 < h.net[0].size(); k += 3) std::fprintf(o, "t %u %u %u\n", h.net[0][k], h.net[0][k + 1], h.net[0][k + 2]);
        for (int k = 0; k < (argc > 3 ? std::atoi(argv[3]) : 0); ++k) { const Face g = faceOfSeed(5000u + static_cast<unsigned>(k), true, 0.25f, 0.0f); shapeOf(h, g.shape, g.uneven, at); std::fprintf(o, "face %d\n", k); marks(at); }
        std::fclose(o);
        return 0;
    }
    if (mode == "heads") {      // lanyfaces file heads: four young women and two old ones from numbers: corners and eyes, for setting beside the reference heads
        std::FILE* o = std::fopen(argv[1], "w"); if (!o) return 1;
        for (int k = 0; k < 6; ++k) {
            const Face g = faceOfSeed(5000u + static_cast<unsigned>(k), true, k < 4 ? 0.25f : 0.8f, 0.0f);
            std::vector<Vec3> at; shapeOf(h, g.shape, g.uneven, at);
            std::fprintf(o, "face %d\n", k);
            for (int m = 0; m < kLandmarks; ++m) { const Vec3 p = at[static_cast<std::size_t>(h.mark[static_cast<std::size_t>(m)])]; std::fprintf(o, "m %d %.6f %.6f %.6f\n", m, p.x, p.y, p.z); }
            for (const Vec3& p : at) std::fprintf(o, "v %.6f %.6f %.6f\n", p.x, p.y, p.z);
        }
        std::fclose(o);
        return 0;
    }
    if (mode == "judge") {      // lanyfaces x judge N: N faces from their numbers, what each fails, how far apart they are
        const int n = argc > 3 ? std::atoi(argv[3]) : 32; int failed = 0;
        for (int k = 0; k < n; ++k) {
            const Face f = faceOfSeed(1000u + static_cast<unsigned>(k), k & 1, 0.1f + 0.85f * static_cast<float>(k % 7) / 6.0f, k % 11 == 10 ? 1.0f : 0.0f);
            const auto bad = lookOver(h, f);
            if (!bad.empty()) ++failed;
            for (const auto& b : bad) std::printf("face %d (seed %llu, %s): %s: %s\n", k, static_cast<unsigned long long>(f.seed), kTypeName[f.type], b.category.c_str(), b.detail.c_str());
        }
        std::printf("%d of %d faces failed something\n", failed, n);
        return 0;
    }
    // rows: each argument after the mode is one row, "name=weight,name=weight"
    std::vector<std::string> rows; for (int k = 3; k < argc; ++k) rows.push_back(argv[k]); if (rows.empty()) rows.push_back("");
    // FV="turn,tilt,zoom,height;..." looks from elsewhere
    struct View { float turn, tilt, zoom, cy; };
    std::vector<View> views{{0, 0, 1, -0.012f}, {0.70f, 0, 1, -0.012f}, {1.5708f, 0, 1, -0.012f}, {0, 0, 2.3f, -0.012f}, {0.35f, -0.55f, 1, -0.012f}};
    if (const char* e = std::getenv("FV")) { views.clear(); for (const char* p = e; p && *p;) { View q{0, 0, 1, -0.012f}; std::sscanf(p, "%f,%f,%f,%f", &q.turn, &q.tilt, &q.zoom, &q.cy); views.push_back(q); p = std::strchr(p, ';'); if (p) ++p; } }
    const int C = static_cast<int>(views.size()), S = rows.size() > 2 ? 380 : 620, W = S * C, H = S * static_cast<int>(rows.size());
    std::vector<unsigned char> px(static_cast<std::size_t>(W * H * 3), 205);
    for (std::size_t r = 0; r < rows.size(); ++r) {
        Identity who{}, un{}; Expression ex{};
        int lod = 0;
        for (std::size_t p = 0; p < rows[r].size();) { std::size_t e = rows[r].find(',', p); if (e == std::string::npos) e = rows[r].size(); const std::string one = rows[r].substr(p, e - p); p = e + 1; const std::size_t q = one.find('='); const std::string n = one.substr(0, q); const float w = q == std::string::npos ? 1.0f : static_cast<float>(std::atof(one.c_str() + q + 1)); bool ok = false; if (n == "face") { int she = 0; float age = 0.3f, child = 0; unsigned seed = 0; std::sscanf(one.c_str() + q + 1, "%d:%f:%f:%u", &she, &age, &child, &seed); const Face f = faceOfSeed(seed, she != 0, age, child); who = f.shape, un = f.uneven, ok = true; }
            if (n == "lod") lod = static_cast<int>(w), ok = true; for (int k = 0; k < kIdentity; ++k) if (n == kIdentityName[k]) who[static_cast<std::size_t>(k)] = w, ok = true; for (int k = 0; k < kExpression; ++k) if (n == kExpressionName[k] || n + " L" == kExpressionName[k] || n + " R" == kExpressionName[k]) ex[static_cast<std::size_t>(k)] = w, ok = true; if (!ok) std::printf("no such shape: %s\n", n.c_str()); }
        std::vector<Vec3> at, nn; shapeOf(h, who, un, at);
        for (std::size_t t = 0; t < kExpression; ++t) if (ex[t] != 0.0f) for (std::size_t k = 0; k < at.size(); ++k) at[k] = at[k] + h.expression[t][k] * ex[t];
        turnsOf(h, at, nn);
        // the balls of the eyes, for looking
        std::vector<std::uint32_t> net = h.net[lod]; std::vector<int> kind(at.size(), 0);
        for (std::size_t k = 0; k < at.size(); ++k) kind[k] = h.corner[k].part == 3 ? 2 : 0;
        for (int e = 0; e < 2; ++e) { const Vec3 c = at[static_cast<std::size_t>(h.eyes + e)]; const std::uint32_t b = static_cast<std::uint32_t>(at.size()); for (int a = 0; a <= 16; ++a) for (int q = 0; q <= 24; ++q) { const float u = kPi * static_cast<float>(a) / 16.0f, v = kTau * static_cast<float>(q) / 24.0f; const Vec3 n{std::sin(u) * std::cos(v), std::sin(u) * std::sin(v), -std::cos(u)}; at.push_back(c + n * 0.0139f), nn.push_back(n), kind.push_back(1); } for (std::uint32_t a = 0; a < 16; ++a) for (std::uint32_t q = 0; q < 24; ++q) { const std::uint32_t i = b + a * 25 + q; net.insert(net.end(), {i, i + 25, i + 1, i + 1, i + 25, i + 26}); } }
        for (int v = 0; v < C; ++v) {
            const View& w_ = views[static_cast<std::size_t>(v)];
            const float zoom = w_.zoom, cy = w_.cy;
            const Xf x = turnX(w_.tilt) * turnY(w_.turn);
            std::vector<float> depth(static_cast<std::size_t>(S * S), 1e9f);
            for (std::size_t t = 0; t + 2 < net.size(); t += 3) {
                Vec3 p[3], n[3]; Vec2 s[3];
                for (std::size_t k = 0; k < 3; ++k) { const std::uint32_t id = net[t + k]; p[k] = x.point(at[id]), n[k] = x.way(nn[id]); const float f = 0.9f / (0.9f + p[k].z + 0.09f) * zoom * static_cast<float>(S) / 0.29f; s[k] = {static_cast<float>(S) * 0.5f - p[k].x * f, static_cast<float>(S) * 0.5f - (p[k].y - cy) * f}; }
                const float area = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[2].x - s[0].x) * (s[1].y - s[0].y);
                if (std::abs(area) < 1e-6f) continue;
                const int x0 = std::max(0, static_cast<int>(std::min({s[0].x, s[1].x, s[2].x}))), x1 = std::min(S - 1, static_cast<int>(std::max({s[0].x, s[1].x, s[2].x})) + 1), y0 = std::max(0, static_cast<int>(std::min({s[0].y, s[1].y, s[2].y}))), y1 = std::min(S - 1, static_cast<int>(std::max({s[0].y, s[1].y, s[2].y})) + 1);
                for (int yy = y0; yy <= y1; ++yy) for (int xx = x0; xx <= x1; ++xx) {
                    const float fx = static_cast<float>(xx) + 0.5f, fy = static_cast<float>(yy) + 0.5f;
                    const float a = ((s[1].x - fx) * (s[2].y - fy) - (s[2].x - fx) * (s[1].y - fy)) / area, b = ((s[2].x - fx) * (s[0].y - fy) - (s[0].x - fx) * (s[2].y - fy)) / area, c = 1.0f - a - b;
                    if (a < 0 || b < 0 || c < 0) continue;
                    const float z = a * p[0].z + b * p[1].z + c * p[2].z; float& d = depth[static_cast<std::size_t>(yy * S + xx)];
                    if (z >= d) continue;
                    d = z;
                    Vec3 m = normalize(n[0] * a + n[1] * b + n[2] * c), col;
                    const std::uint32_t i0 = net[t], i1 = net[t + 1], i2 = net[t + 2];
                    const bool skin = i0 < h.corner.size() && i1 < h.corner.size() && i2 < h.corner.size();
                    if (kind[i0] == 1) { const Vec3 local = nn[i0] * a + nn[i1] * b + nn[i2] * c; const float q = std::hypot(local.x, local.y); col = q < 0.17f ? Vec3{0.01f, 0.01f, 0.01f} : q < 0.47f ? Vec3{0.12f, 0.14f, 0.09f} : Vec3{0.62f, 0.56f, 0.50f}; }
                    else if (kind[i0] == 2) col = {0.62f, 0.55f, 0.42f};
                    else { const auto mix = [&](float HeadCorner::* f) { return skin ? h.corner[i0].*f * a + h.corner[i1].*f * b + h.corner[i2].*f * c : 0.0f; }; const float lip = mix(&HeadCorner::lip), bl = mix(&HeadCorner::blush), sh = mix(&HeadCorner::shade); col = lerp(lerp(Vec3{0.52f, 0.33f, 0.245f}, Vec3{0.52f, 0.25f, 0.19f}, bl), Vec3{0.38f, 0.165f, 0.135f}, lip) * sh; }
                    const Vec3 key = normalize(Vec3{0.55f, 0.55f, -0.75f}), fill = normalize(Vec3{-0.8f, 0.1f, -0.5f});
                    Vec3 o;
                    if (mode == "normal") o = (m + Vec3{1, 1, 1}) * 0.5f;
                    else if (mode == "uv" && skin) { const float u = h.corner[i0].uv.x * a + h.corner[i1].uv.x * b + h.corner[i2].uv.x * c, w = h.corner[i0].uv.y * a + h.corner[i1].uv.y * b + h.corner[i2].uv.y * c; o = {u, w, (static_cast<int>(u * 40) + static_cast<int>(w * 40)) & 1 ? 0.7f : 0.2f}; }
                    else o = col * (1.55f * saturate(0.88f * dot(m, key) + 0.12f) + 0.30f * saturate(dot(m, fill)) + 0.34f + 0.14f * m.y) + Vec3{1, 1, 1} * (0.05f * std::pow(saturate(dot(normalize(key + Vec3{0, 0, -1}), m)), 22.0f));
                    if (m.z > 0.12f && mode != "uv") o = lerp(o, Vec3{0.1f, 0.2f, 0.8f}, 0.6f);      // seen from within: to be found
                    if (mode == "wire") { const float e = std::min({a * std::abs(area) / std::max(std::hypot(s[1].x - s[2].x, s[1].y - s[2].y), 1e-3f), b * std::abs(area) / std::max(std::hypot(s[2].x - s[0].x, s[2].y - s[0].y), 1e-3f), c * std::abs(area) / std::max(std::hypot(s[0].x - s[1].x, s[0].y - s[1].y), 1e-3f)}); if (e < 0.7f) o = o * 0.35f; }
                    unsigned char* w = &px[static_cast<std::size_t>(((static_cast<int>(r) * S + yy) * W + v * S + xx) * 3)];
                    const auto g = [](float q) { return static_cast<unsigned char>(255.0f * std::pow(saturate(q / (1.0f + 0.25f * q)), 1.0f / 2.2f)); };
                    w[0] = g(o.x), w[1] = g(o.y), w[2] = g(o.z);
                }
            }
        }
    }
    stbi_write_png(argc > 1 ? argv[1] : "faces.png", W, H, 3, px.data(), W * 3);
}
