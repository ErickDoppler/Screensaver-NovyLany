// The people of this land, shaped in the round after the sheets in docs/people: each one body in its clothes, with bones to bend it by.
#include <atomic>
#include <cstdlib>
#include <thread>
#include <unordered_map>

#include "world/ornament.hpp"
#include "world/body.hpp"
#include "world/hairdo.hpp"
#include "world/head.hpp"
#include "world/maker.hpp"

using namespace mc;

namespace lany {
namespace {
using namespace shaping;

std::vector<Who> men() {
    std::vector<Who> r;
    const Vec3 dark{0.043f, 0.033f, 0.026f}, tan_{0.150f, 0.115f, 0.075f};
    { Who w; w.age = 0.55f, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.top = Vest, w.topC = {0.052f, 0.036f, 0.026f}, w.belt = true, w.stout = 1.06f, w.nose = 1.10f; r.push_back(w); }                                     // 0 the peasant
    { Who w; w.age = 0.10f, w.beard = Stubble, w.hair = kDarkHair, w.hat = HCap, w.hatC = {0.070f, 0.058f, 0.040f}, w.top = Vest, w.topC = dark, w.open = false, w.boots = {0.052f, 0.034f, 0.019f}; r.push_back(w); }                     // 1 the young man
    { Who w; w.age = 0.60f, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.hatC = {0.095f, 0.074f, 0.048f}, w.top = Vest, w.topC = tan_, w.rolled = true, w.sash = true, w.stout = 1.08f, w.skin = {0.43f, 0.225f, 0.145f}, w.nose = 1.12f; r.push_back(w); }   // 2 in the fields
    { Who w; w.age = 1.0f, w.hair = kWhite, w.moustache = true, w.beard = Full, w.hat = HCap, w.hatC = {0.085f, 0.070f, 0.050f}, w.top = Vest, w.topC = {0.085f, 0.062f, 0.042f}, w.rolled = true, w.shirt = SLinen, w.nose = 1.15f, w.eyes = {0.10f, 0.14f, 0.17f}; r.push_back(w); }      // 3 the old hand
    { Who w; w.age = 1.0f, w.hair = kWhite, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.hatC = {0.040f, 0.035f, 0.031f}, w.top = FurVest, w.topC = {0.036f, 0.029f, 0.024f}, w.nose = 1.18f, w.boots = {0.029f, 0.024f, 0.020f}; r.push_back(w); }          // 4 the elder
    { Who w; w.age = 0.45f, w.hair = kDarkHair, w.moustache = true, w.beard = Short, w.hat = HFelt, w.hatC = {0.120f, 0.090f, 0.058f}, w.top = FurVest, w.topC = {0.046f, 0.036f, 0.028f}, w.tunic = true, w.belt = true, w.satchel = true; r.push_back(w); }                    // 5 the shepherd
    { Who w; w.age = 0.75f, w.hair = kGrey, w.moustache = true, w.beard = Short, w.hat = HCap, w.hatC = {0.034f, 0.029f, 0.025f}, w.top = Coat, w.coatTo = 0.66f, w.topC = {0.075f, 0.058f, 0.040f}, w.shirt = SLinen, w.trousers = {0.030f, 0.030f, 0.032f}, w.nose = 1.12f; r.push_back(w); }   // 6 the fisherman
    { Who w; w.age = 0.60f, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.hatC = {0.036f, 0.030f, 0.025f}, w.top = Coat, w.coatTo = 0.46f, w.topC = {0.070f, 0.050f, 0.034f}, w.belt = true, w.stout = 1.06f, w.nose = 1.12f, w.skin = {0.42f, 0.215f, 0.138f}; r.push_back(w); }   // 7 the chumak
    { Who w; w.age = 0.45f, w.moustache = true, w.hat = HPeaked, w.hatC = {0.024f, 0.026f, 0.034f}, w.top = Jacket, w.coatTo = 0.72f, w.topC = {0.026f, 0.029f, 0.042f}, w.satchel = true, w.boots = {0.026f, 0.024f, 0.022f}; r.push_back(w); }                       // 8 the postman
    { Who w; w.age = 0.12f, w.hair = kDarkHair, w.hairdo = Curly, w.glasses = true, w.beard = Stubble, w.top = Jacket, w.coatTo = 0.52f, w.topC = {0.075f, 0.058f, 0.042f}, w.shirt = SLinen, w.shoes = true, w.boots = {0.029f, 0.021f, 0.015f}, w.trousers = {0.034f, 0.029f, 0.025f}, w.satchel = true, w.stout = 0.94f; r.push_back(w); }   // 9 the inventor
    { Who w; w.age = 0.40f, w.hair = kDarkHair, w.moustache = true, w.glasses = true, w.hat = HCap, w.hatC = {0.085f, 0.068f, 0.046f}, w.top = Jacket, w.coatTo = 0.72f, w.topC = {0.044f, 0.034f, 0.028f}, w.tie = true, w.shirt = SLinen, w.shirtC = {0.62f, 0.59f, 0.52f}, w.shoes = true, w.boots = {0.032f, 0.018f, 0.013f}, w.trousers = {0.035f, 0.028f, 0.024f}, w.stout = 0.96f; r.push_back(w); }   // 10 the teacher
    { Who w; w.age = 0.08f, w.hat = HCap, w.hatC = {0.110f, 0.082f, 0.052f}, w.shirt = SLinen, w.rolled = true, w.apron = 2, w.apronStuff = SLinen, w.apronC = {0.36f, 0.29f, 0.20f}; r.push_back(w); }                                                       // 11 the baker
    { Who w; w.age = 0.55f, w.hair = kDarkHair, w.moustache = true, w.hat = HCap, w.hatC = {0.040f, 0.034f, 0.029f}, w.shirt = SLinen, w.shirtC = {0.36f, 0.30f, 0.21f}, w.rolled = true, w.top = Vest, w.topC = {0.052f, 0.036f, 0.026f}, w.belt = true, w.tools = true, w.apron = 2, w.apronStuff = SLeather, w.apronC = {0.130f, 0.062f, 0.032f}, w.stout = 1.14f, w.nose = 1.15f, w.tall = 1.76f; r.push_back(w); }     // 12 the blacksmith
    { Who w; w.age = 0.0f, w.hair = kFair, w.hat = HCap, w.hatC = {0.170f, 0.130f, 0.082f}, w.top = Vest, w.topC = {0.110f, 0.082f, 0.056f}, w.tunic = true, w.sash = true, w.shirt = SNeck, w.trousers = {0.250f, 0.200f, 0.135f}, w.shoes = true, w.wraps = true, w.boots = {0.052f, 0.034f, 0.024f}, w.stout = 0.88f, w.nose = 0.90f, w.jaw = 0.92f, w.skin = {0.53f, 0.310f, 0.215f}; r.push_back(w); }   // 13 the boy
    { Who w; w.age = 0.08f, w.hair = {0.045f, 0.027f, 0.016f}, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.hatC = {0.040f, 0.034f, 0.029f}, w.top = Vest, w.topC = {0.058f, 0.044f, 0.033f}, w.belt = true, w.boots = {0.040f, 0.025f, 0.017f}, w.shirtC = {0.56f, 0.50f, 0.41f}, w.tall = 1.75f; r.push_back(w); }   // 14 the young man who brings flowers
    { Who w; w.age = 0.0f, w.child = 1.0f, w.tall = 1.0f, w.hair = kFair, w.hat = HCap, w.hatC = {0.33f, 0.27f, 0.19f}, w.hatStuff = SLinen, w.top = Vest, w.topC = {0.052f, 0.041f, 0.034f}, w.tunic = true, w.sash = true, w.trousers = {0.31f, 0.25f, 0.17f}, w.shoes = true, w.boots = {0.052f, 0.034f, 0.024f}, w.nose = 0.80f, w.jaw = 0.90f, w.cheeks = 1.18f, w.skin = {0.60f, 0.365f, 0.265f}, w.eyes = {0.10f, 0.11f, 0.10f}; r.push_back(w); }   // 15 the small boy
    { Who w; w.age = 0.55f, w.moustache = true, w.beard = Full, w.hair = {0.075f, 0.068f, 0.060f}, w.hat = HPriest, w.hatC = {0.012f, 0.012f, 0.013f}, w.top = Coat, w.open = false, w.coatTo = 0.07f, w.topC = {0.012f, 0.012f, 0.013f}, w.shirt = SLinen, w.shirtC = {0.02f, 0.02f, 0.02f}, w.trousers = {0.014f, 0.014f, 0.015f}, w.shoes = true, w.boots = {0.014f, 0.012f, 0.011f}, w.cross = true, w.holds = 1, w.tall = 1.78f; r.push_back(w); }   // 16 the priest
    { Who w; w.age = 0.25f, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.top = Vest, w.open = true, w.belt = true, w.pouches = true, w.tools = true, w.holds = 2, w.trousers = {0.058f, 0.060f, 0.030f}, w.shoes = true, w.tall = 1.77f; r.push_back(w); }                                         // 17 who minds the machines
    { Who w; w.age = 0.80f, w.hair = kGrey, w.moustache = true, w.beard = Short, w.hat = HCap, w.shirt = SLinen, w.shirtC = {0.085f, 0.075f, 0.062f}, w.rolled = true, w.apron = 2, w.apronStuff = SLinen, w.apronC = {0.215f, 0.160f, 0.100f}, w.shoes = true, w.tall = 1.72f; r.push_back(w); }   // 18 the potter
    { Who w; w.age = 0.35f, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.hatC = {0.050f, 0.043f, 0.036f}, w.shirt = SLinen, w.rolled = true, w.top = Vest, w.open = true, w.topC = {0.024f, 0.022f, 0.022f}, w.belt = true, w.pouches = true, w.tools = true, w.holds = 2, w.trousers = {0.030f, 0.028f, 0.027f}, w.tall = 1.74f; r.push_back(w); }   // 19 the village mechanic
    // how tall they stand: the grown man is the measure (docs/people/19-heights)
    static const float tall[14] = {1.78f, 1.79f, 1.80f, 1.70f, 1.68f, 1.76f, 1.74f, 1.80f, 1.77f, 1.76f, 1.77f, 1.76f, 1.74f, 1.28f};
    for (std::size_t k = 0; k < 14; ++k) r[k].tall = tall[k];
    // how each wears his hair (the two atlases of men's cuts); those left alone have it parted
    static const std::pair<int, Hairdo> cuts[] = {{1, Bowl}, {2, DeepBowl}, {3, Elder}, {4, Elder}, {5, Curly}, {6, Elder}, {7, Zaporozhets}, {11, Wave}, {12, Elder}, {13, DeepBowl}, {14, Curly}, {15, Bowl}, {16, Elder}, {17, Wave}, {18, Oseledets}};
    for (const auto& [who, cut] : cuts) r[static_cast<std::size_t>(who)].hairdo = cut;
    for (const int who : {1, 7, 11, 18}) r[static_cast<std::size_t>(who)].hat = HNone;      // (and some go bareheaded)
    for (const int who : {7, 18}) r[static_cast<std::size_t>(who)].moustache = true, r[static_cast<std::size_t>(who)].beard = Stubble;
    r[18].hair = kDarkHair;
    r[2].vus = Cossack, r[2].moustache = true;      // (the atlas's long moustache of a farmer of fifty-five)
    // the beards of the atlas
    r[5].broda = Squared, r[6].broda = Village, r[3].broda = Village;
    for (const int k : {7, 18}) r[static_cast<std::size_t>(k)].hair = kDarkHair;      // (the Cossacks dark, as in the pictures of them)
    r[7].age = 0.40f, r[18].age = 0.30f;
    r[16].broda = Rounded, r[16].age = 0.68f, r[16].hair = kGrey, r[16].hairdo = Polka;      // (as on his sheet: a short round beard, short hair, about sixty)
    r[12].broda = Forked, r[12].beard = Full, r[12].moustache = true;      // (the craftsman's split beard)
    r[13].child = 0.45f, r[0].tunic = true, r[14].tunic = false, r[6].hat = HKnitted, r[6].hatC = {0.060f, 0.052f, 0.040f}, r[7].pouches = true;
    return r;
}
std::vector<Who> women() {
    std::vector<Who> r;
    Who b;
    b.she = true, b.hairdo = Tucked, b.hat = HKerchief, b.hatC = kCream, b.hatStuff = SLinen, b.shirt = SNeck, b.apron = 1, b.nose = 0.92f, b.jaw = 0.95f, b.skin = {0.51f, 0.295f, 0.205f};
    { Who w = b; w.age = 0.50f, w.top = Vest, w.topC = {0.066f, 0.040f, 0.029f}, w.beads = true, w.stout = 1.04f; w.shoe = BrownBoots, r.push_back(w); }                                                                     // 0 the farmer
    { Who w = b; w.age = 0.05f, w.hat = HNone, w.hairdo = TwoBraids, w.hair = {0.050f, 0.028f, 0.016f}, w.skirt = {0.022f, 0.025f, 0.034f}, w.skirtStuff = SDots, w.sash = true, w.shoes = true, w.wraps = true, w.boots = {0.052f, 0.034f, 0.024f}, w.skin = {0.55f, 0.325f, 0.230f}, w.stout = 0.95f; w.shoe = LacedBoots, r.push_back(w); }   // 1 the young woman
    { Who w = b; w.age = 1.0f, w.hair = kWhite, w.hatC = {0.42f, 0.32f, 0.18f}, w.hatStuff = SFloral, w.shawl = true, w.beads = true, w.skirt = {0.024f, 0.021f, 0.020f}, w.skirtStuff = STweed, w.shoes = true, w.boots = {0.036f, 0.024f, 0.017f}, w.stout = 1.08f; w.shoe = Postoly, r.push_back(w); }   // 2 the grandmother
    { Who w = b; w.age = 0.50f, w.hatC = {0.42f, 0.345f, 0.24f}, w.apron = 2, w.apronStuff = SLinen, w.apronC = {0.27f, 0.21f, 0.135f}, w.skirt = {0.034f, 0.032f, 0.032f}, w.skirtStuff = STweed, w.gloves = true, w.shoes = true, w.stout = 1.08f, w.skin = {0.46f, 0.25f, 0.17f}; w.shoe = Lychaky, r.push_back(w); }   // 3 of the kitchen garden
    { Who w = b; w.age = 0.40f, w.hat = HNone, w.hairdo = Crown, w.hair = {0.062f, 0.036f, 0.020f}, w.apron = 2, w.apronStuff = SLinen, w.skirt = {0.050f, 0.038f, 0.034f}, w.skirtStuff = STweed, w.shoes = true; w.shoe = ButtonBoots, r.push_back(w); }                       // 4 at the market
    { Who w = b; w.age = 1.0f, w.hair = kWhite, w.hat = HUnderChin, w.hatC = {0.150f, 0.095f, 0.055f}, w.hatStuff = SFloral, w.shawl = true, w.shawlC = {0.070f, 0.053f, 0.038f}, w.apronStuff = SLinen, w.apronC = {0.25f, 0.20f, 0.13f}, w.skirt = {0.050f, 0.028f, 0.024f}, w.skirtStuff = STweed, w.shoes = true, w.stout = 1.08f; w.shoe = Postoly, r.push_back(w); }   // 5 she who sells herbs
    { Who w = b; w.age = 0.35f, w.hatC = {0.34f, 0.26f, 0.165f}, w.apron = 2, w.apronStuff = SLinen, w.apronC = {0.36f, 0.27f, 0.175f}, w.beads = true, w.skirt = {0.026f, 0.029f, 0.036f}, w.skirtStuff = SDots; w.shoe = Tooled, r.push_back(w); }           // 6 the potter
    { Who w = b; w.age = 0.0f, w.hair = {0.050f, 0.028f, 0.017f}, w.hat = HNone, w.hairdo = Wreath, w.sash = true, w.beads = true, w.shoes = true, w.boots = {0.052f, 0.029f, 0.019f}, w.skirt = {0.019f, 0.022f, 0.042f}, w.skin = {0.56f, 0.330f, 0.235f}, w.stout = 0.96f, w.tall = 1.65f; w.shoe = RedBoots, r.push_back(w); }   // 7 the young girl
    { Who w = b; w.age = 0.0f, w.child = 1.0f, w.tall = 1.0f, w.hair = kFair, w.hat = HNone, w.hairdo = TwoBraids, w.sash = true, w.shoes = true, w.boots = {0.032f, 0.024f, 0.019f}, w.skirt = {0.055f, 0.045f, 0.039f}, w.skirtStuff = STweed, w.skin = {0.60f, 0.365f, 0.265f}, w.nose = 0.76f, w.jaw = 0.88f, w.cheeks = 1.18f, w.eyes = {0.075f, 0.050f, 0.030f}; w.shoe = Postoly, r.push_back(w); }   // 8 the small girl
    static const float tall[7] = {1.66f, 1.65f, 1.57f, 1.65f, 1.66f, 1.56f, 1.64f};
    for (std::size_t k = 0; k < 7; ++k) r[k].tall = tall[k];
    return r;
}
}  // namespace

namespace {
// The bones as they are to be, and how each part is stretched from how it was made: a child has short legs and a great head, and is then made small as a whole.
Folk grownTo(const Maker& m, const Who& w) {
    Folk f = m.f;
    float head = 1.0f, leg = 1.0f;
    if (w.child > 0.0f) {
        leg = lerp(1.0f, 0.79f, w.child), head = lerp(1.0f, 1.36f, w.child), f.hip *= leg, f.legLong *= leg, f.child = true;
        for (float* e : {&f.hipWide, &f.wide}) *e *= 1.0f + 0.04f * w.child;
    }
    if (w.tall > 0.0f) f.size = w.tall / (f.hip + f.neck + 0.270f * head), f.exact = w.child == 1.0f || (w.hairdo == Wreath && w.child == 0.0f) || w.tall == 1.75f;
    f.she = w.she, f.age = w.age, f.face = m.N + 0.150f;
    f.back.resize(kTrue);
    for (int b = 0; b < kTrue; ++b) {
        const bool low = b == BThighL || b == BThighR || b == BShinL || b == BShinR || b == BHemL || b == BHemR;
        const float wide = w.child > 0.0f ? (b == BHead || b == BNeck ? head : 1.07f) : 1.0f;
        f.back[static_cast<std::size_t>(b)] = grow(wide, b == BHead || b == BNeck ? head : low ? leg : b == BFootL || b == BFootR ? wide : 1.0f, wide) * undo(m.bind[b]);
    }
    f.skin = w.skin, f.locks = w.hair, f.iris = w.eyes;
    f.nose = (w.nose - 1.0f) * 3.0f, f.jawed = (w.jaw - 1.0f) * 4.0f + (w.stout - 1.0f) * 3.0f, f.stubble = w.she || w.child > 0.5f ? 0.0f : w.beard == Stubble ? 0.85f : w.beard == Clean ? 0.30f : 0.55f;
    return f;
}
}  // namespace
// Where the shared head sits in the body it is made for; the shader moves it to each one's own neck (kThingVert knows these two numbers).
constexpr float kHeadY = 1.608f, kHeadZ = -0.012f;

// The corner of the shared head nearest a place beside it, so that hair, hat and spectacles go with the shape and the expressions.
struct Nearby {
    static constexpr float cell = 0.012f;
    const HeadShape& h;
    std::unordered_map<std::uint32_t, std::vector<int>> in;
    static std::uint32_t key(int x, int y, int z) { return static_cast<std::uint32_t>((x + 64) | (y + 64) << 8 | (z + 64) << 16); }
    static int at(float v) { return static_cast<int>(std::floor(v / cell)); }
    explicit Nearby(const HeadShape& shape) : h(shape) { for (std::size_t k = 0; k < h.at.size() - 2; ++k) if (h.corner[k].part == 0 || h.corner[k].part == 4) in[key(at(h.at[k].x), at(h.at[k].y), at(h.at[k].z))].push_back(static_cast<int>(k)); }
    int find(Vec3 p) const {
        int best = -1; float d = 1e9f;
        const int x = at(p.x), y = at(p.y), z = at(p.z);
        for (int r = 0; r <= 6; ++r) {
            for (int i = -r; i <= r; ++i) for (int j = -r; j <= r; ++j) for (int k = -r; k <= r; ++k) {
                if (std::max({std::abs(i), std::abs(j), std::abs(k)}) != r) continue;
                const auto f = in.find(key(x + i, y + j, z + k));
                if (f != in.end()) for (const int c : f->second) { const Vec3 q = h.at[static_cast<std::size_t>(c)] - p; if (dot(q, q) < d) d = dot(q, q), best = c; }
            }
            if (best >= 0 && std::sqrt(d) <= static_cast<float>(r) * cell) break;
        }
        return best;
    }
};

// The head itself: three nets on the same corners, and the two balls of the eyes.
Model headModel(const HeadShape& h) {
    Who plain;
    const Maker m(plain);
    const float N = m.N;
    std::vector<Vec3> turn;
    turnsOf(h, h.at, turn);
    // (what of it lies under the clothes is brought inside them by the shader, only where there are clothes)
    const auto vertex = [&](Vec3 at, Vec3 n, float u, float v, const std::uint8_t (&tint)[4], int part, float thin, std::size_t corner, Vec3 bound) {
        Vertex q{};
        q.at = at + Vec3{0, kHeadY, kHeadZ};
        q.normal[0] = static_cast<std::int8_t>(std::lround(n.x * 127.0f)), q.normal[1] = static_cast<std::int8_t>(std::lround(n.y * 127.0f)), q.normal[2] = static_cast<std::int8_t>(std::lround(n.z * 127.0f));
        q.u = u, q.v = v;
        for (int k = 0; k < 4; ++k) q.tint[k] = tint[k];
        q.mat = Flesh, q.sway = static_cast<std::uint8_t>(255.0f * saturate(thin)), q.layer = static_cast<std::uint8_t>(part), q.corner = static_cast<std::uint16_t>(corner + 1);
        const Vec3 in = bound + Vec3{0, N + 0.150f, -0.012f};
        // the neck gives over from the head to the body along its whole length: a sharp split tore under the jaw
        auto w = m.weigh(in, false);
        const float head = smoothstep(-0.182f, -0.112f, bound.y);      // (given over all along the neck: it bends and stretches as one, not at a joint)
        // of that share the skull takes what lies above a line from under the jaw up to the nape, the neck's bone what lies below it
        const float skull = smoothstep(-0.028f, 0.028f, bound.y - (-0.098f + 0.60f * bound.z));
        float much[kTrue] = {}, sum = 0.0f;
        for (std::size_t e = 0; e < 4; ++e) much[w.bone[e]] += static_cast<float>(w.much[e]) / 255.0f * (1.0f - head);
        much[BHead] += head * skull, much[BNeck] += head * (1.0f - skull);
        float best[4];
        for (std::size_t e = 0; e < 4; ++e) { int top = 0; for (int k = 1; k < kTrue; ++k) if (much[k] > much[top]) top = k; w.bone[e] = static_cast<std::uint8_t>(top), best[e] = much[top], sum += much[top], much[top] = 0.0f; }
        int rest = 255;
        for (std::size_t e = 3; e > 0; --e) w.much[e] = static_cast<std::uint8_t>(std::lround(255.0f * best[e] / std::max(sum, 1e-6f))), rest -= w.much[e];
        w.much[0] = static_cast<std::uint8_t>(std::max(rest, 0));
        for (std::size_t e = 0; e < 4; ++e) q.bone[e] = w.bone[e], q.much[e] = w.much[e];
        return q;
    };
    const auto byte = [](float f) { return static_cast<std::uint8_t>(std::lround(255.0f * saturate(f))); };
    Model out;
    for (int f = 0; f < 3; ++f) {
        Mesh& g = out.lod[static_cast<std::size_t>(f)];
        std::vector<std::uint32_t> to(h.at.size(), 0xffffffffu);
        for (const std::uint32_t c : h.net[static_cast<std::size_t>(f)]) {
            if (to[c] == 0xffffffffu) {
                const HeadCorner& e = h.corner[c];
                const Vec3 p = h.at[c];
                const std::uint8_t tint[4] = {byte(e.blush), byte(e.lip), byte(e.shaved), byte(e.shade)};
                to[c] = static_cast<std::uint32_t>(g.v.size());
                g.v.push_back(vertex(p, turn[c], std::atan2(p.x, -p.z) * 0.085f, -p.y, tint, e.part, e.thin, c, p));
            }
            g.i.push_back(to[c]);
        }
        const int rings = f == 0 ? 14 : f == 1 ? 8 : 0, round = f == 0 ? 22 : 12;
        for (int eye = 0; eye < 2 && rings; ++eye) {
            const std::size_t mid = static_cast<std::size_t>(h.eyes + eye);
            const std::uint32_t from = static_cast<std::uint32_t>(g.v.size());
            for (int a = 0; a <= rings; ++a) for (int b = 0; b <= round; ++b) {
                const float t = kPi * 0.62f * std::pow(static_cast<float>(a) / static_cast<float>(rings), 1.2f), v = kTau * static_cast<float>(b) / static_cast<float>(round);
                const Vec3 n{std::sin(t) * std::cos(v), std::sin(t) * std::sin(v), -std::cos(t)};
                const std::uint8_t tint[4] = {0, 0, 0, 255};
                // the clear front stands out of the ball over the coloured ring
                const float k = t / 0.52f, over = k < 1.0f ? 0.00045f * (1.0f - k * k) : 0.0f, slope = k < 1.0f ? -0.0009f * k / 0.52f : 0.0f, far_ = 0.0139f + over;
                const Vec3 along{std::cos(t) * std::cos(v), std::cos(t) * std::sin(v), std::sin(t)};
                g.v.push_back(vertex(h.at[mid] + n * far_, normalize(n - along * (slope / far_)), n.x * 1.11f, n.y * 1.11f, tint, 5, 0.0f, mid, h.at[mid]));
            }
            const auto w = static_cast<std::uint32_t>(round + 1);
            for (std::uint32_t a = 0; a < static_cast<std::uint32_t>(rings); ++a) for (std::uint32_t b = 0; b < static_cast<std::uint32_t>(round); ++b) { const std::uint32_t k = from + a * w + b; g.i.insert(g.i.end(), {k, k + w, k + 1, k + 1, k + w, k + w + 1}); }
        }
        // what grows from the lids and what lies in their inner corners; each goes with the corner of the net it stands on
        for (int eye = 0; eye < 2 && f == 0; ++eye) {
            const Vec3 c = h.at[static_cast<std::size_t>(h.eyes + eye)];
            const float out_ = c.x < 0.0f ? -1.0f : 1.0f;
            for (std::size_t k = 0; k < h.corner.size(); ++k) {
                const HeadCorner& e = h.corner[k];
                const Vec3 p = h.at[k];
                if (e.part != 1 || std::abs(e.lip - 0.25f) > 0.01f || length(p - c) > 0.022f || std::abs(p.x - c.x) > 0.0165f || (p.x - c.x) * out_ < -0.0090f) continue;
                // the next corner of the same lid, outward: the hairs stand evenly between the two
                Vec3 next = p + Vec3{0.0008f * out_, 0, 0};
                float near_ = 0.004f;
                for (std::size_t q = 0; q < h.corner.size(); ++q) {
                    if (q == k || h.corner[q].part != 1 || std::abs(h.corner[q].lip - 0.25f) > 0.01f) continue;
                    const Vec3 o = h.at[q];
                    if ((o.x - p.x) * out_ > 0.0f && (o.y > c.y + 0.085f * (o.x - c.x) * out_) == (p.y > c.y + 0.085f * (p.x - c.x) * out_) && length(o - p) < near_) near_ = length(o - p), next = o;
                }
                const bool up = p.y > c.y + 0.085f * (p.x - c.x) * out_;
                const float lateral = (p.x - c.x) * out_ / 0.0128f;                                            // -1 at the nose, 1 outward
                const float long_ = (up ? 0.0078f : 0.0034f) * (0.72f + 0.28f * saturate(lateral + 0.7f));
                const int hairs = up ? 9 : 3;      // (the rim's corners stand about 2 mm apart)
                for (int hair = 0; hair < hairs; ++hair) {
                    const auto odd = [&](int salt) { return static_cast<float>((k * 131 + static_cast<std::size_t>(hair * 53 + salt * 29)) % 17) / 16.0f; };
                    const float part_ = (static_cast<float>(hair) + 0.6f * odd(1)) / static_cast<float>(hairs);
                    const float len = long_ * (0.62f + 0.55f * odd(2)), lean = 0.34f * lateral + 0.30f * (odd(3) - 0.5f);
                    // out of the edge of the lid, forward, and curling away from the eye
                    Vec3 q = lerp(p, next, part_) + Vec3{0.0f, (up ? 0.00012f : -0.00012f) * (odd(4) - 0.3f), -0.00012f};
                    const Vec3 face_ = normalize(Vec3{0.0f, up ? 0.7f : -0.4f, -0.7f});
                    const std::uint8_t tint[4] = {0, 0, 0, 255};
                    const auto from = static_cast<std::uint32_t>(g.v.size());
                    constexpr int kSeg = 3;
                    for (int i = 0; i <= kSeg; ++i) {
                        const float t = static_cast<float>(i) / kSeg, wide = 0.000085f * (1.0f - 0.85f * t);
                        g.v.push_back(vertex(q - Vec3{wide, 0, 0}, face_, 0.0f, 0.0f, tint, 6, 0.0f, k, p));
                        g.v.push_back(vertex(q + Vec3{wide, 0, 0}, face_, 0.0f, 0.0f, tint, 6, 0.0f, k, p));
                        const float bend = (static_cast<float>(i) + 0.5f) / kSeg;
                        q = q + normalize(Vec3{lean * out_ * (0.5f + bend), up ? -0.22f + 1.35f * bend : -0.45f - 0.45f * bend, -1.0f + 0.45f * bend}) * (len / kSeg);
                    }
                    for (std::uint32_t i = 0; i < kSeg; ++i) {
                        const std::uint32_t o = from + 2 * i;
                        for (const auto j : {o, o + 1, o + 2, o + 1, o + 3, o + 2, o, o + 2, o + 1, o + 1, o + 2, o + 3}) g.i.push_back(j);
                    }
                }
            }
        }
    }
    out.see = 460.0f, out.reach[0] = 7.5f, out.reach[1] = 26.0f;
    return out;
}

void makePeople(Library& l) {
    std::vector<Who> all = men();
    const std::size_t he = all.size();
    for (const Who& w : women()) all.push_back(w);
    if (std::getenv("MC_BARE")) for (Who& w : all) w.hat = HNone;      // (development) everyone bareheaded, to look at the hair
    const std::size_t villagers = all.size();
    {   // the laboratory's three: the shirt with nothing over it
        const auto bare = [](Who w) { w.hat = HNone, w.top = Shirt, w.apron = 0, w.rolled = false, w.tunic = false, w.tie = false, w.belt = w.sash = w.beads = w.satchel = w.shawl = w.gloves = w.cross = w.pouches = false, w.moustache = false, w.beard = Clean; return w; };
        Who man, woman = all[he], child = all[0];
        for (const Who& w : all) if (!w.she && w.child > 0.5f) { child = w; break; }
        man.age = 0.3f, woman.age = 0.3f;
        Who she = bare(woman);
        she.sash = true;      // (the shirt goes into the skirt under it)
        all.push_back(bare(man)), all.push_back(she), all.push_back(bare(child));
    }
    {   // the one who walks: the elder, in a long coat
        Who w;
        w.age = 1.0f, w.hair = kWhite, w.moustache = true, w.beard = Stubble, w.hat = HCap, w.hatC = {0.090f, 0.074f, 0.050f}, w.top = Coat, w.open = false, w.coatTo = 0.40f, w.topC = {0.070f, 0.061f, 0.041f}, w.trousers = {0.040f, 0.036f, 0.032f}, w.boots = {0.036f, 0.026f, 0.020f}, w.nose = 1.16f, w.eyes = {0.10f, 0.14f, 0.17f};
        all.push_back(w);
    }
    std::vector<Folk> folk(all.size());
    std::vector<Model> made(all.size());
    std::atomic<std::size_t> next{0};
    const std::size_t tasks = all.size() * 6;
    std::vector<Mesh> parts(tasks);
    const auto work = [&] {      // the longest first: the near forms, then the others
        for (std::size_t n; (n = next++) < tasks;) { const std::size_t k = (n % (all.size() * 2)) / 2; const int form = static_cast<int>(n / (all.size() * 2)); Maker m(all[k]); parts[k * 6 + static_cast<std::size_t>(form) * 2 + (n & 1)] = m.part(form, n & 1); }
    };
    std::vector<std::thread> t;
    for (unsigned k = 1; k < std::clamp(std::thread::hardware_concurrency(), 2u, 24u); ++k) t.emplace_back(work);
    work();
    for (std::thread& e : t) e.join();
    auto head = std::make_shared<HeadShape>();
    head->make();
    const Nearby near_(*head);
    l.ornaments = villageOrnaments();
    std::vector<Vec3> facing;
    turnsOf(*head, head->at, facing);
    l.head = head, l.headModel = keep(l, headModel(*head));
    l.all.back().see = 900.0f;
    for (std::size_t k = 0; k < all.size(); ++k) {
        folk[k] = grownTo(Maker(all[k]), all[k]);
        for (std::size_t f = 0; f < 3; ++f) {
            Mesh &a = parts[k * 6 + f * 2], &b = parts[k * 6 + f * 2 + 1];
            const float N = Maker(all[k]).N;
            for (Vertex& v : b.v) {
                const Vec3 p = v.at - Vec3{0, N + 0.150f, -0.012f};
                if (p.y < -0.19f || std::abs(p.x) > 0.19f || v.mat == Skin) continue;
                Vec3 to = refit(*head, p);
                const int c = near_.find(to);
                // what grows on the face lies on it (a full beard hangs free below the mouth)
                if (c >= 0 && v.mat == Hair && to.z < (to.y < -0.022f ? 0.016f : -0.010f) && to.y < 0.0f && (all[k].beard != Full || to.y > -0.070f || std::abs(to.x) > 0.040f)) {
                    const Vec3 way = facing[static_cast<std::size_t>(c)];
                    const float off = dot(to - head->at[static_cast<std::size_t>(c)], way);
                    to = to + way * (std::clamp(off, 0.0006f, 0.0055f) - off);
                } else if (c >= 0 && v.mat == Hair && !(std::abs(to.x) > 0.079f && to.y < 0.012f && to.z > 0.0f) && !(all[k].hat != HNone && to.y > 0.070f && to.z > -0.055f)) {      // (nor what a hat's crown covers)
                    // the hair on the skull: the refit is coarse and left patches of it inside the skin, so what should show is brought out to lie on it (not the ears)
                    const float thick = std::min(Maker(all[k]).hairThick(p), all[k].hat == HNone ? 1.0f : 0.0020f);      // (under a hat it lies close)
                    const Vec3 way = facing[static_cast<std::size_t>(c)];
                    const float off = dot(to - head->at[static_cast<std::size_t>(c)], way), least = std::min(thick, 0.0045f);
                    if (thick > 0.0005f && off < least && off > -0.020f) to = to + way * (least - off);
                }
                v.at = to + Vec3{0, N + 0.150f, -0.012f};
                if (c >= 0) v.corner = static_cast<std::uint16_t>(c + 1);
            }
            hairdoOn(b, static_cast<int>(f), Maker(all[k]), all[k], *head, facing, near_);
            const std::uint32_t from = static_cast<std::uint32_t>(a.v.size());
            a.v.insert(a.v.end(), b.v.begin(), b.v.end());
            for (const std::uint32_t i : b.i) a.i.push_back(i + from);
            made[k].lod[f] = std::move(a), b = Mesh{};
        }
        made[k].see = 460.0f, made[k].reach[0] = 7.5f, made[k].reach[1] = 26.0f;
        folk[k].whole = keep(l, std::move(made[k]));
        if (k + 1 == all.size()) l.all.back().see = 900.0f, l.walker = folk[k];
        else (k < he ? l.men : k < villagers ? l.women : l.plain).push_back(folk[k]);
    }
}

}  // namespace lany
