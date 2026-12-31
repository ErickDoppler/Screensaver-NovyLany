// The one who shapes a person: a body, its clothes and its head as distances from their surfaces, after the sheets in docs/people (people.cpp dresses the cast with it, head.cpp lays the shared head upon it).
#pragma once

#include "world/body.hpp"
#include "world/sculpt.hpp"

namespace lany {
using namespace mc;
namespace shaping {
using namespace sculpt;

// What a stuff is woven of or worked with (kThingFrag knows them by these numbers).
enum Stuff { SLinen = 0, SChest, SCuff, SSleeve, SApronHem, SPlaid, STweed, SLeather, SFloral, SShawl, SNeck, SHide, SDots };
enum Shoe { PlainShoe, Postoly, Lychaky, LacedBoots, ButtonBoots, Tooled, RedBoots, BrownBoots };      // (the women's: world/footwear.hpp)
enum Top { Shirt, Vest, FurVest, Jacket, Coat };
// the moustaches of the atlas; ByAge: trimmed on the young, bushy in the middle years, swept and silver on the old
enum Vus { ByAge, Trimmed, Bushy, Cossack, Swept };
// the beards of the atlas (each with its own moustache, grown into it); ByWear: a short one is squared, a full one the village elder's
enum Broda { ByWear, Squared, Village, Clerical, Forked, Rounded };      // (Rounded: the priest's own, short of the village beard)
enum Hat { HNone, HCap, HPeaked, HFelt, HKerchief, HUnderChin, HKnitted, HPriest };
enum Hairdo { NoDo, TwoBraids, Wreath, Crown, Tucked,      // the women's ways of wearing it (world/hairdo.hpp),
    Polka, Bowl, DeepBowl, Oseledets, Zaporozhets, Wave, Curly, Elder };      // and the men's (a man with none set wears it parted: Polka)
enum Beard { Clean, Stubble, Short, Full };

inline const Vec3 kLinen{0.375f, 0.318f, 0.232f}, kBoots{0.034f, 0.024f, 0.018f}, kBelt{0.075f, 0.036f, 0.018f}, kCream{0.385f, 0.318f, 0.215f}, kBrass{0.36f, 0.24f, 0.09f};
inline const Vec3 kDarkHair{0.030f, 0.020f, 0.014f}, kBrown{0.070f, 0.042f, 0.024f}, kFair{0.105f, 0.066f, 0.037f}, kGrey{0.20f, 0.185f, 0.165f}, kWhite{0.46f, 0.44f, 0.41f};

struct Who {
    bool she = false;
    float age = 0.4f, stout = 1.0f;                 // 0 young .. 1 old; how broad
    Vec3 skin{0.47f, 0.262f, 0.176f}, hair = kBrown, eyes{0.10f, 0.085f, 0.055f};
    float nose = 1.0f, jaw = 1.0f, cheeks = 1.0f;
    bool moustache = false, glasses = false;
    Beard beard = Clean;
    Hat hat = HNone; Vec3 hatC{0.052f, 0.045f, 0.038f}; int hatStuff = STweed;
    int shirt = SChest; Vec3 shirtC = kLinen; bool rolled = false, tunic = false, tie = false;
    Top top = Shirt; Vec3 topC{0.046f, 0.035f, 0.027f}; bool open = true; float coatTo = 0.45f;
    Vec3 trousers{0.050f, 0.039f, 0.030f}; bool shoes = false, wraps = false; Vec3 boots = kBoots;
    Vec3 skirt{0.018f, 0.023f, 0.038f}; int skirtStuff = SPlaid;
    int apron = 0; Vec3 apronC{0.300f, 0.243f, 0.165f}; int apronStuff = SApronHem;      // 1: from the waist, 2: with a bib
    bool belt = false, sash = false, beads = false, satchel = false, shawl = false, gloves = false;
    Vec3 shawlC{0.060f, 0.038f, 0.026f};
    int shoe = PlainShoe;
    float child = 0.0f, tall = 0.0f;                 // of the years of a small one; how tall exactly, in metres
    bool cross = false, pouches = false;
    bool tools = false;      // a hammer and pliers through the belt
    int holds = 0;           // 1: a book and a string of beads; 2: a meter with its leads
    Hairdo hairdo = NoDo;
    Vus vus = ByAge;
    Broda broda = ByWear;
};

struct Ring { float y, x, z, at; };
inline const std::vector<Ring> kMan = {{-0.20f, 0.156f, 0.116f, 0.0f}, {-0.06f, 0.166f, 0.122f, 0.004f}, {0.06f, 0.153f, 0.112f, -0.002f}, {0.16f, 0.153f, 0.112f, -0.006f}, {0.30f, 0.173f, 0.122f, -0.010f}, {0.41f, 0.166f, 0.104f, -0.004f}, {0.475f, 0.142f, 0.083f, 0.004f}, {0.525f, 0.084f, 0.066f, 0.008f}, {0.56f, 0.060f, 0.058f, 0.008f}, {0.61f, 0.056f, 0.056f, 0.008f}};
inline const std::vector<Ring> kWoman = {{-0.20f, 0.165f, 0.122f, 0.006f}, {-0.06f, 0.170f, 0.124f, 0.008f}, {0.05f, 0.145f, 0.106f, 0.0f}, {0.13f, 0.133f, 0.099f, 0.0f}, {0.27f, 0.150f, 0.124f, -0.022f}, {0.36f, 0.149f, 0.106f, -0.012f}, {0.435f, 0.124f, 0.077f, 0.0f}, {0.49f, 0.080f, 0.061f, 0.007f}, {0.58f, 0.047f, 0.048f, 0.009f}};

struct Maker {
    Who w;
    Folk f;
    Xf bind[kTrue], foreBack;
    Vec3 sh, el, wr;              // the right arm; the left is its likeness in a glass
    float H, N;                   // the hips', the neck's height
    std::array<float, 6> sleeveR{};
    int form = 0;

    explicit Maker(const Who& who) : w(who) {
        f.hip = w.she ? 0.90f : 0.92f, f.shoulder = w.she ? 0.408f : 0.447f, f.wide = w.she ? 0.150f : 0.178f * (0.6f + 0.4f * w.stout), f.neck = w.she ? 0.515f : 0.538f, f.hipWide = w.she ? 0.086f : 0.098f;
        bonesOf(f, bindPose(f), bind);
        H = f.hip, N = f.hip + f.neck;
        sh = bind[BArmR].o, el = bind[BForeR].o, foreBack = undo(bind[BForeR]), wr = bind[BForeR].point({0, -0.245f, 0});
        const bool thick = w.top == Coat || w.top == Jacket;
        sleeveR = w.she ? std::array<float, 6>{0.039f, 0.054f, 0.049f, 0.046f, 0.048f, 0.030f} : thick ? std::array<float, 6>{0.063f, 0.066f, 0.057f, 0.053f, 0.047f, 0.042f} : std::array<float, 6>{0.042f, 0.055f, 0.049f, 0.046f, 0.040f, 0.032f};      // (narrow at the very top: no knob on the shoulder)
    }

    // ---- measures ----
    float torso(Vec3 p) const {
        const std::vector<Ring>& r = w.she ? kWoman : kMan;
        const float y = p.y - H;
        std::size_t k = 1;
        while (k + 2 < r.size() && r[k].y < y) ++k;
        const Ring &a = r[k > 1 ? k - 2 : 0], &b = r[k - 1], &c = r[k], &d = r[std::min(k + 1, r.size() - 1)];
        const float t = clampf((y - b.y) / (c.y - b.y), 0.0f, 1.0f);
        const auto curve = [t](float a_, float b_, float c_, float d_) { return b_ + 0.5f * t * (c_ - a_ + t * (2.0f * a_ - 5.0f * b_ + 4.0f * c_ - d_ + t * (3.0f * (b_ - c_) + d_ - a_))); };
        const float low = smoothstep(0.42f, 0.10f, y), belly = low * w.age * (w.she ? 0.012f : 0.022f) * smoothstep(-0.12f, 0.02f, y);
        const float rx = curve(a.x, b.x, c.x, d.x) * lerp(1.0f, w.stout, smoothstep(0.54f, 0.44f, y)), rz = curve(a.z, b.z, c.z, d.z) * lerp(1.0f, w.stout, low) + belly, zc = curve(a.at, b.at, c.at, d.at) - belly;
        const float x = p.x / rx, z = (p.z - zc) / rz, q = std::hypot(x, z), g = std::hypot(x / rx, z / rz);
        const float round = q * (q - 1.0f) / std::max(g, 1e-4f);
        return std::max(q < 0.05f ? -0.05f : round, std::max(y - 0.63f, -0.21f - y));
    }
    // How far from the line of the right arm, and how far along it.
    float arm(Vec3 p, float& s) const {
        p.x = std::abs(p.x);
        const Vec3 d1 = el - sh, d2 = wr - el;
        const float l1 = f.armLong, l2 = length(d2), t1 = saturate(dot(p - sh, d1) / dot(d1, d1)), t2 = saturate(dot(p - el, d2) / dot(d2, d2));
        const float a = length(p - sh - d1 * t1), b = length(p - el - d2 * t2);
        if (a <= b) { s = l1 * t1; return a; }
        s = l1 + l2 * t2;
        return b;
    }
    float sleeve(Vec3 p, float more, float to = 0.535f) const {
        float s;
        const float d = arm(p, s);
        static const float at[6] = {0.0f, 0.10f, 0.25f, 0.32f, 0.46f, 0.535f};
        int k = 1;
        while (k < 5 && at[k] < s) ++k;
        const float r = lerp(sleeveR[static_cast<std::size_t>(k - 1)], sleeveR[static_cast<std::size_t>(k)], smoothstep(at[k - 1], at[k], s));
        const float bend = std::exp(-std::pow((s - 0.29f) / 0.07f, 2.0f));
        const float c = noise(p.x * 13.0f + 5.0f, p.y * 24.0f, p.z * 13.0f), rucks = (0.0035f + 0.006f * bend + (s > 0.44f ? 0.003f : 0.0f)) * (1.0f - std::abs(2.0f * c - 1.0f)) * 1.6f - 0.004f;
        return -join(-(d - r - rucks - more), -(s - to), 0.007f);      // (the cuff rounded over, not sawn off)
    }
    float drape(Vec3 p, float much) const {      // the folds a cloth falls into by its own weight
        const float a = noise(p.x * 15.0f, p.y * 5.0f + 3.0f, p.z * 15.0f), b = noise(p.x * 11.0f + 7.0f, p.y * 19.0f, p.z * 11.0f);
        return much * (1.2f * (1.0f - std::abs(2.0f * a - 1.0f)) + 0.7f * (1.0f - std::abs(2.0f * b - 1.0f)) - 0.8f);
    }
    float shirtAt(Vec3 p) const {
        const float to = w.rolled ? 0.265f : 0.535f;
        float body = torso(p) - 0.013f - (w.she ? 0.004f : 0.009f) * smoothstep(N - 0.045f, N - 0.005f, p.y) - drape(p, w.she ? 0.006f : 0.005f) - (w.she ? 0.010f * std::exp(-std::pow((p.y - H - 0.10f) / 0.05f, 2.0f)) : 0.0f);
        if (w.tunic) body = std::max(join(body, hem(p, 0.170f, 0.198f, H - 0.21f, 0.35f), 0.03f), H - 0.20f - p.y);
        else body = std::max(body, H + (w.she ? 0.025f : -0.06f) - p.y);      // (a woman's ends under the band of her skirt, not through it)
        float d = join(body, sleeve(p, w.rolled ? 0.004f + 0.009f * smoothstep(0.19f, 0.215f, armS(p)) : 0.0f, to), 0.05f);
        // the neck: a low band, open in front
        const float open = p.z < 0.0f ? (w.tie ? 1.0f : 0.010f * smoothstep(H + 0.42f, H + 0.54f, p.y) + 0.0012f - std::max(std::abs(p.x), (w.she ? 0.40f : 0.34f) - (p.y - H))) : -1.0f;
        // (cut with a rounded edge: a flat lid stood about the neck)
        d = -join(-d, -(p.y - (N + 0.016f * w.child + (w.she ? -0.008f : 0.008f) + (w.she ? 0.24f : 0.12f) * p.z + 0.016f * smoothstep(0.0f, 0.05f, p.z))), 0.011f);      // (higher behind, where the back's slope rises to the neck)      // (the band stands about the foot of the neck)
        return w.tie ? d : cut(d, -open, 0.004f);
    }
    float armS(Vec3 p) const { float s; arm(p, s); return s; }
    // What hangs from the waist: a cone in folds.
    float hem(Vec3 p, float top, float low, float y1, float deep) const {
        const float t = clampf((H + 0.06f - p.y) / (H + 0.06f - y1), 0.0f, 1.0f), a = std::atan2(p.x, -p.z);
        const float e = t * deep * (0.050f * std::sin(a * 11.0f + 1.4f * std::sin(a * 3.0f) + 0.6f * t) + 0.030f * std::sin(a * 6.0f + 1.0f) + 0.022f * std::sin(a * 19.0f + 2.0f * t));
        const float r = lerp(top, low, std::pow(t, 0.82f)) * (1.0f + e);
        const float q = std::hypot(p.x, (p.z - 0.004f) / 0.86f);
        return std::max((q - r) * 0.86f, std::max(y1 - p.y + 0.012f * e * 10.0f, p.y - H - 0.08f));
    }
    float skirtAt(Vec3 p) const { return hem(p, 0.152f * w.stout, 0.285f * w.stout, 0.30f, 1.15f); }
    float vestAt(Vec3 p) const {
        const float fat = w.top == FurVest ? 0.020f : 0.011f, y = p.y - H, x = std::abs(p.x);
        const float d = shirtAt(p) - fat;
        return both(join(d, std::max(torso(p) - 0.024f - fat, std::max(0.0f, std::abs(y - 0.10f) - 0.2f)), 0.02f), vestCut(p, x, y), 0.010f);
    }
    float vestCut(Vec3 p, float x, float y) const {
        const float low = (p.z < 0.0f ? -0.085f + 0.35f * std::min(x, 0.10f) - 0.02f : -0.075f) - (w.top == FurVest ? 0.03f : 0.0f);
        const float gap = w.open ? lerp(0.052f, 0.066f, saturate(y / 0.4f)) : lerp(0.004f, 0.085f, smoothstep(w.she ? 0.10f : 0.18f, 0.52f, y));
        const float hole = -ell(Vec3{x, y, p.z} - Vec3{(w.she ? 0.222f : 0.252f), f.shoulder - 0.075f, 0}, {0.088f, 0.165f, 0.30f});
        return std::max({low - y, p.z < 0.01f ? gap - x : -1.0f, y > 0.15f ? hole : -1.0f, y > 0.30f ? (w.she ? 0.086f : 0.093f) - std::hypot(p.x, p.z - 0.006f) : -1.0f, y - f.neck + (w.she ? 0.010f : 0.002f), x - (w.she ? 0.150f : 0.176f)});
    }
    float coatAt(Vec3 p) const {
        const float y = p.y - H, x = std::abs(p.x), to = w.coatTo, t = saturate((H - p.y) / std::max(H - to, 0.1f));
        const float lower = hem(p, 0.182f * w.stout, lerp(0.192f, 0.262f, smoothstep(0.15f, 0.55f, H - to)) * w.stout, to, 0.62f);
        float d = join(std::max(torso(p) - 0.031f - drape(p, 0.0055f), -0.12f - y), std::max(lower, y - 0.06f), 0.045f);
        d = join(d, sleeve(p, w.cross ? 0.022f * smoothstep(0.16f, 0.50f, armS(p)) : 0.0f), 0.055f);      // (a cassock's sleeves widen to the wrist)
        const float gap = w.open ? 0.040f + 0.030f * t + 0.03f * smoothstep(0.2f, 0.5f, y) : std::max(0.070f * smoothstep(0.24f, 0.50f, y), 0.05f * t * t);
        if (w.cross) return std::max(d, y - f.neck - 0.012f);
        const float front = p.z < 0.0f ? gap - x : -1.0f, vent = p.z > 0.0f && y < -0.10f ? 0.004f + 0.012f * t - x : -1.0f;
        return std::max({d, front, vent, y - f.neck + 0.030f});
    }
    float collarAt(Vec3 p) const {      // turned down about the neck, and its lapels
        const float y = p.y - H, x = std::abs(p.x), base = torso(p);
        const float ring = std::max({base - 0.047f + 0.25f * std::abs(y - f.neck + 0.045f), f.neck - 0.085f - 0.16f * std::max(-p.z, 0.0f) * 3.0f - y, y - f.neck - 0.022f - 0.16f * p.z, p.z < 0.0f ? 0.030f - x : -1.0f, -(base - 0.012f)});
        const float in = 0.026f + 0.034f * smoothstep(0.22f, 0.48f, y) + (w.open ? 0.012f : 0.0f);
        const float lapel = std::max({coatAt(p) - 0.0075f, std::max(torso(p) - 0.044f, -(torso(p) - 0.018f)), p.z, in - x, x - in - 0.075f * smoothstep(0.20f, 0.44f, y), 0.21f - y, y - 0.455f + 0.10f * std::abs(x - 0.09f)});
        return std::min(ring, lapel);
    }
    float outer(Vec3 p) const { return w.top == Coat || w.top == Jacket ? std::min(coatAt(p), shirtAt(p)) : w.top != Shirt ? std::min(vestAt(p), shirtAt(p)) : shirtAt(p); }
    float legs(Vec3 p) const {
        const float x = std::abs(p.x), hw = f.hipWide;
        const Vec3 q{x, p.y, p.z};
        const float knee = std::exp(-std::pow((p.y - 0.48f) / 0.08f, 2.0f)), end = w.shoes ? 0.075f : 0.335f;
        const float c = noise(x * 14.0f, p.y * 26.0f, p.z * 14.0f), rucks = (0.003f + 0.004f * knee + (w.shoes ? 0.005f * smoothstep(0.22f, 0.10f, p.y) : 0.009f * smoothstep(0.46f, 0.37f, p.y))) * (1.4f * (1.0f - std::abs(2.0f * c - 1.0f)) - 0.4f);
        const float up = cap(q, {hw * 0.93f, H - 0.07f, 0.002f}, {hw, 0.48f, -0.004f}, 0.092f * w.stout, 0.071f), down = cap(q, {hw, 0.48f, -0.004f}, {hw, end, 0.008f}, 0.071f, w.shoes ? 0.057f : 0.073f);
        float d = join(up, down, 0.03f) - rucks;
        d = join(d, std::max({torso(p) - 0.010f, p.y - H - 0.045f, H - 0.075f - p.y}), 0.045f);
        return std::max({d, end - p.y, H - 0.13f < p.y ? -1.0f : 0.003f - x});
    }
    float shin(Vec3 p) const { const Vec3 q{std::abs(p.x), p.y, p.z}; return std::max(cap(q, {f.hipWide, 0.56f, 0.0f}, {f.hipWide, 0.06f, 0.012f}, 0.056f, 0.040f), p.y - 0.60f); }
#include "world/footwear.hpp"
    float feet(Vec3 p) const {
        if (w.shoe != PlainShoe) return womanFoot(p);
        const float s = p.x < 0.0f ? -1.0f : 1.0f, x0 = p.x * s - f.hipWide, a = 0.13f, x = x0 * std::cos(a) + (p.z - 0.01f) * std::sin(a), z = (p.z - 0.01f) * std::cos(a) - x0 * std::sin(a);
        const Vec3 q{x, p.y, z};
        const float big = w.she ? 0.90f : 1.0f;
        float foot = join(ell(q - Vec3{0.003f, 0.040f, -0.085f}, Vec3{0.047f, 0.040f, 0.108f} * big), ell(q - Vec3{0, 0.045f, 0.025f}, Vec3{0.038f, 0.048f, 0.052f} * big), 0.03f);
        foot = join(foot, cap(q, {0, 0.055f, -0.025f}, {0, 0.115f, 0.0f}, 0.040f, 0.040f), 0.03f);
        const float sole = std::max(foot - 0.0045f, p.y - 0.017f);
        if (!w.shoes) {
            const float r = smoothstep(0.07f, 0.15f, p.y) * smoothstep(0.27f, 0.17f, p.y);
            const float shaft = cap({x0, p.y, p.z}, {0, 0.115f, 0.010f}, {0, 0.352f, 0.012f}, 0.045f, 0.060f) - 0.0032f * r * std::sin(p.y * 118.0f + p.z * 26.0f + 2.0f * std::sin(x0 * 40.0f));
            foot = join(foot, std::max(shaft, p.y - 0.372f), 0.035f);
        } else foot = std::max(foot, p.y - (w.wraps ? 0.075f : 0.105f));
        return std::max(std::min(foot, sole), 0.0005f - p.y);
    }

    // ---- the head: about its own middle, looking along -z ----
    Vec3 inHead(Vec3 p) const { return p - Vec3{0, N + 0.150f, -0.012f}; }
    // The lips: how far they stand out there, and how much of their colour lies on the place.
    static constexpr float kMouth = -0.0605f;
    struct Lips { float wide, line, up, low; };
    Lips lipsAt(float x) const {      // how wide the mouth is; at x, where its line lies, how high each lip is
        const float girl = w.she ? 1.0f : 0.0f, wide = 0.0250f - 0.0045f * w.child - 0.0008f * girl, s = x / wide, full = lerp(1.0f, 0.62f, w.age) * (1.0f + 0.13f * girl), out = saturate(1.0f - s * s);
        return {wide, kMouth - 0.0006f * std::exp(-std::pow(x / 0.0045f, 2.0f)) + 0.0005f * std::exp(-std::pow((x - 0.0110f) / 0.0055f, 2.0f)) - 0.0003f * s * s,
                full * (0.0068f * std::pow(saturate(1.0f - std::pow(s, 1.45f)), 0.95f) + (s < 1.0f ? 0.0007f * std::exp(-std::pow((x - 0.0060f) / 0.0035f, 2.0f)) - 0.0011f * std::exp(-std::pow(x / 0.0030f, 2.0f)) : 0.0f)), 0.0084f * full * std::pow(out, 0.80f)};
    }
    float lipAt(Vec3 h, float& red) const {
        const float x = std::abs(h.x), girl = w.she ? 1.0f : 0.0f, wide = 0.0250f - 0.0045f * w.child - 0.0008f * girl, s = x / wide, full = lerp(1.0f, 0.62f, w.age) * (1.0f + 0.13f * girl);
        const float line = kMouth - 0.0006f * std::exp(-std::pow(x / 0.0045f, 2.0f)) + 0.0005f * std::exp(-std::pow((x - 0.0110f) / 0.0055f, 2.0f)) - 0.0003f * s * s;
        const float out = saturate(1.0f - s * s), up = full * (0.0068f * std::pow(saturate(1.0f - std::pow(s, 1.45f)), 0.95f) + 0.0007f * std::exp(-std::pow((x - 0.0060f) / 0.0035f, 2.0f)) - 0.0011f * std::exp(-std::pow(x / 0.0030f, 2.0f))), low = 0.0084f * full * std::pow(out, 0.80f), y = h.y - line;
        red = 0.0f;
        float high = -0.0016f * std::exp(-std::pow(x / 0.0032f, 2.0f)) * smoothstep(-0.0400f, -0.0450f, h.y) * smoothstep(line + up - 0.001f, line + up + 0.002f, h.y) + 0.0010f * std::exp(-std::pow((x - 0.0058f) / 0.0024f, 2.0f)) * smoothstep(-0.0400f, -0.0450f, h.y) * smoothstep(line + up - 0.001f, line + up + 0.002f, h.y);      // the groove under the nose, and its two edges
        if (s < 1.0f) {
            const float v = y > 0.0f ? y / std::max(up, 1e-4f) : -y / std::max(low, 1e-4f), body = v < 1.25f ? 0.5f + 0.5f * std::cos(kPi * std::min(v / 1.25f, 1.0f)) : 0.0f;
            if (y > 0.0f) high += 0.0007f * full * std::exp(-std::pow((v - 1.0f) / 0.16f, 2.0f)) * std::pow(out, 0.5f);      // the edge of the upper lip stands as a fine ridge
            high += (y > 0.0f ? 0.0027f + 0.0009f * girl : 0.0040f + 0.0011f * girl) * full * body * std::pow(out, 0.6f), red = smoothstep(1.06f, 0.80f, v) * smoothstep(0.0f, 0.18f, out);
        }
        return high - 0.0024f * std::exp(-std::pow(y / 0.0011f, 2.0f)) * smoothstep(1.06f, 0.88f, s) - 0.0019f * std::exp(-(std::pow((x - wide) / 0.0030f, 2.0f) + std::pow(y / 0.0028f, 2.0f)));
    }
    // A line through given heights, smooth.
    template <std::size_t K> static float curve(const float (&k)[K][2], float y) {
        if (y <= k[0][0]) return k[0][1];
        if (y >= k[K - 1][0]) return k[K - 1][1];
        std::size_t i = 1;
        while (k[i][0] < y) ++i;
        const auto slope = [&k](std::size_t j) { return j == 0 || j + 1 == K ? 0.0f : (k[j + 1][1] - k[j - 1][1]) / (k[j + 1][0] - k[j - 1][0]); };
        const float l = k[i][0] - k[i - 1][0], t = (y - k[i - 1][0]) / l, t2 = t * t, t3 = t2 * t;
        return (2 * t3 - 3 * t2 + 1) * k[i - 1][1] + (t3 - 2 * t2 + t) * l * slope(i - 1) + (3 * t2 - 2 * t3) * k[i][1] + (t3 - t2) * l * slope(i);
    }
    // The head is one surface: at each height a rounded section, as wide, as deep and as full as a skull is there (measures of living heads, in metres from the middle of the head;
    // the chin at -0.110, the mouth at -0.0605, the base of the nose at -0.040, the pupils at 0.0095, the brows at 0.030, the crown at 0.123). The jaw is that body cut by the plane
    // of the mandible. What is soft - cheeks, brow, chin, the folds - are swellings and hollows of that surface; only the nose, the lids and the lips are joined to it.
    float skull(Vec3 h) const {
        static const float front[][2] = {{-0.125f, -0.0760f}, {-0.108f, -0.0800f}, {-0.095f, -0.0826f}, {-0.078f, -0.0833f}, {-0.0605f, -0.0862f}, {-0.040f, -0.0855f}, {-0.020f, -0.0815f}, {0.000f, -0.0785f}, {0.014f, -0.0785f}, {0.030f, -0.0835f}, {0.050f, -0.0845f}, {0.070f, -0.080f}};
        static const float wide[][2] = {{-0.125f, 0.0300f}, {-0.108f, 0.0405f}, {-0.095f, 0.0478f}, {-0.078f, 0.0535f}, {-0.060f, 0.0580f}, {-0.040f, 0.0615f}, {-0.018f, 0.0665f}, {0.002f, 0.0690f}, {0.030f, 0.0725f}, {0.055f, 0.0745f}, {0.075f, 0.0735f}};
        static const float back[][2] = {{-0.100f, 0.030f}, {-0.060f, 0.052f}, {-0.035f, 0.082f}, {-0.010f, 0.098f}, {0.030f, 0.1085f}, {0.060f, 0.108f}};
        static const float mid[][2] = {{-0.110f, -0.006f}, {-0.060f, 0.002f}, {-0.010f, 0.010f}, {0.030f, 0.020f}, {0.060f, 0.022f}};
        static const float full[][2] = {{-0.110f, 1.95f}, {-0.080f, 2.05f}, {-0.055f, 2.10f}, {-0.020f, 2.20f}, {0.010f, 2.30f}, {0.040f, 2.35f}};
        const float x = std::abs(h.x), girl = w.she ? 1.0f : 0.0f, kid = w.child, j = lerp(1.0f, w.jaw * (1.0f - 0.070f * girl) * (1.0f - 0.03f * kid), smoothstep(-0.020f, -0.075f, h.y));
        const float zc = curve(mid, h.y), W = curve(wide, h.y) * j * (1.0f + 0.03f * kid - 0.015f * girl), D = h.z < zc ? zc - curve(front, h.y) : curve(back, h.y) - zc, p = h.z < zc ? curve(full, h.y) : 2.1f;
        const float a = x / W, b = std::abs(h.z - zc) / D, v = std::pow(std::pow(a, p) + std::pow(b, p), 1.0f / p), q = std::hypot(x, h.z - zc);
        const float section = v > 0.05f ? q * (1.0f - 1.0f / v) : -0.05f;
        // the jaw's own under side, from the chin up to its corner before the ear
        const float under = (-0.1105f + 0.0030f * girl + 0.0045f * kid + 0.37f * (std::min(h.z, 0.022f) + 0.080f) - h.y) * 0.938f;
        const float low = both(section * 0.96f, under, 0.017f + 0.011f * girl + 0.006f * kid);
        const float crown = ell(h - Vec3{0, 0.0360f, 0.0125f}, {0.0755f, 0.0870f, 0.0985f});
        return h.y > 0.055f ? crown : h.y < 0.012f ? low : lerp(low, crown, smoothstep(0.012f, 0.055f, h.y));
    }
    // open: with the slit between the lids; the shared head (head.cpp) opens them itself
    float face(Vec3 h, bool open_ = true) const {
        if (h.y < -0.004f && h.y > -0.16f) h.y -= 0.0125f * w.child * smoothstep(-0.004f, -0.040f, h.y) * smoothstep(-0.16f, -0.112f, h.y);      // a child's face is short in its middle
        if (w.she && h.y < -0.074f && h.y > -0.16f) h.y -= 0.0060f * (1.0f - w.child) * smoothstep(-0.074f, -0.094f, h.y) * smoothstep(-0.16f, -0.112f, h.y);      // and a woman's below the mouth
        const float x = std::abs(h.x), old = w.age, girl = w.she ? 1.0f : 0.0f, kid = w.child, man = (1.0f - girl) * (1.0f - kid), big = 1.0f + 0.12f * kid + 0.08f * girl * (1.0f - kid), grown = 1.0f - kid;
        const Vec3 q{x, h.y, h.z};
        float d = skull(h);
        const bool before = h.z < -0.016f && h.y < 0.090f && h.y > -0.125f;
        // a swelling about a place on the surface, as wide and as high as is said
        const auto at = [&](float px, float py, float rx, float ry) { const float a = (x - px) / rx, b = (h.y - py) / ry; return std::exp(-(a * a + b * b)); };
        if (before) {
            const float in = smoothstep(-0.016f, -0.036f, h.z), thin = std::max(old - 0.35f, 0.0f) * 1.5f;
            float s = 0.0f;
            s += (0.0034f * man + 0.0008f * girl * grown) * at(0.0230f, 0.0285f, 0.0200f, 0.0085f) + 0.0014f * man * at(0.0f, 0.0270f, 0.0120f, 0.0085f);          // the ridge of the brow
            s += 0.0012f * (girl + kid) * at(0.0f, 0.0560f, 0.0360f, 0.0220f) + 0.0012f * man * at(0.0220f, 0.0600f, 0.0200f, 0.0140f);                               // the forehead is round
            s += 0.0018f * at(0.0f, 0.0600f, 0.0450f, 0.0260f);
            s -= (0.0036f + 0.0016f * thin) * at(0.0620f, 0.0330f, 0.0150f, 0.0200f);                                                                                  // the temples
            s += (0.0040f - 0.0014f * girl - 0.0012f * kid) * at(0.0560f, -0.0060f, 0.0190f, 0.0360f) + 0.0022f * at(0.0500f, -0.0520f, 0.0170f, 0.0240f);     // the face is broad before, and turns to the side late
            s += (0.0030f * w.cheeks + 0.0002f * girl) * at(0.0500f, -0.0110f, 0.0160f, 0.0120f);                                                                     // the cheekbones
            s += (0.0022f + 0.0016f * girl + 0.0036f * kid - 0.0022f * thin) * at(0.0330f, -0.0230f, 0.0150f, 0.0140f);                                               // the soft of the cheeks, before
            s += (0.0045f * kid + 0.0010f * girl - 0.0010f * man - 0.0042f * thin) * at(0.0470f, -0.0440f, 0.0150f, 0.0170f);                                         // and beside the mouth: hollow, or full
            s -= (0.0006f + 0.0020f * old) * at(0.0230f, -0.0075f, 0.0110f, 0.0050f);                                                                                  // under the inner corner of the eye
            s += 0.0013f * at(0.0f, -0.0540f, 0.0250f, 0.0180f);                                                                                                       // the teeth behind the lips
            s -= 0.0018f * at(0.0f, -0.0660f, 0.0300f, 0.0260f);                                                                                                      // mouth and chin sit back under the nose
            s += girl * grown * (0.0022f * at(0.0460f, -0.0340f, 0.0180f, 0.0180f) + 0.0026f * at(0.0460f, -0.0600f, 0.0180f, 0.0200f) + 0.0014f * at(0.0300f, -0.0840f, 0.0180f, 0.0120f));      // a woman's cheek runs full into the jaw, with no hollow and no corner
            s += 0.0011f * at(0.0455f, 0.0285f, 0.0130f, 0.0080f) - 0.0002f * at(0.0340f, -0.0065f, 0.0150f, 0.0040f);      // the pad under the brow; the hollow that rings the socket below
            s -= (0.0024f - 0.0010f * kid) * at(0.0f, -0.0775f, 0.0190f, 0.0060f);                                                                                    // the hollow under the lower lip
            s += (0.0026f - 0.0018f * girl - 0.0012f * kid) * at(0.0f, -0.0950f, 0.0150f + 0.0050f * man, 0.0110f);                                                    // the chin
            s += 0.0024f * std::max(old - 0.5f, 0.0f) * at(0.0400f, -0.0860f, 0.0110f, 0.0110f);                                                                       // what the years let down upon the jaw
            s += (0.0012f + 0.0024f * old * old) * at(0.0345f, 0.0235f - 0.0030f * old * old, 0.0130f, 0.0036f);                                                     // the fold over the upper lid
            s += 0.0020f * old * old * at(0.0310f, -0.0055f, 0.0110f, 0.0042f);                                                                                       // and what the years hang under the eye
            {   // from the wing of the nose to beside the mouth: a soft step, deeper with the years
                const Vec3 a{0.0190f, -0.0350f, 0}, b{0.0350f, -0.0680f, 0}, c = b - a, e = Vec3{x, h.y, 0} - a;
                const float t = saturate(dot(e, c) / dot(c, c)), off = length(e - c * t), k = (0.0004f + 0.0030f * old * old) * (1.0f - 0.65f * t * t) * grown;
                s -= k * std::exp(-std::pow(off / 0.0040f, 2.0f)), s += 0.8f * k * std::exp(-std::pow(length(e - c * t - Vec3{0.0062f, 0.0030f, 0}) / 0.0060f, 2.0f));
            }
            d -= s * in;
            if (h.y < 0.052f && h.z < -0.030f) {
                // the nose: one ridge from the brow to the tip, its sides falling to the cheeks, the wings, what is between them
                const float n = w.nose * (1.0f - 0.13f * girl) * (1.0f - 0.16f * kid), lie = (n - 1.0f), up = 0.0040f * kid + 0.0016f * girl * grown, out = 0.0100f * lie - 0.0060f * kid - 0.0012f * girl * grown;
                const Vec3 root{0, 0.0150f, -0.0762f}, back{0, -0.0090f, -0.0865f - 0.5f * out}, tip{0, -0.0292f + up - 0.004f * lie, -0.0988f - out};
                d = join(d, cap(h, root, back, 0.0050f, 0.0052f + 0.0006f * man), 0.009f + 0.004f * kid);
                d = join(d, cap(h, back, tip, 0.0056f + 0.0006f * man, 0.0076f * n), 0.010f);
                d = join(d, cap(q, {0.0030f, -0.0060f, -0.0790f}, {0.0075f * n, -0.0290f + up, -0.0860f}, 0.0054f, 0.0080f * n), 0.0085f + 0.0035f * kid);
                d = join(d, ell(q - Vec3{0.0118f * n, -0.0325f + up, -0.0900f - 0.3f * out}, Vec3{0.0053f, 0.0066f, 0.0092f} * n), 0.0048f);
                d = join(d, cap(h, {0, -0.0338f + up, -0.0995f - out}, {0, -0.0348f + up * 0.6f, -0.0888f}, 0.0030f, 0.0032f), 0.0045f);
                d = cut(d, ell(q - Vec3{0.0066f * n, -0.0364f + up, -0.0940f - 0.5f * out}, {0.0030f, 0.0040f, 0.0064f}), 0.0028f);
                if (h.y < -0.030f && h.y > -0.092f && h.z < -0.045f) { float red; d -= lipAt(h, red); }
                // the lids, as thick as lids are, about the ball; the slit between them: highest toward the nose above, lowest away from it below
                const Vec3 e = q - Vec3{0.0315f, 0.0095f, -0.0652f};
                const float tilt = e.y - (0.085f - 0.05f * old) * e.x, hood = old * old;
                d = join(d, length(e) - 0.0134f * big, lerp(0.0042f, 0.0090f, smoothstep(0.002f, -0.008f, e.y)));
                if (open_) {
                const float half = 0.0143f * (0.5f + 0.5f * big), u = (e.x + 0.0016f) / half, v = (e.x - 0.0022f) / half, ends = saturate((half - std::abs(e.x)) / 0.0050f);
                const float high = (0.0047f - 0.0013f * hood) * big * std::pow(saturate(1.0f - u * u), 0.62f), below = 0.0051f * big * std::pow(saturate(1.0f - v * v), 0.80f), open = std::sqrt(ends);
                d = cut(d, std::max({tilt - high * open, -below * open - tilt, std::abs(e.x) - half, e.z}), 0.0016f);
                d = cut(d, length(e - Vec3{-0.0142f, -0.0014f, -0.0066f}) - 0.0015f, 0.003f);                                                       // the inner corner
                }
            }
            // what the years draw
            if (old > 0.25f) {
                const float much = (old - 0.2f) * (0.7f + 0.3f * man);
                d += 0.00055f * much * std::pow(0.5f + 0.5f * std::sin(h.y * 610.0f + 2.5f * std::sin(h.x * 55.0f + 1.0f)), 4.0f) * smoothstep(0.040f, 0.050f, h.y) * smoothstep(0.078f, 0.066f, h.y) * smoothstep(0.046f, 0.022f, x);
                d += 0.00060f * much * std::pow(0.5f + 0.5f * std::sin((h.y - 0.0095f - 0.35f * (x - 0.050f)) * 780.0f), 4.0f) * smoothstep(0.047f, 0.054f, x) * smoothstep(0.068f, 0.060f, x) * smoothstep(0.018f, 0.009f, std::abs(h.y - 0.007f)) * smoothstep(-0.02f, -0.04f, h.z);
            }
        }
        // the neck: its muscles from behind the ears down to the pit of the throat
        const float nr = lerp(w.she ? 0.0535f : 0.0580f * (0.8f + 0.2f * w.stout), 0.0420f, kid);
        float neck = cap(h, {0, -0.235f, 0.018f}, {0, -0.050f, 0.024f}, nr * 1.22f, nr);
        neck = join(neck, cap(q, {0.014f, -0.215f, -0.030f}, {0.054f, -0.045f, 0.030f}, 0.0090f, 0.0105f), 0.018f);
        if (man > 0.0f) neck = join(neck, ell(h - Vec3{0, -0.142f, -0.030f}, {0.0085f, 0.0140f, 0.0090f}), 0.014f);
        if (h.y < -0.10f) neck = join(neck, std::max(torso(h + Vec3{0, N + 0.150f, -0.012f}) + 0.001f, h.y + 0.182f), 0.045f);
        return join(d, neck, 0.016f + 0.008f * old * grown);
    }
    // An ear: a shallow bowl in a plane that stands off the skull behind; a rolled rim, a second fold within it, the hollow, the little flap before it, and the lobe.
    float ear(Vec3 h) const {
        const float big = 0.91f + 0.10f * w.age;
        const Vec3 r = (Vec3{std::abs(h.x), h.y, h.z} - Vec3{0.0755f, 0.0010f, 0.0180f}) * (1.0f / big);
        constexpr float F = 0.33f, B = 0.20f;       // how far it stands off, how far it leans back
        const float z1 = r.z * std::cos(B) - r.y * std::sin(B), v = r.y * std::cos(B) + r.z * std::sin(B), u = z1 * std::cos(F) + r.x * std::sin(F), o = r.x * std::cos(F) - z1 * std::sin(F);
        const auto egg = [v, u](float k, float du, float dv) { const float y = v - dv, half = (0.0168f + 0.13f * std::clamp(y, -0.034f, 0.026f)) * k, q = std::hypot((u - du) / half, y / (0.0305f * k)); return (q - 1.0f) * std::min(half, 0.0305f * k) * 0.9f; };
        const float out = egg(1.0f, 0.0f, 0.0f);
        const float bowl = -0.0078f * std::exp(-(std::pow((u + 0.0025f) / 0.0078f, 2.0f) + std::pow((v + 0.0045f) / 0.0100f, 2.0f))) + 0.0022f * smoothstep(-0.006f, 0.012f, u);
        float d = std::max(std::abs(o - bowl) - 0.0017f, out + 0.001f) * 0.85f;
        const float a = std::atan2(v, -u);          // 0 forward, a quarter turn up
        const float along = v > 0.0f || u > 0.0f ? 1.0f : 0.0f, rim = 0.0031f * (0.72f + 0.28f * smoothstep(-0.020f, 0.012f, v)) * along * smoothstep(-0.028f, -0.018f, v);
        if (rim > 0.0005f) d = join(d, std::hypot(out + 0.0024f, o - bowl - 0.0022f) - rim, 0.0022f);
        d = join(d, cap({u, v, o}, {-0.0128f, 0.0070f, 0.0012f}, {-0.0035f, 0.0010f, -0.0030f}, 0.0027f, 0.0015f), 0.0025f);                       // the rim's root, running into the hollow
        const float in = egg(0.63f, 0.0005f, -0.0010f), back = smoothstep(-0.0060f, 0.0015f, u) * smoothstep(-0.0215f, -0.0140f, v) * smoothstep(0.0245f, 0.0130f, v);
        if (back > 0.05f) d = join(d, std::hypot(in, o - bowl - 0.0010f) - 0.0029f * back, 0.0030f);
        d = join(d, ell(Vec3{u, v, o} - Vec3{-0.0112f, -0.0060f, 0.0012f}, {0.0046f, 0.0064f, 0.0032f}), 0.0030f);
        d = join(d, ell(Vec3{u, v, o} - Vec3{0.0010f, -0.0160f, 0.0012f}, {0.0050f, 0.0036f, 0.0030f}), 0.0035f);
        d = join(d, ell(Vec3{u, v, o} - Vec3{-0.0035f, -0.0262f, 0.0006f}, {0.0082f, 0.0088f, 0.0034f}), 0.0055f);
        (void)a;
        return d * big;
    }
    // Where the hair begins, from the forehead round over the ear to the nape: by how far back a place is, the height at which hair shows.
    // Laid out on the head as drawn (ears at z 0.010 .. 0.037, their tops at y 0.008) and carried back by the refit into the measure hair is shaped in.
    // Hair greys strand by strand: the first pale one about forty, all of it by sixty-five. (The years as the village counts them.)
    float years() const { return w.child > 0.5f ? 8.0f : 18.0f + 62.0f * w.age; }
    float greyness() const { return std::pow(smoothstep(38.0f, 65.0f, years()), 1.4f); }
    Vec3 strand(float key) const {
        const bool given = w.hair.x >= kGrey.x * 0.9f;      // (someone set down as grey or white: the colour it once was is taken to be brown)
        const float s = std::sin(key * 12.9898f) * 43758.55f;
        return s - std::floor(s) < greyness() ? (w.age > 0.9f || w.hair.x > 0.3f ? kWhite : kGrey) : given ? kBrown : w.hair;
    }
    // where many strands lie too close to tell apart (a beard, a plait), the pale ones only salt the colour
    Vec3 salted(float key) const {
        const Vec3 was = w.hair.x >= kGrey.x * 0.9f ? kBrown : w.hair, pale = w.age > 0.9f || w.hair.x > 0.3f ? kWhite : kGrey;
        const float s = std::sin(key * 12.9898f) * 43758.55f, g = greyness();
        return lerp(was, pale, saturate(g >= 0.999f ? 1.0f : g * (0.5f + (s - std::floor(s)))));
    }
    Hairdo style() const { return w.she || w.hairdo != NoDo ? w.hairdo : Polka; }
    float hairLine(float z) const {
        // the bowl cut goes even round the head; curls and an elder's hair come down over the ears
        static const float bowl[13][2] = {{-0.079f, 0.039f}, {-0.061f, 0.037f}, {-0.039f, 0.026f}, {-0.022f, 0.012f}, {-0.010f, 0.001f}, {0.000f, -0.001f}, {0.008f, 0.001f},
            {0.017f, 0.005f}, {0.028f, 0.003f}, {0.038f, -0.006f}, {0.048f, -0.015f}, {0.074f, -0.021f}, {0.094f, -0.023f}};
        static const float loose[13][2] = {{-0.080f, 0.059f}, {-0.062f, 0.054f}, {-0.039f, 0.038f}, {-0.023f, 0.016f}, {-0.010f, -0.003f}, {0.001f, -0.010f}, {0.008f, -0.006f},
            {0.017f, -0.003f}, {0.028f, -0.008f}, {0.038f, -0.019f}, {0.049f, -0.030f}, {0.075f, -0.043f}, {0.095f, -0.045f}};
        // a woman's is parted and drawn back: a rounder forehead, over the tops of the ears, no locks before them
        static const float drawn[13][2] = {{-0.081f, 0.063f}, {-0.062f, 0.061f}, {-0.042f, 0.046f}, {-0.025f, 0.031f}, {-0.011f, 0.018f}, {0.000f, 0.013f}, {0.008f, 0.014f},
            {0.017f, 0.017f}, {0.029f, 0.014f}, {0.038f, -0.004f}, {0.049f, -0.026f}, {0.075f, -0.043f}, {0.095f, -0.045f}};
        static const float at[13][2] = {{-0.081f, 0.067f}, {-0.064f, 0.067f}, {-0.040f, 0.054f}, {-0.023f, 0.037f}, {-0.011f, -0.004f}, {0.000f, -0.006f}, {0.006f, 0.017f},
            {0.018f, 0.021f}, {0.031f, 0.017f}, {0.039f, 0.001f}, {0.049f, -0.024f}, {0.075f, -0.043f}, {0.095f, -0.045f}};
        int k = 0;
        const Hairdo c = style();
        const auto& use = w.she ? drawn : c == Bowl || c == DeepBowl ? bowl : c == Curly || c == Elder ? loose : at;
        while (k < 11 && z > use[k + 1][0]) ++k;
        const float y = lerp(use[k][1], use[k + 1][1], saturate((z - use[k][0]) / (use[k + 1][0] - use[k][0])));
        if (!w.she && (c == Bowl || c == DeepBowl)) return y - 0.003f + (c == DeepBowl ? 0.014f * smoothstep(-0.064f, -0.022f, z) : 0.0f);      // (cut off sharp; the deeper one above the ears, the nape bare)
        const float down = c == Elder ? -0.028f * smoothstep(0.030f, 0.070f, z) : 0.0f;
        return y - 0.013f + down + 0.007f * w.age * smoothstep(-0.020f, -0.060f, z);      // (the hair itself thins out to nothing below this; an old forehead is higher)
    }
    float hairThick(Vec3 h) const {      // how thick the hair stands there; below nought: none
        const float x = std::abs(h.x), strand = noise(h.x * 260.0f, h.y * 45.0f, h.z * 130.0f) - 0.5f;
        float t = -0.02f;
        const auto more = [&t](float a) { t = std::max(t, a); };
        {   // on the head
            float line = hairLine(h.z);
            if (w.she && h.z < -0.030f) line += 0.016f * std::max(1.0f - x / 0.026f, 0.0f) - 0.011f * smoothstep(0.014f, 0.048f, x);      // (drawn aside from the parting: the forehead comes to a point)
            const float in = smoothstep(-0.003f, 0.030f, h.y - line);
            if (w.she) {      // smooth, and parted down the middle
                const float part = h.y > 0.045f && (h.z < 0.040f || w.hairdo == TwoBraids) ? 0.0085f * std::exp(-std::pow(h.x / 0.0042f, 2.0f)) : 0.0f;      // (and down the back too, between two plaits)
                const float full = w.hat == HNone ? 0.0185f : h.y > 0.070f && h.z > -0.055f ? 0.0120f : 0.0165f;      // (flatter under a kerchief)
                more(in > 0.0f ? -0.008f + in * (full + 0.0015f * strand) - part : -0.02f);
            } else {
                const Hairdo c = style();
                const float top = smoothstep(0.045f, 0.085f, h.y), covered = w.hat != HNone && h.y > 0.062f ? 0.55f : 1.0f;
                if (c == Bowl || c == DeepBowl) { const float edge = smoothstep(-0.003f, 0.012f, h.y - line); more(edge > 0.0f ? -0.008f + edge * (0.008f + (0.020f + 0.003f * strand) * covered) : -0.02f); }
                else if (c == Curly) { const float a = noise(h.x * 62.0f, h.y * 62.0f, h.z * 62.0f), b = noise(h.x * 30.0f + 4.0f, h.y * 30.0f, h.z * 30.0f); more(in > 0.0f ? -0.009f + in * (0.009f + (0.007f + 0.010f * a + 0.008f * b) * covered) : -0.02f); }
                else if (c == Elder) { const float a = noise(h.x * 45.0f + h.y * 20.0f, h.y * 30.0f, h.z * 24.0f); more(in > 0.0f ? -0.008f + in * (0.008f + (0.011f + 0.006f * a) * covered) : -0.02f); }
                else if (c != Oseledets && c != Zaporozhets) {      // cropped close at the sides, longer on top
                    const float wave = c == Wave ? 0.020f * std::exp(-std::pow((h.z + 0.058f) / 0.032f, 2.0f)) * top * (1.0f + 6.0f * h.x) : 0.0f;
                    const float part = h.y > 0.060f && h.z < 0.030f ? 0.0075f * std::exp(-std::pow((h.x + 0.031f) / 0.0040f, 2.0f)) : 0.0f;
                    more(in > 0.0f ? -0.008f + in * (0.0145f + (0.0075f * top + std::max(wave, 0.0f)) * covered + 0.0030f * strand) - part : -0.02f);
                }
            }
        }
        return t;
    }
    float browThick(Vec3 h) const {
        const float x = std::abs(h.x), s = (x - 0.0325f) / 0.0215f;
        if (std::abs(s) > 1.0f || h.z > -0.04f) return -0.02f;
        const float arch = w.she ? 0.0050f : 0.0036f, yb = (w.she ? 0.0322f : 0.0308f) + arch * (1.0f - 0.62f * std::pow((s - 0.25f) / 1.25f, 2.0f)) - 0.05f * std::max(x - 0.043f, 0.0f);
        const float half = (w.she ? 0.0025f : 0.0046f) * (1.0f - 0.45f * smoothstep(0.1f, 1.0f, s)) * smoothstep(1.0f, 0.80f, std::abs(s)), b = 1.0f - std::pow((h.y - yb) / std::max(half, 0.0004f), 2.0f);
        return b > 0.0f ? -0.0006f + (w.she ? 0.0012f : 0.0030f) * std::sqrt(b) + 0.0010f * (noise(h.x * 420.0f + h.y * 300.0f, h.y * 160.0f, h.z * 90.0f) - 0.5f) : -0.02f;
    }
    float hatAt(Vec3 h) const {
        const float a = std::atan2(h.x, -h.z);
        if (w.hat == HCap) {
            const Vec3 q{h.x, (h.y - 0.100f) - 0.16f * (h.z - 0.010f) + 0.010f * smoothstep(0.03f, 0.10f, std::abs(h.x)), h.z - 0.006f};
            float d = ell(q, {0.1050f, q.y > 0.0f ? 0.0420f : 0.0300f, 0.1160f});
            d += 0.0016f * std::pow(std::abs(std::cos(a * 4.0f)), 24.0f) * smoothstep(-0.005f, 0.02f, q.y) - 0.0035f * (noise(h.x * 30.0f, h.y * 30.0f, h.z * 30.0f) - 0.5f);
            d = join(d, std::max(ell(h - Vec3{0, 0.034f, 0.010f}, {0.0855f, 0.096f, 0.106f}), std::max(0.062f + 0.16f * h.z - h.y, h.y - 0.100f)), 0.010f);
            const float brim = ell({h.x, h.y - 0.0660f - 0.30f * (h.z + 0.085f) + 5.0f * h.x * h.x, h.z + 0.092f}, {0.0700f, 0.0088f, 0.0480f});
            d = join(d, brim, 0.008f);
            return join(d, length(h - Vec3{0, 0.1410f, 0.004f}) - 0.0080f, 0.004f);
        }
        if (w.hat == HPeaked) {
            float d = std::max(ell(h - Vec3{0, 0.034f, 0.010f}, {0.0870f, 0.100f, 0.1075f}), std::max(0.058f - h.y, h.y - 0.100f));
            const Vec3 q{h.x, h.y - 0.118f + 0.16f * h.z, h.z - 0.004f};
            d = join(d, disc(q, 0.1170f, 0.0190f, 0.016f), 0.018f);
            return d;
        }
        if (w.hat == HKnitted) {
            const float rib = 0.0012f * std::sin(a * 46.0f), shell = ell(h - Vec3{0, 0.040f, 0.012f}, {0.0870f, 0.1060f, 0.1070f}) + rib;
            return join(std::max(shell, 0.052f - h.y), std::max(ell(h - Vec3{0, 0.036f, 0.012f}, {0.0940f, 0.1060f, 0.1130f}) + rib, std::abs(h.y - 0.056f) - 0.017f), 0.006f);
        }
        if (w.hat == HPriest) {      // a skufia as on the priest's sheet: deep, straight-sided, flat-topped, set back on an angle
            const float z = h.z - 0.006f - 0.22f * std::max(h.y - 0.060f, 0.0f);      // (it leans back as it rises)
            const float narrow = 1.0f - 0.80f * std::max(h.y - 0.075f, 0.0f);
            const float round_ = (std::hypot(h.x / (0.0915f * narrow), z / (0.1080f * narrow)) - 1.0f) * 0.092f;
            const float top = h.y - (0.133f - 0.24f * h.z);
            const float wall = std::min(std::max(round_, top), 0.0f) + std::hypot(std::max(round_ + 0.010f, 0.0f), std::max(top + 0.010f, 0.0f)) - 0.010f;
            return std::max(wall, 0.027f - 0.34f * h.z - h.y);      // the lower edge: half down the forehead, to the ears, lower behind
        }
        if (w.hat == HFelt) {
            const float dent = 0.012f * std::exp(-std::pow(h.x / 0.020f, 2.0f)) * smoothstep(0.10f, 0.15f, h.y);
            float d = ell(h - Vec3{0, 0.080f, 0.008f}, {0.0890f, 0.0880f, 0.1040f}) + dent;
            const float r = std::hypot(h.x, h.z), wave = 0.010f * std::cos(a * 2.0f) - 0.012f * smoothstep(0.09f, 0.17f, r);
            return join(std::max(d, 0.050f - h.y), disc({h.x, h.y - 0.058f - wave, h.z - 0.004f}, 0.1680f, 0.0042f, 0.003f), 0.012f);
        }
        const float ruck = 0.0040f * (1.0f - std::abs(2.0f * noise(h.x * 26.0f + h.z * 12.0f, h.y * 26.0f - h.z * 22.0f, h.z * 12.0f) - 1.0f));
        if (w.hat == HKerchief) {
            const float line = lerp(0.101f, -0.082f, smoothstep(-0.074f, 0.056f, h.z));
            float d = join(ell(h - Vec3{0, 0.036f, 0.012f}, {0.0870f, 0.0975f, 0.1080f}), ell(h - Vec3{0, -0.004f, 0.058f}, {0.0690f, 0.080f, 0.0640f}), 0.03f) - ruck;
            d = std::max(d, (line - h.y) * 0.72f);
            d = join(d, ell(h - Vec3{0, -0.066f, 0.108f}, {0.0240f, 0.0190f, 0.0190f}), 0.012f);
            for (const float s : {-1.0f, 1.0f}) {      // its two ends
                const Vec3 u{0, -0.070f, 0.112f}, v{s * 0.050f, -0.230f, 0.128f};
                const float t = saturate(dot(h - u, v - u) / dot(v - u, v - u)), wide = 0.012f + 0.024f * std::sin(t * 2.7f);
                const Vec3 q = h - (u + (v - u) * t);
                d = join(d, std::max({std::abs(q.x) - wide, std::abs(q.z + 0.006f * std::sin(q.x * 150.0f)) - 0.0042f, std::abs(q.y) - 0.004f}), 0.005f);
            }
            return d;
        }
        // tied under the chin
        float d = join(ell(h - Vec3{0, 0.030f, 0.014f}, {0.0890f, 0.1040f, 0.1100f}), ell(h - Vec3{0, -0.075f, 0.018f}, {0.0800f, 0.070f, 0.0830f}), 0.045f) - ruck;
        d = join(d, cap(h, {0, -0.10f, 0.05f}, {0, -0.215f, 0.110f}, 0.050f, 0.012f), 0.05f);
        d = std::max(d, -0.17f - h.y - 0.4f * std::max(h.z, 0.0f));
        d = cut(d, std::max(ell(h - Vec3{0, -0.018f, -0.110f}, {0.0605f, 0.0880f, 0.0950f}), h.z + 0.012f), 0.008f);
        d = join(d, ell(h - Vec3{0, -0.122f, -0.066f}, {0.022f, 0.016f, 0.015f}), 0.012f);
        for (const float s : {-1.0f, 1.0f}) d = join(d, cap(h, {s * 0.006f, -0.128f, -0.070f}, {s * 0.026f, -0.205f, -0.086f}, 0.010f, 0.013f), 0.006f);
        return d;
    }
    // A hand to measured size (ANSUR II means, scaled to these figures): wrist to middle fingertip 0.19 m for a man and 0.175 for a woman, the palm
    // 0.088 / 0.078 across and 0.03 thick, the wrist 0.17 / 0.155 round. In the forearm's own measure: the wrist at y = -0.245, the thumb toward -z,
    // the palm turned to -x, the fingers a little curled as a hand hangs at rest.
    float handAt(Vec3 p) const {
        p.x = std::abs(p.x);
        const Vec3 q = foreBack.point(p);
        const float g = w.gloves ? 0.0030f : 0.0f, k0 = w.she ? 0.985f : 1.045f;      // (hand length then 176 and 193 mm; ANSUR II: 181 and 193)
        const Vec3 h = (q - Vec3{0.0f, -0.245f, 0.0f}) * (1.0f / k0);
        // the wrist, flatter than it is wide, running into the forearm
        const Vec3 flat{q.x * 1.35f, q.y, q.z};
        float d = cap(flat, {0, -0.150f, 0}, {0, -0.248f, 0}, w.rolled ? 0.037f : 0.033f, 0.0300f * k0) * 0.78f;
        if (w.rolled) d = join(d, cap(q, {0, 0.00f, 0}, {0, -0.17f, 0}, 0.043f, 0.0340f), 0.03f);
        // four fingers: the index next the thumb, the middle longest. The palm is their four long bones under the flesh, fanning out from the wrist:
        // a slab of one thickness had square edges and left every finger's root standing on it as a knob
        static const float len[4] = {0.070f, 0.078f, 0.073f, 0.058f}, at[4] = {-0.0290f, -0.0098f, 0.0096f, 0.0280f}, start[4] = {-0.099f, -0.103f, -0.099f, -0.091f};
        float hand = 1.0f;
        for (int k = 0; k < 4; ++k) {
            const float z = at[k], l = len[k], y = start[k], r = k == 3 ? 0.0086f : 0.0099f;
            const Vec3 root{0.0f, y, z}, wrist{0.0f, -0.008f, z * 0.50f};
            const Vec3 a{0.0f, y + 0.006f, z}, b{-0.006f, y - 0.44f * l, z * 1.04f}, c{-0.018f, y - 0.72f * l, z * 1.05f}, e{-0.030f, y - 0.92f * l, z * 1.05f};
            const float bone = cap(h, wrist, root, 0.0150f, r * 1.04f), finger = std::min({cap(h, a, b, r, r * 0.92f), cap(h, b, c, r * 0.94f, r * 0.85f), cap(h, c, e, r * 0.86f, r * 0.75f)});
            const float digit = join(bone, finger, 0.005f);
            hand = k == 0 ? digit : std::min(join(hand, bone, 0.010f), join(hand, finger, 0.0022f));      // (fused in the palm, parted beyond it)
        }
        // the thumb, lying near the forefinger as a resting one does, the pad at its root and the web between the two
        const Vec3 t0{-0.003f, -0.018f, -0.018f}, t1{-0.011f, -0.058f, -0.039f}, t2{-0.018f, -0.089f, -0.045f}, t3{-0.023f, -0.112f, -0.045f};
        hand = join(hand, cap(h, {-0.006f, -0.014f, -0.014f}, {-0.010f, -0.056f, -0.033f}, 0.0165f, 0.0125f), 0.012f);
        hand = join(hand, cap(h, t1, {-0.001f, -0.082f, -0.027f}, 0.0075f, 0.0065f), 0.012f);
        hand = join(hand, std::min({cap(h, t0, t1, 0.0145f, 0.0118f), cap(h, t1, t2, 0.0118f, 0.0102f), cap(h, t2, t3, 0.0102f, 0.0080f)}), 0.007f);
        d = join(d, hand * k0, 0.012f);
        return d - g + 0.0005f * noise(q.x * 120.0f, q.y * 60.0f, q.z * 120.0f);
    }

    // ---- which bones each place hangs on ----
    Weights weigh(Vec3 p, bool loose, int only = -1) const {
        Weights r;
        if (only >= 0) { r.bone[0] = static_cast<std::uint8_t>(only); return r; }
        float much[kTrue] = {};
        const float x = std::abs(p.x);
        const int side = p.x > 0.0f ? 1 : 0;
        // the arm
        const Vec3 q{x, p.y, p.z}, dir = normalize(el - sh);
        const float t = dot(q - sh, dir);
        float s;
        const float off = arm(p, s), beyond = smoothstep(0.42f, 0.30f, t);
        (void)beyond;
        const float wa = smoothstep(-0.055f, 0.075f, t) * smoothstep(0.128f, 0.088f, off) * smoothstep(0.115f, 0.185f, x);
        const float e = smoothstep(f.armLong - 0.055f, f.armLong + 0.055f, dot(q - sh, dir) > f.armLong ? f.armLong + dot(q - el, normalize(wr - el)) : t);
        much[BArmL + side] += wa * (1.0f - e), much[BForeL + side] += wa * e;
        const float left = 1.0f - wa;
        const float head = x < 0.12f ? smoothstep(N - 0.020f, N + 0.060f, p.y) : 0.0f, leg = smoothstep(H + 0.03f, H - 0.12f, p.y), body = smoothstep(H - 0.02f, H + 0.15f, p.y);
        much[BNeck] += left * head, much[BBody] += left * body * (1.0f - head), much[BHips] += left * std::max(1.0f - body - leg, 0.0f);
        if (leg > 0.0f) {
            const float wide = loose ? 0.17f : 0.022f, sr = smoothstep(-wide, wide, p.x), soft = loose ? 0.10f : 0.052f, k = smoothstep(0.48f + soft, 0.48f - soft, p.y), foot = loose ? 0.0f : smoothstep(0.150f, 0.075f, p.y);
            for (int b = 0; b < 2; ++b) { const float a = left * leg * (b ? sr : 1.0f - sr); much[BThighL + b] += a * (1.0f - k), much[(loose ? BHemL : BShinL) + b] += a * k * (1.0f - foot), much[BFootL + b] += a * k * foot; }
        }
        float sum = 0.0f, best[4];
        for (int n = 0; n < 4; ++n) { int m = 0; for (int b = 1; b < kTrue; ++b) if (much[b] > much[m]) m = b; r.bone[static_cast<std::size_t>(n)] = static_cast<std::uint8_t>(m), best[n] = much[m], sum += much[m], much[m] = 0.0f; }
        int rest = 255;
        for (int n = 3; n > 0; --n) { const int v = static_cast<int>(std::lround(255.0f * best[n] / std::max(sum, 1e-6f))); r.much[static_cast<std::size_t>(n)] = static_cast<std::uint8_t>(v), rest -= v; }
        r.much[0] = static_cast<std::uint8_t>(rest);
        return r;
    }
    void hang(Mesh& m, std::size_t from, int only = -1) const { for (std::size_t k = from; k < m.v.size(); ++k) { const Weights b = weigh(m.v[k].at, false, only); for (std::size_t e = 0; e < 4; ++e) m.v[k].bone[e] = b.bone[e], m.v[k].much[e] = b.much[e]; } }

    // ---- laying the nets ----
    int regionOf(Vec3 p) const { float s; return std::abs(p.x) > 0.145f && arm(p, s) < 0.105f && s > 0.035f ? (p.x > 0.0f ? 1 : 2) : 0; }
    Vec3 lay(Vec3 p, int r) const {
        if (r == 1 || r == 2) {
            float s;
            arm(p, s);
            const Vec3 q = foreBack.point({std::abs(p.x), p.y, p.z});
            return {std::atan2(q.z, -q.x) * 0.055f, 0.535f - s, kTau * 0.055f};
        }
        return {std::atan2(p.x, -p.z) * 0.155f, H + 0.60f - p.y, kTau * 0.155f};
    }
    template <class Far, class Colour, class Hidden> void wear(Mesh& m, Mat mat, Vec3 lo, Vec3 hi, const Far& far, const Colour& colour, const Hidden& hidden, bool loose = false, float finer = 1.0f) const {
        static const float cells[3] = {0.0100f, 0.0190f, 0.0340f};
        net(m, mat, lo, hi, cells[form] * finer, far, [this](Vec3 p) { return regionOf(p); }, [this](Vec3 p, int r) { return lay(p, r); }, colour, [this, loose](Vec3 p) { return weigh(p, loose); }, hidden);
    }
    template <class Far, class Colour> void onHead(Mesh& m, Mat mat, Vec3 lo, Vec3 hi, const Far& far, const Colour& colour, float finer = 1.0f, bool above = false, bool skin = false) const {
        static const float cells[3] = {0.0030f, 0.0072f, 0.0150f};
        const Vec3 c{0, N + 0.150f, -0.012f};
        net(m, mat, c + lo, c + hi, cells[form] * finer, [&](Vec3 p) { return far(p - c); }, [](Vec3) { return 0; }, [&](Vec3 p, int) { const Vec3 h = p - c; return Vec3{std::atan2(h.x, -h.z) * 0.085f, -h.y, kTau * 0.085f}; }, [&](Vec3 p, Vec3 n, int) { return colour(p - c, n); }, [this](Vec3 p) { return weigh(p, false, p.y > N + 0.05f ? static_cast<int>(BHead) : -1); }, [this, above, skin, c](Vec3 p) { const Vec3 h = p - c; return (above && face(h) < -0.0025f) || (skin && ((h.y > -0.01f && hairThick(h) > 0.006f) || (h.y < -0.13f && shirtAt(p) < -0.010f))); });
    }
    template <class Far> Vec3 front(const Far& far, float x, float y) const {      // where one meets it, coming from before
        float z = -0.36f;
        for (int k = 0; k < 60 && z < 0.2f; ++k) { const float d = far(Vec3{x, y, z}); if (d < 0.0008f) break; z += std::max(d * 0.7f, 0.0008f); }
        return {x, y, z};
    }
    void bead(Mesh& m, Vec3 p, Vec3 half) const { const std::size_t a = m.v.size(); m.blob(p, half, form ? 3 : 5, form ? 5 : 9), hang(m, a); }

    void clothes(Mesh& m) const {
        const auto nothing = [](Vec3) { return false; };
        const bool coated = w.top == Coat || w.top == Jacket;
        const float reach = wr.x + 0.12f;
        const Vec3 lo{-reach, H - 0.24f, -0.24f}, hi{reach, N + 0.06f, 0.24f};
        const auto shirtHid = [&](Vec3 p) { return (coated && coatAt(p) < -0.010f) || (!coated && w.top != Shirt && vestAt(p) < -0.022f) || (w.shawl && shawlAt(p) < -0.014f); };
        const auto shirtPaint = [&](Vec3 p, Vec3, int r) {
            Paint q{w.shirtC, r ? SSleeve : SChest, 1.0f};      // (what is worked on it is each person's own: world/ornament.hpp)
            q.tint = q.tint * (0.93f + 0.14f * noise(p.x * 9.0f, p.y * 9.0f, p.z * 9.0f));
            return q;
        };
        if (coated) wear(m, Dress, {-0.20f, H + 0.0f, -0.22f}, {0.20f, N + 0.06f, 0.16f}, [&](Vec3 p) { return std::max(shirtAt(p), std::abs(p.x) - 0.135f); }, shirtPaint, shirtHid);
        else wear(m, Dress, lo, hi, [&](Vec3 p) { return shirtAt(p); }, shirtPaint, shirtHid);
        if (w.she) {
            wear(m, Dress, {-0.36f, 0.26f, -0.32f}, {0.36f, H + 0.10f, 0.32f}, [&](Vec3 p) { return skirtAt(p); }, [&](Vec3, Vec3 n, int) { return Paint{w.skirt, w.skirtStuff, n.y < -0.6f ? 0.15f : 1.0f}; }, [&](Vec3 p) { return shirtAt(p) < -0.02f; }, true, 1.15f);
            wear(m, Cloth, {-0.18f, 0.05f, -0.10f}, {0.18f, 0.62f, 0.12f}, [&](Vec3 p) { return shin(p); }, [&](Vec3, Vec3, int) { return Paint{soft() ? Vec3{0.46f, 0.41f, 0.31f} : high() ? shoeColour() : w.shoe != PlainShoe || w.shoes ? Vec3{0.20f, 0.165f, 0.12f} : w.boots, 0, 0.8f}; }, [&](Vec3 p) { return p.y > 0.42f; });
        } else wear(m, Dress, {-0.24f, 0.05f, -0.20f}, {0.24f, H + 0.08f, 0.20f}, [&](Vec3 p) { return legs(p); }, [&](Vec3 p, Vec3, int) { return Paint{w.trousers * (0.90f + 0.2f * noise(p.x * 11.0f, p.y * 8.0f, p.z * 11.0f)), STweed, 1.0f}; }, [&](Vec3 p) { return (coated && coatAt(p) < -0.015f) || (!coated && shirtAt(p) < -0.015f); });
        // the feet
        {
            const std::size_t a = m.v.size();
            static const float cells[3] = {0.0062f, 0.0135f, 0.0260f}, fine[3] = {0.0038f, 0.0100f, 0.0240f};
            net(m, Dress, {-0.21f, -0.01f, -0.24f}, {0.21f, 0.39f, 0.10f}, w.shoe != PlainShoe ? fine[form] : cells[form], [&](Vec3 p) { return feet(p); }, [](Vec3) { return 0; }, [](Vec3 p, int) { return Vec3{p.z + p.x * 0.4f, p.y + p.x * 0.4f, 0}; }, [&](Vec3 p, Vec3 n, int) { if (w.shoe != PlainShoe) return Paint{shoePaint(p), SLeather, 1.0f}; return Paint{w.boots * (p.y < 0.016f ? 0.55f : 0.80f + 0.55f * noise(p.x * 22.0f, p.y * 22.0f, p.z * 22.0f)) + Vec3{0.05f, 0.038f, 0.024f} * smoothstep(0.07f, 0.02f, p.y) * std::max(n.y * 0.5f + 0.5f, 0.0f), SLeather, 1.0f}; }, [&](Vec3 p) { return weigh(p, false); }, nothing);
            (void)a;
            if (w.shoe != PlainShoe) shoeFittings(m, form);
            if (w.wraps && w.shoe == PlainShoe) { const std::size_t b = m.v.size(); m.of(Cloth, {0.30f, 0.25f, 0.18f}); if (form < 2) for (const float s : {-1.0f, 1.0f}) for (int k = 0; k < 5; ++k) { m.at = move(s * f.hipWide, 0.085f + 0.024f * static_cast<float>(k), 0.010f) * turnZ(0.10f * (k & 1 ? 1.0f : -1.0f)); m.lathe({{0.047f, -0.014f}, {0.051f, 0.0f}, {0.048f, 0.013f}}, form ? 8 : 16); } m.at = Xf{}, hang(m, b); }
        }
        if (!coated && w.top != Shirt) {
            const bool fur = w.top == FurVest;
            wear(m, Dress, {-0.24f, H - 0.16f, -0.24f}, {0.24f, N + 0.05f, 0.24f}, [&](Vec3 p) { return vestAt(p); }, [&](Vec3 p, Vec3, int) { return Paint{w.topC * (0.86f + 0.28f * noise(p.x * 14.0f, p.y * 14.0f, p.z * 14.0f)), fur ? static_cast<int>(SLeather) : static_cast<int>(STweed), 1.0f}; }, [&](Vec3 p) { return shirtAt(p) < -0.004f && torso(p) < 0.0f; }, false, 0.74f);
            if (fur && form < 2) wear(m, Fleece, {-0.26f, H - 0.18f, -0.26f}, {0.26f, N + 0.06f, 0.26f}, [&](Vec3 p) { const float e = vestCut(p, std::abs(p.x), p.y - H); return std::max(std::max(shirtAt(p), torso(p) - 0.013f) - 0.031f - 0.010f * noise(p.x * 90.0f, p.y * 90.0f, p.z * 90.0f), std::max(std::abs(e) - 0.013f, -0.004f - torso(p) + 0.008f)); }, [&](Vec3 p, Vec3, int) { return Paint{Vec3{0.27f, 0.185f, 0.110f} * (0.8f + 0.4f * noise(p.x * 60.0f, p.y * 60.0f, p.z * 60.0f)), 0, 1.0f}; }, nothing, false, 0.72f);
            if (!fur && form < 2) { m.of(Dress, Vec3{0.05f, 0.038f, 0.028f}), m.layer = SLeather; for (int k = 0; k < 5; ++k) { const float y = H + 0.02f + 0.068f * static_cast<float>(k), g = w.open ? lerp(0.066f, 0.078f, static_cast<float>(k) / 5.0f) : 0.012f; if (!w.open && k > 3) break; const Vec3 q = front([&](Vec3 p) { return vestAt(p); }, g, y); if (q.z < 0.0f) bead(m, q, {0.0068f, 0.0068f, 0.0040f}); } m.layer = 0; }
        }
        if (coated) {
            wear(m, Dress, {-reach, w.coatTo - 0.03f, -0.34f}, {reach, N + 0.05f, 0.34f}, [&](Vec3 p) { const float d = coatAt(p); return form == 0 && p.y < H - 0.08f ? std::max(d, -(d + 0.017f)) : d; }, [&](Vec3 p, Vec3 n, int) { return Paint{w.topC * (0.90f + 0.20f * noise(p.x * 8.0f, p.y * 8.0f, p.z * 8.0f)), STweed, n.y < -0.75f ? 0.3f : 1.0f}; }, [&](Vec3 p) { return shirtAt(p) < -0.02f; }, true);
            if (!w.cross) wear(m, Dress, {-0.20f, H + 0.18f, -0.22f}, {0.20f, N + 0.07f, 0.18f}, [&](Vec3 p) { return collarAt(p); }, [&](Vec3, Vec3, int) { return Paint{w.topC * 0.84f, STweed, 1.0f}; }, nothing, false, 0.62f);
            if (w.open && w.top == Jacket) wear(m, Dress, {-0.14f, H - 0.12f, -0.24f}, {0.14f, N, 0.0f}, [&](Vec3 p) { const float y = p.y - H, x = std::abs(p.x); return std::max({shirtAt(p) - 0.007f, torso(p) - 0.026f, x - 0.115f, lerp(0.003f, 0.052f, smoothstep(0.24f, 0.52f, y)) - x, -0.055f - 0.03f * smoothstep(0.05f, 0.0f, x) - y, y - 0.50f}); }, [&](Vec3, Vec3, int) { return Paint{w.topC * 1.15f, STweed, 1.0f}; }, [&](Vec3 p) { return shirtAt(p) < -0.006f; }, false, 0.8f);
            if (form < 2) { m.of(Metal, w.satchel ? kBrass : Vec3{0.045f, 0.036f, 0.028f}); for (int k = w.cross ? -6 : 0; k < (w.cross ? 6 : 4); ++k) { const Vec3 q = front([&](Vec3 p) { return coatAt(p); }, w.open ? 0.085f : w.cross ? 0.0f : 0.020f, H + 0.02f + 0.085f * static_cast<float>(k)); if (q.z < 0.0f) bead(m, q, {0.0095f, 0.0095f, 0.0050f}); } }
        }
        const auto over = [&](Vec3 p) { return w.she ? std::min(outer(p), skirtAt(p)) : std::min(outer(p), legs(p)); };
        if (w.belt || w.sash) {
            const float y0 = H + (coated ? 0.05f : w.she ? 0.075f : 0.012f), half = w.sash ? 0.030f : 0.021f;
            const auto bandAt = [&](Vec3 p) { return std::max({std::min(coated ? coatAt(p) : 1.0f, torso(p) - 0.017f) - (coated ? 0.007f : 0.010f), std::abs(p.y - y0) - half, std::abs(p.x) - 0.23f}); };
            wear(m, Dress, {-0.26f, y0 - 0.05f, -0.24f}, {0.26f, y0 + 0.05f, 0.24f}, bandAt, [&](Vec3, Vec3, int) { return Paint{w.sash ? Vec3{0.105f, 0.050f, 0.032f} : kBelt, w.sash ? static_cast<int>(SDots) : static_cast<int>(SLeather), 1.0f}; }, [&](Vec3 p) { return torso(p) < -0.01f; }, false, 0.72f);
            if (form < 2) {
                const std::size_t a = m.v.size();
                const Vec3 q = front(bandAt, 0.0f, y0);
                if (w.belt) { m.of(Metal, kBrass); for (const float s : {-1.0f, 1.0f}) m.crate({s * 0.020f, y0, q.z - 0.003f}, {0.005f, 0.046f, 0.006f}), m.crate({0, y0 + s * 0.021f, q.z - 0.003f}, {0.045f, 0.005f, 0.006f}); m.rod({0.0f, y0, q.z - 0.005f}, {0.020f, y0, q.z - 0.005f}, 0.0022f, 5); }
                else { m.of(Dress, {0.105f, 0.050f, 0.032f}), m.layer = SDots; const float x = w.she ? 0.10f : -0.09f; const Vec3 e = front(over, x, y0), g = front(over, x * 1.10f, y0 - 0.16f), k = front(over, x * 1.18f, y0 - 0.30f); m.blob(e + Vec3{0, 0, -0.012f}, {0.022f, 0.020f, 0.015f}, 6, 9), m.tube({e + Vec3{0, 0, -0.008f}, g + Vec3{0, 0, -0.010f}, k + Vec3{0, 0, -0.012f}}, {0.018f, 0.022f, 0.025f}, 8, true, 0.22f), m.tube({e + Vec3{0.012f, 0, -0.012f}, g + Vec3{0.028f, 0.03f, -0.014f}}, {0.016f, 0.021f}, 8, true, 0.22f), m.layer = 0; }
                if (w.pouches) for (const float x : {-0.125f, 0.120f, 0.165f}) { const Vec3 e = front(bandAt, x, y0); m.of(Dress, kBelt * 1.1f), m.layer = SLeather, m.at = move(e + Vec3{0, -0.028f, 0.0f}) * turnY(-x * 5.0f), m.crate({0, 0, -0.012f}, {0.058f, 0.072f, 0.030f}), m.crate({0, 0.020f, -0.016f}, {0.062f, 0.036f, 0.030f}), m.layer = 0, m.of(Metal, kBrass), m.crate({0, 0.004f, -0.033f}, {0.008f, 0.012f, 0.004f}), m.at = Xf{}; }
                hang(m, a, a < m.v.size() && w.sash ? static_cast<int>(BHips) : -1);
            }
        }
        if (w.apron) {
            const bool bib = w.apron == 2;
            const float low = w.she ? 0.40f : 0.50f, y1 = H + (w.she ? 0.075f : 0.05f);
            const auto lower = [&](Vec3 p) { return w.she ? skirtAt(p) : std::min(hem(p, 0.165f * w.stout, 0.205f * w.stout, 0.44f, 0.5f), legs(p)); };
            const auto apronAt = [&](Vec3 p) {
                const float y = p.y - H, x = std::abs(p.x), wide = 0.150f + 0.055f * saturate((y1 - p.y) / 0.45f);
                float d = std::max({std::min(lower(p), std::max(outer(p), p.y - y1 - 0.03f)) - 0.0075f, x - wide - 0.006f * std::sin(p.y * 31.0f), low - p.y, p.y - y1, p.z - 0.02f});
                if (bib) d = std::min(d, std::max({std::min(outer(p), torso(p) - 0.016f) - 0.0085f, x - 0.105f + 0.12f * std::max(y - 0.10f, 0.0f), y1 - 0.02f - p.y, y - (w.she ? 0.335f : 0.38f), p.z}));
                return d;
            };
            net(m, Dress, {-0.27f, low - 0.02f, -0.34f}, {0.27f, N, 0.04f}, (form == 0 ? 0.0085f : form == 1 ? 0.017f : 0.030f), apronAt, [](Vec3) { return 0; }, [&](Vec3 p, int) { return Vec3{std::atan2(p.x, -p.z) * 0.20f, p.y - low, 0}; }, [&](Vec3 p, Vec3, int) { return Paint{w.apronC * (0.88f + 0.24f * noise(p.x * 7.0f, p.y * 6.0f, 2.0f)), w.apronStuff, 1.0f}; }, [&](Vec3 p) { return weigh(p, true); }, [&](Vec3 p) { return lower(p) < -0.010f && (p.y < H || shirtAt(p) < -0.010f); });
            if (bib && form < 2) wear(m, Dress, {-0.16f, H + 0.28f, -0.22f}, {0.16f, N + 0.02f, 0.18f}, [&](Vec3 p) { const float x = std::abs(p.x); return std::max({outer(p) - 0.0105f, std::abs(x - lerp(0.085f, 0.075f, saturate((p.y - H - 0.33f) / 0.15f))) - 0.015f, H + 0.32f - p.y, p.y - N + 0.03f}); }, [&](Vec3, Vec3, int) { return Paint{w.apronC * 0.9f, w.apronStuff == SLeather ? static_cast<int>(SLeather) : static_cast<int>(SLinen), 1.0f}; }, [&](Vec3 p) { return shirtAt(p) < -0.008f; }, false, 0.6f);
            if (w.she || !bib) wear(m, Dress, {-0.24f, y1 - 0.04f, -0.24f}, {0.24f, y1 + 0.03f, 0.24f}, [&](Vec3 p) { return std::max(std::min(outer(p), torso(p) - 0.014f) - 0.010f, std::abs(p.y - y1 + 0.004f) - 0.014f); }, [&](Vec3, Vec3, int) { return Paint{w.apronC * 0.9f, SLinen, 1.0f}; }, [&](Vec3 p) { return torso(p) < -0.012f; }, false, 0.62f);
        }
        if (w.shawl) wear(m, Dress, {-0.40f, H - 0.12f, -0.27f}, {0.40f, N + 0.04f, 0.28f}, [&](Vec3 p) { return shawlAt(p); }, [&](Vec3, Vec3, int) { return Paint{w.shawlC, SShawl, 1.0f}; }, [&](Vec3 p) { return shirtAt(p) < -0.012f; }, false, 0.9f);
        if (w.beads && form < 2) for (int row = 0; row < 3; ++row) for (int k = 0; k <= 26; ++k) {
            const float a = kPi * static_cast<float>(k) / 26.0f;
            const Vec3 q = front([&](Vec3 p) { return std::min(outer(p), face(inHead(p))); }, 0.060f * std::cos(a), N - 0.024f - (0.045f + 0.024f * static_cast<float>(row)) * std::pow(std::sin(a), 0.8f));
            m.of(Eye, k % 9 == 4 ? Vec3{0.28f, 0.14f, 0.05f} : Vec3{0.27f, 0.030f, 0.016f}), m.layer = 1, bead(m, q + Vec3{0, 0, -0.003f}, {0.0058f, 0.0054f, 0.0058f}), m.layer = 0;
        }
        if (w.cross && form < 2) {
            const std::size_t a = m.v.size();
            const auto on = [&](float x, float y) { return front([&](Vec3 p) { return outer(p); }, x, y) + Vec3{0, 0, -0.009f}; };
            const Vec3 silver{0.42f, 0.42f, 0.43f};
            m.of(Metal, silver);
            for (const float s : {-1.0f, 1.0f}) m.tube({on(s * 0.070f, H + 0.46f), on(s * 0.052f, H + 0.38f), on(s * 0.026f, H + 0.29f), on(0, H + 0.225f)}, {0.0022f, 0.0022f, 0.0022f, 0.0022f}, 5);
            const Vec3 q = on(0, H + 0.18f); m.crate(q, {0.010f, 0.085f, 0.006f}), m.crate(q + Vec3{0, 0.014f, 0}, {0.052f, 0.010f, 0.006f});
            // the three bars: a short one above, and a slanted one below
            m.crate(q + Vec3{0, 0.031f, 0}, {0.026f, 0.007f, 0.006f});
            m.at = move(q + Vec3{0, -0.020f, 0}) * turnZ(0.38f), m.crate({0, 0, 0}, {0.032f, 0.007f, 0.006f}), m.at = Xf{};
            hang(m, a);
        }
        if (w.cross) wear(m, Dress, {-0.10f, N - 0.06f, -0.11f}, {0.10f, N + 0.05f, 0.11f}, [&](Vec3 p) { const float r = std::hypot(p.x, p.z - 0.004f); return std::max({std::abs(r - 0.0660f) - 0.0050f, p.y - N - 0.022f, N - 0.040f - p.y, p.z < 0.0f ? 0.004f - std::abs(p.x) : -1.0f}); }, [&](Vec3, Vec3, int) { return Paint{w.topC * 1.3f, STweed, 1.0f}; }, nothing, false, 0.5f);      // the cassock's standing collar
        if (w.tools && form < 2) {      // through the belt: a hammer at one hip, pliers at the other
            const std::size_t a = m.v.size();
            const float y0 = H + (coated ? 0.05f : 0.012f);
            const auto at_ = [&](float x, float y) { return front([&](Vec3 p) { return w.apron ? std::min(outer(p), legs(p)) - 0.012f : std::min(outer(p), legs(p)); }, x, y) + Vec3{0, 0, -0.016f}; };
            const Vec3 h = at_(-0.118f, y0);
            m.of(Dress, {0.16f, 0.095f, 0.045f}), m.layer = SLeather, m.tube({h + Vec3{0, 0.030f, 0}, h + Vec3{-0.002f, -0.200f, -0.004f}}, {0.0110f, 0.0135f}, 8), m.layer = 0;
            m.of(Metal, {0.12f, 0.12f, 0.13f}), m.crate(h + Vec3{0, 0.036f, 0}, {0.092f, 0.034f, 0.032f});
            const Vec3 q = at_(0.155f, y0);
            m.of(Metal, {0.14f, 0.14f, 0.15f});
            for (const float side : {-1.0f, 1.0f}) m.tube({q + Vec3{side * 0.006f, 0.030f, 0}, q + Vec3{-side * 0.004f, -0.010f, -0.004f}, q + Vec3{side * 0.012f, -0.120f, -0.008f}}, {0.0035f, 0.0055f, 0.0050f}, 6);
            hang(m, a, BHips);
        }
        if (w.holds && form < 2) {      // what is carried in the hands, which hang
            const auto wrist = [&](float side) { const Vec3 p = bind[BForeR].point({-0.012f, -0.318f, -0.004f}); return Vec3{side * std::abs(p.x), p.y, p.z}; };
            if (w.holds == 1) {
                std::size_t a = m.v.size();
                const Vec3 c = wrist(-1.0f) + Vec3{0.004f, -0.050f, -0.004f};
                m.of(Dress, {0.060f, 0.016f, 0.010f}), m.layer = SLeather, m.crate(c + Vec3{-0.019f, 0, 0}, {0.006f, 0.160f, 0.118f}), m.crate(c + Vec3{0.019f, 0, 0}, {0.006f, 0.160f, 0.118f}), m.crate(c + Vec3{0, 0, 0.056f}, {0.040f, 0.160f, 0.008f});
                m.of(Dress, {0.52f, 0.46f, 0.32f}), m.layer = SLinen, m.crate(c + Vec3{0, 0, -0.003f}, {0.032f, 0.150f, 0.108f}), m.layer = 0;
                m.of(Metal, kBrass); for (const float y : {-0.072f, 0.072f}) for (const float z : {-0.050f, 0.050f}) m.crate(c + Vec3{-0.022f, y, z}, {0.003f, 0.016f, 0.016f});
                hang(m, a, BForeL);
                a = m.v.size();
                const Vec3 top = wrist(1.0f) + Vec3{0, -0.010f, -0.012f};
                for (int k = 0; k < 36; ++k) { const float t = kTau * static_cast<float>(k) / 36.0f; m.of(Eye, {0.030f, 0.014f, 0.008f}), m.layer = 1, bead(m, top + Vec3{0.026f * std::sin(t), -0.085f * (1.0f - std::cos(t)) * 0.9f, -0.006f}, {0.0062f, 0.0062f, 0.0062f}), m.layer = 0; }
                m.of(Metal, {0.42f, 0.42f, 0.43f}), m.crate(top + Vec3{0, -0.178f, -0.006f}, {0.006f, 0.038f, 0.005f}), m.crate(top + Vec3{0, -0.172f, -0.006f}, {0.022f, 0.006f, 0.005f});
                hang(m, a, BForeR);
            } else {
                const std::size_t a = m.v.size();
                const Vec3 c = wrist(1.0f) + Vec3{0.006f, -0.050f, -0.010f};
                m.of(Metal, kBrass), m.crate(c, {0.050f, 0.105f, 0.085f}), m.crate(c + Vec3{0, 0.060f, 0}, {0.020f, 0.016f, 0.050f});
                m.of(Eye, {0.62f, 0.58f, 0.46f}), m.blob(c + Vec3{0, 0.012f, -0.044f}, {0.022f, 0.022f, 0.004f}, 6, 14);
                m.of(Metal, {0.05f, 0.04f, 0.03f}), m.rod(c + Vec3{0, 0.012f, -0.049f}, c + Vec3{0.012f, 0.026f, -0.049f}, 0.0012f, 4);
                for (const float x : {-0.014f, 0.014f}) m.blob(c + Vec3{x, -0.032f, -0.044f}, {0.007f, 0.007f, 0.006f}, 5, 8);
                m.of(Dress, {0.020f, 0.018f, 0.016f}), m.layer = SLeather;
                for (const float z : {-0.020f, 0.022f}) m.tube({c + Vec3{-0.010f, -0.052f, z}, c + Vec3{-0.028f, -0.140f, z * 1.6f}, c + Vec3{-0.055f, -0.120f, z * 1.2f}, c + Vec3{-0.070f, -0.030f, z}}, {0.0042f, 0.0042f, 0.0042f, 0.0042f}, 6);
                m.layer = 0, hang(m, a, BForeR);
            }
        }
        if (w.tie && form < 2) {
            wear(m, Dress, {-0.09f, N - 0.06f, -0.10f}, {0.09f, N + 0.05f, 0.10f}, [&](Vec3 p) { const float r = std::hypot(p.x, p.z - 0.004f); return std::max({r - 0.0655f, p.y - N - 0.030f, N - 0.045f - p.y, p.z < 0.0f ? 0.010f - std::abs(p.x) : -1.0f}); }, [&](Vec3, Vec3, int) { return Paint{{0.62f, 0.60f, 0.55f}, SLinen, 1.0f}; }, nothing, false, 0.5f);
            const std::size_t a = m.v.size();
            m.of(Dress, {0.022f, 0.022f, 0.030f}), m.layer = SDots;
            const auto on = [&](float y) { return front([&](Vec3 p) { return shirtAt(p); }, 0.0f, y) + Vec3{0, 0, -0.006f}; };
            m.blob({0, N - 0.028f, -0.066f}, {0.017f, 0.015f, 0.012f}, 6, 10), m.tube({{0, N - 0.035f, -0.066f}, on(H + 0.44f), on(H + 0.34f), on(H + 0.24f)}, {0.011f, 0.017f, 0.021f, 0.022f}, 8, true, 0.25f), m.layer = 0, hang(m, a);
        }
        if (w.satchel && form < 2) {
            const Vec3 n = normalize(Vec3{0.62f, 0.78f, 0.0f});
            wear(m, Dress, {-0.26f, H - 0.02f, -0.27f}, {0.24f, N + 0.02f, 0.27f}, [&](Vec3 p) { return std::max({outer(p) - 0.0055f, std::abs(dot(p - Vec3{0.0f, H + 0.30f, 0}, n)) - 0.015f, sleeveOut(p)}); }, [&](Vec3, Vec3, int) { return Paint{kBelt * 1.15f, SLeather, 1.0f}; }, [&](Vec3 p) { return outer(p) < -0.010f; }, false, 0.6f);
            const Vec3 c{0.262f * w.stout, H - 0.10f, 0.015f};      // the bag, at the left hip of him who looks at us
            const auto bag = [&](Vec3 p) { const Vec3 q = p - c; return std::min(box(q, {0.046f, 0.100f, 0.135f}, 0.022f), std::max(box(q - Vec3{0.004f, 0.012f, 0}, {0.051f, 0.093f, 0.139f}, 0.022f), 0.0f - 0.035f - q.y)); };
            net(m, Dress, c - Vec3{0.08f, 0.13f, 0.17f}, c + Vec3{0.08f, 0.13f, 0.17f}, form ? 0.017f : 0.0075f, bag, [](Vec3) { return 0; }, [](Vec3 p, int) { return Vec3{p.z, p.y + p.x, 0}; }, [&](Vec3 p, Vec3, int) { return Paint{Vec3{0.085f, 0.040f, 0.020f} * (0.75f + 0.5f * noise(p.x * 18.0f, p.y * 18.0f, p.z * 18.0f)), SLeather, 1.0f}; }, [&](Vec3 p) { return weigh(p, false, BHips); }, nothing);
            const std::size_t a = m.v.size();
            m.of(Metal, kBrass); for (const float z : {-0.06f, 0.06f}) m.crate(c + Vec3{0.056f, -0.030f, z}, {0.008f, 0.022f, 0.018f});
            hang(m, a, BHips);
        }
    }
    float sleeveOut(Vec3 p) const { float s; const float d = arm(p, s); return std::abs(p.x) > 0.15f ? 0.085f - d - (s < 0.03f ? 0.05f : 0.0f) : -1.0f; }
    float shawlAt(Vec3 p) const {
        const float y = p.y - H, x = std::abs(p.x), teeth = 0.022f * std::abs(std::sin((p.x + p.z) * 170.0f));
        float s;
        const float a = arm(p, s), body = torso(p) - 0.034f - drape(p, 0.006f), over = join(body, std::max(a - 0.086f - drape(p, 0.005f), s - 0.235f + teeth), 0.075f);
        const float edge = p.z > 0.0f ? -0.06f + 1.10f * std::max(x - 0.01f, 0.0f) - y : 0.02f + 0.85f * std::max(x - 0.07f, 0.0f) - y, gap = p.z < 0.0f ? 0.016f + 0.10f * std::abs(y - 0.34f) - x : -1.0f;
        return std::max({over, x < 0.17f ? edge + teeth : -1.0f, gap, y - f.neck + 0.022f});
    }

    void headOn(Mesh& m) const {
        const Vec3 skin = w.skin;
        const std::size_t a = m.v.size();
        if (w.glasses && form < 2) {
            m.of(Metal, {0.10f, 0.095f, 0.085f}), m.at = move(0, N + 0.150f, -0.012f);
            for (const float s : {-1.0f, 1.0f}) { std::vector<Vec3> r; for (int k = 0; k <= 22; ++k) { const float t = kTau * static_cast<float>(k) / 22.0f; r.push_back({s * 0.0325f + 0.0205f * std::cos(t), 0.0085f + 0.0195f * std::sin(t), -0.1005f + 0.10f * std::abs(0.0205f * std::cos(t)) + s * 0.18f * 0.0205f * std::cos(t)}); } m.tube(r, std::vector<float>(r.size(), 0.0010f), 5, false), m.tube({{s * 0.0525f, 0.012f, -0.0955f}, {s * 0.0760f, 0.014f, -0.050f}, {s * 0.0815f, 0.012f, 0.012f}, {s * 0.0800f, -0.010f, 0.030f}}, {0.0011f, 0.0011f, 0.0011f, 0.0011f}, 5); }
            m.tube({{-0.0125f, 0.0125f, -0.1035f}, {0, 0.0165f, -0.1075f}, {0.0125f, 0.0125f, -0.1035f}}, {0.0011f, 0.0011f, 0.0011f}, 5), m.at = Xf{};
        }
        hang(m, a, BHead);
        // hair, a moustache, a beard
        const bool covered = w.hat == HKerchief || w.hat == HUnderChin;
        if (form < 2 || !covered) onHead(m, Hair, {-0.13f, -0.150f, -0.160f}, {0.13f, 0.165f, 0.150f}, [&](Vec3 h) { const float d = face(h), a0 = h.y < -0.150f ? 0.05f : d > 0.06f ? d - 0.045f : d - hairThick(h), a = a0; return a; }, [&](Vec3 h, Vec3) {
            Vec3 c = strand(std::floor(std::atan2(h.x, -h.z) * 190.0f) + 977.0f * std::floor(h.y * 14.0f)) * (0.72f + 0.56f * noise(h.x * 210.0f, h.y * 38.0f, h.z * 110.0f));
            if (w.she) c = w.hair * 0.72f;      // (all of it lies under combed hairs: patches would only show between them)
            return Paint{c, 0, 1.0f};
        }, style() == Curly ? 1.25f : 1.0f, true);
        if (w.hat != HNone) {
            onHead(m, w.hat == HFelt ? Cloth : Dress, {-0.185f, -0.235f, -0.19f}, {0.185f, 0.18f, 0.19f}, [&](Vec3 h) { return hatAt(h); }, [&](Vec3 h, Vec3) {
                Vec3 c = w.hatC * (0.88f + 0.24f * noise(h.x * 24.0f, h.y * 24.0f, h.z * 24.0f));
                if (w.hat == HFelt && h.y > 0.062f && h.y < 0.088f) c = c * 0.45f;
                return Paint{c, w.hat == HFelt ? 0 : w.hatStuff, 1.0f};
            }, 1.40f);
            if (w.hat == HPeaked && form < 2) {
                onHead(m, Dress, {-0.10f, 0.02f, -0.17f}, {0.10f, 0.10f, -0.02f}, [&](Vec3 h) { return std::min(ell({h.x, h.y - 0.060f - 0.45f * (h.z + 0.090f) + 5.5f * h.x * h.x, h.z + 0.092f}, {0.0690f, 0.0050f, 0.0480f}), std::max(ell(h - Vec3{0, 0.034f, 0.010f}, {0.0890f, 0.102f, 0.1095f}), std::abs(h.y - 0.067f) - 0.006f)); }, [&](Vec3, Vec3) { return Paint{{0.030f, 0.022f, 0.017f}, SLeather, 1.0f}; }, 1.3f);
                const std::size_t b = m.v.size();
                m.of(Metal, kBrass), m.blob({0, N + 0.150f + 0.080f, -0.012f - 0.0965f}, {0.012f, 0.012f, 0.004f}, 6, 12), hang(m, b, BHead);
            }
        }
        // the hands
        static const float cells[3] = {0.0028f, 0.0085f, 0.0200f};
        const Vec3 h = bind[BForeR].point({-0.015f, -0.33f, -0.01f});
        for (const float s : {-1.0f, 1.0f}) {
            const Vec3 c{s * h.x, h.y, h.z}, half{w.rolled ? 0.17f : 0.13f, w.rolled ? 0.24f : 0.15f, 0.10f}, mid = c + (w.rolled ? Vec3{-s * 0.07f, 0.11f, 0} : Vec3{-s * 0.02f, 0.03f, 0});
            net(m, w.gloves ? Dress : Skin, mid - half, mid + half, cells[form], [&](Vec3 p) { return p.x * s < 0.0f ? 0.2f : handAt(p); }, [](Vec3) { return 0; }, [](Vec3 p, int) { return Vec3{p.x + p.z, p.y, 0}; }, [&](Vec3 p, Vec3, int) {
                const Vec3 q = foreBack.point({std::abs(p.x), p.y, p.z});
                const float k = smoothstep(-0.340f, -0.370f, q.y) * 0.5f;
                if (w.gloves) return Paint{Vec3{0.15f, 0.12f, 0.08f}, SLeather, 1.0f};
                return Paint{Vec3{skin.x * 0.93f, skin.y * (0.90f - 0.10f * k), skin.z * (0.88f - 0.10f * k)} * (0.90f + 0.18f * noise(p.x * 80.0f, p.y * 80.0f, p.z * 80.0f)), 0, 1.0f};
            }, [&](Vec3 p) { return weigh(p, false, q0(p) < -0.05f ? static_cast<int>(s > 0 ? BForeR : BForeL) : -1); }, [](Vec3) { return false; });
        }
    }
    float q0(Vec3 p) const { return foreBack.point({std::abs(p.x), p.y, p.z}).y; }

    Mesh part(int form_, bool head) { Mesh m; form = form_; if (head) headOn(m); else clothes(m); return m; }
};

}  // namespace shaping
}  // namespace lany
