#include "world/face.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <unordered_map>

#include "core/rng.hpp"

namespace lany {

const char* const kTypeName[9] = {"narrow", "broad", "rounded", "long", "angular", "soft", "high cheekbones", "strong jaw", "narrow jaw"};
const char* const kMoodName[13] = {"neutral", "slight smile", "friendly smile", "broad smile", "sadness", "anger", "surprise", "disgust", "fear", "concentration", "suspicion", "fatigue", "talking"};

namespace {
struct Part { int t; float w; };
const std::vector<Part> kTypes[9] = {
    {{IHeadWide, -0.7f}, {IFaceLong, 0.3f}, {ICheekboneWide, -0.3f}, {IJawWide, -0.5f}, {INoseWide, -0.5f}, {INoseLong, 0.3f}, {IMouthWide, -0.2f}, {IEyesApart, -0.3f}},
    {{IHeadWide, 0.7f}, {ICheekboneWide, 0.5f}, {IJawWide, 0.6f}, {INoseWide, 0.5f}, {IMouthWide, 0.4f}, {IEyesApart, 0.4f}, {IFaceLong, -0.3f}},
    {{ICheekFull, 0.8f}, {ILowCheekFull, 0.6f}, {IFaceLong, -0.5f}, {INoseLong, -0.4f}, {ITipWide, 0.4f}, {ITipUp, 0.3f}, {ILowerLip, 0.3f}, {IChinHigh, -0.4f}},
    {{IFaceLong, 0.7f}, {IMidfaceLong, 0.5f}, {IForeheadHigh, 0.5f}, {INoseLong, 0.5f}, {IChinHigh, 0.4f}, {IPhiltrum, 0.3f}, {IHeadWide, -0.3f}},
    {{ICheekboneOut, 0.7f}, {ICheekFull, -0.6f}, {ILowCheekFull, -0.6f}, {IJawAngle, 0.6f}, {IBridgeHigh, 0.5f}, {IBrowRidge, 0.6f}, {ILowerLip, -0.3f}, {IEyeDeep, 0.3f}},
    {{ICheekFull, 0.4f}, {IBrowRidge, -0.5f}, {IJawAngle, -0.4f}, {IEyeSize, 0.4f}, {IBrowHigh, 0.4f}, {ILowerLip, 0.5f}, {IUpperLip, 0.4f}, {ITipUp, 0.2f}},
    {{ICheekboneWide, 0.8f}, {ICheekboneOut, 0.6f}, {ICheekFull, -0.3f}, {IEyesApart, 0.3f}, {IEyeSlant, 0.4f}, {IMouthWide, 0.3f}},
    {{IJawWide, 0.8f}, {IJawAngle, 0.6f}, {IChinWide, 0.6f}, {IChinOut, 0.4f}, {IBrowRidge, 0.4f}, {INeckThick, 0.4f}, {INoseWide, 0.3f}},
    {{IJawWide, -0.8f}, {IChinWide, -0.5f}, {IForeheadWide, 0.4f}, {IEyeSize, 0.3f}, {IMouthWide, -0.3f}, {IChinOut, -0.3f}},
};
}  // namespace

void Face::bound() {
    for (int k = 0; k < kIdentity; ++k) shape[static_cast<std::size_t>(k)] = std::clamp(shape[static_cast<std::size_t>(k)], k < 4 ? 0.0f : -1.0f, 1.0f);
    for (float& u : uneven) u = std::clamp(u, -0.25f, 0.25f);
    age = std::clamp(age, 0.0f, 1.0f), woman = std::clamp(woman, 0.0f, 1.0f), child = std::clamp(child, 0.0f, 1.0f);
    // what does not go together in one skull is drawn together
    const auto near_ = [&](int a, int b, float by) { shape[static_cast<std::size_t>(a)] = std::clamp(shape[static_cast<std::size_t>(a)], shape[static_cast<std::size_t>(b)] - by, shape[static_cast<std::size_t>(b)] + by); };
    shape[IEyeDeep] = std::max(shape[IEyeDeep], -0.15f), shape[IEyeSize] = std::min(shape[IEyeSize], 0.60f), shape[IBrowRidge] = std::max(shape[IBrowRidge], -0.50f), shape[ISocketDeep] = std::max(shape[ISocketDeep], -0.60f);
    near_(ICheekboneWide, IHeadWide, 1.0f), near_(IJawWide, ICheekboneWide, 1.1f), shape[IJawWide] = std::min(shape[IJawWide], shape[ICheekboneWide] - 0.35f), near_(IEyesApart, IHeadWide, 0.9f), near_(INoseWide, IHeadWide, 1.1f), near_(IMouthWide, IJawWide, 1.0f), near_(IChinWide, IJawWide, 0.9f), near_(ILowCheekFull, ICheekFull, 0.8f);
}

float buildOf(std::uint64_t seed) {
    mc::Rng dice(seed ^ 0x6275696c64ull, 55);
    const bool thin = dice.range(0.0f, 1.0f) < 0.34f;      // (many here are lean: a third frankly thin)
    const float a = dice.range(0.0f, 1.0f), b = dice.range(0.0f, 1.0f);
    return thin ? -(0.45f + 0.35f * a) : -0.30f + 0.65f * a * b + 0.25f * b;
}

void settle(Face& f) {
    f.shape[IWoman] = f.woman * (1.0f - f.child), f.shape[IChild] = f.child;
    const float old = std::clamp((f.age - 0.25f) / 0.75f, 0.0f, 1.0f) * (1.0f - f.child);
    f.shape[IOldMan] = old * (1.0f - f.woman), f.shape[IOldWoman] = old * f.woman;
}

Face faceOfSeed(std::uint64_t seed, bool she, float age, float child, int type) {
    Face f;
    f.seed = seed, f.woman = she ? 1.0f : 0.0f, f.age = age, f.child = child;
    mc::Rng dice(seed ^ 0x66616365736d6164ull, 101);
    const auto about = [&dice] { return dice.range(-1.0f, 1.0f) * 0.5f + dice.range(-1.0f, 1.0f) * 0.5f; };      // most lie near the middle
    int a = static_cast<int>(dice.below(9));
    const int b = static_cast<int>(dice.below(9));
    if (type >= 0) a = std::min(type, 8);
    const float t = dice.range(0.0f, 0.5f), much = child > 0.5f ? 0.55f : she ? 0.80f : 1.0f;
    f.type = a;
    for (const Part& p : kTypes[a]) f.shape[static_cast<std::size_t>(p.t)] += p.w * (1.0f - t);
    for (const Part& p : kTypes[b]) f.shape[static_cast<std::size_t>(p.t)] += p.w * t;
    for (std::size_t k = 4; k < ILikeness; ++k) f.shape[k] = much * (0.95f * f.shape[k] + 1.30f * about());
    // whole likenesses: how GNM's own people differ, a standard deviation or so of each
    for (std::size_t k = ILikeness; k < kIdentity; ++k) f.shape[k] = (child > 0.5f ? 0.45f : 0.60f) * dice.range(-1.0f, 1.0f);      // (flatly spread: each has its own, few lie in the middle)
    f.shape[IMouthCurve] *= 0.4f, f.shape[IEyeSize] *= 0.75f;
    // the people of this land: the bridge of the nose stands, the eyes lie in their sockets under open lids, the cheekbones are not broad and flat
    const auto within = [&f](int k, float lean, float lo, float hi) { float& v = f.shape[static_cast<std::size_t>(k)]; v = std::clamp(lean + 0.75f * v, lo, hi); };
    within(IBridgeHigh, 0.30f, -0.05f, 0.85f), within(ISocketDeep, 0.22f, -0.05f, 0.70f), within(IUpperLid, -0.20f, -0.65f, 0.10f);
    within(ICheekboneOut, -0.10f, -0.70f, 0.45f), within(ICheekboneWide, -0.10f, -0.70f, 0.50f), within(IEyeSlant, 0.0f, -0.40f, 0.35f);
    if (she) f.shape[IJawWide] -= 0.10f, f.shape[INoseWide] -= 0.10f;
    if (she) within(IChinOut, 0.15f, -0.10f, 0.50f);      // (a retiring chin makes any mouth stand out)
    if (!she) within(IMouthOut, -0.30f, -0.50f, -0.10f), within(IUpperLip, 0.0f, -0.30f, 0.25f), within(ILowerLip, 0.05f, -0.20f, 0.35f);
    if (she) {
        // a woman's mouth, after the lip atlas: one of its forms, lying back and at rest, never thrust out
        struct Lips { float upper, lower, wide, cupid, curve; };
        static const Lips forms[8] = {
            {-0.15f, -0.05f, 0.25f, 0.60f, 0.15f},      // a defined bow
            {-0.60f, -0.30f, 0.60f, 0.20f, 0.20f},      // wide and thin
            {0.10f, 0.20f, 0.05f, 0.40f, 0.15f},        // full and rounded
            {-0.35f, -0.25f, -0.05f, 0.40f, 0.10f},     // small and tapered
            {-0.35f, -0.25f, 0.35f, -0.30f, 0.05f},     // a flat bow, straight above
            {-0.30f, 0.25f, 0.25f, 0.20f, -0.12f},      // the lower lip the heavier
            {-0.25f, 0.15f, 0.20f, 0.10f, 0.00f},       // the lower lip forward
            {-0.45f, -0.20f, 0.40f, 0.05f, 0.05f},      // broad and straight
        };
        const Lips& l = forms[(seed * 0x9e3779b97f4a7c15ull >> 40) % 8];
        const auto set = [&f](int k, float v) { float& q = f.shape[static_cast<std::size_t>(k)]; q = v + 0.12f * q; };
        set(IUpperLip, l.upper + 0.06f), set(ILowerLip, l.lower + 0.08f), set(IMouthWide, l.wide), set(ICupid, l.cupid), set(IMouthCurve, l.curve), set(IMouthOut, -0.90f), set(IPhiltrum, -0.05f);
    }
    if (she) f.shape[INoseLong] = 0.70f * f.shape[INoseLong] - 0.15f;      // (women's noses vary less in length, about a shorter one)
    f.shape[IFolds] = age > 0.5f ? (age - 0.5f) * 1.6f + 0.2f * about() : 0.15f * about();
    f.shape[IChinDimple] = dice.range(0.0f, 1.0f) < 0.12f ? dice.range(0.3f, 0.9f) : 0.0f;
    if (age > 0.6f) f.shape[IEarSize] += 0.4f, f.shape[ILobe] += 0.4f, f.shape[INoseLong] += 0.25f, f.shape[IUpperLip] -= 0.45f, f.shape[ILowerLip] -= 0.25f, f.shape[IUpperLid] += 0.3f;
    // lean or well fed, as the body is (humanOf): the cheeks first, then the neck, the jaw and how deep the eyes lie
    const float build = buildOf(seed) * (child > 0.5f ? 0.4f : 1.0f);
    f.shape[ICheekFull] += 0.75f * build, f.shape[ILowCheekFull] += 0.60f * build, f.shape[INeckThick] += 0.40f * build, f.shape[ICheekboneOut] -= 0.30f * build;
    f.shape[IHeadWide] += 0.25f * build, f.shape[IJawWide] += 0.20f * build, f.shape[ISocketDeep] -= 0.30f * build, f.shape[ITemples] += 0.30f * build;
    // however they came by their mouth, it has lips to it
    f.shape[IUpperLip] = std::max(f.shape[IUpperLip], -0.25f), f.shape[ILowerLip] = std::max(f.shape[ILowerLip], -0.05f);
    // no face is the same on both sides
    for (const int k : {IEyeSize, IEyeSlant, IUpperLid, IBrowHigh, ICheekFull, ICheekboneOut, IMouthCurve, IEarOut}) f.uneven[static_cast<std::size_t>(k)] = 0.11f * about();
    settle(f);
    // the colours: skin from fair to deep (most between, as under this sun), warm or cool beneath
    const float u = dice.range(0.0f, 1.0f), tone = u < 0.90f ? dice.range(0.0f, 0.42f) : dice.range(0.42f, 1.0f), under = about();
    const Vec3 fair{0.56f, 0.345f, 0.250f}, mid{0.40f, 0.215f, 0.135f}, deep{0.105f, 0.052f, 0.032f};
    f.skin = tone < 0.40f ? mc::lerp(fair, mid, tone / 0.40f) : mc::lerp(mid, deep, (tone - 0.40f) / 0.60f);
    f.skin = {f.skin.x * (1.0f + 0.03f * under), f.skin.y, f.skin.z * (1.0f - 0.07f * under)};
    static const Vec3 eyes[6] = {{0.055f, 0.028f, 0.012f}, {0.110f, 0.062f, 0.022f}, {0.135f, 0.115f, 0.045f}, {0.085f, 0.130f, 0.070f}, {0.130f, 0.170f, 0.200f}, {0.090f, 0.170f, 0.290f}};
    f.iris = eyes[tone > 0.42f ? dice.below(2) : dice.below(6)] * dice.range(0.85f, 1.15f);
    static const Vec3 hairs[5] = {{0.011f, 0.008f, 0.007f}, {0.024f, 0.016f, 0.011f}, {0.048f, 0.030f, 0.018f}, {0.075f, 0.047f, 0.027f}, {0.105f, 0.068f, 0.040f}};      // (from jet black to pale brown: no one here is fair)
    f.hair = hairs[tone > 0.42f ? dice.below(2) : dice.below(5)];
    const float grey = std::pow(mc::smoothstep(38.0f, 65.0f, 18.0f + 62.0f * age + 4.0f * about()), 1.4f);      // (as the hair itself greys: from about forty, all of it by sixty-five)
    f.hair = mc::lerp(f.hair, {0.36f, 0.34f, 0.31f}, grey);
    f.rough = 0.55f + 0.08f * about(), f.detail = std::clamp(0.30f + 0.55f * age + 0.15f * about(), 0.0f, 1.0f);
    f.freckles = dice.range(0.0f, 1.0f) < 0.16f && tone < 0.3f ? dice.range(0.3f, 1.0f) : 0.0f;
    f.blush = std::clamp(0.45f + 0.35f * about() + 0.25f * child, 0.0f, 1.0f), f.lips = std::clamp((she ? 0.44f : 0.40f) + 0.16f * about() - 0.20f * age, 0.0f, 1.0f);
    f.brows = std::clamp((she ? 0.35f : 0.65f) + 0.30f * about() - 0.25f * child, 0.05f, 1.0f), f.lashes = std::clamp((she ? 0.80f : 0.45f) - 0.30f * age + 0.15f * about(), 0.0f, 1.0f);
    f.shaved = she || child > 0.5f ? 0.0f : std::clamp(0.40f + 0.45f * about(), 0.0f, 1.0f);
    f.bound();
    return f;
}

std::string written(const Face& f) {
    std::ostringstream o;
    o << "face 1\nseed " << f.seed << "\ntype " << f.type << "\nage " << f.age << "\nwoman " << f.woman << "\nchild " << f.child << "\n";
    for (std::size_t k = 0; k < kIdentity; ++k) o << "shape \"" << kIdentityName[k] << "\" " << f.shape[k] << " " << f.uneven[k] << "\n";
    const auto v = [&](const char* n, Vec3 c) { o << n << " " << c.x << " " << c.y << " " << c.z << "\n"; };
    v("skin", f.skin), v("hair", f.hair), v("iris", f.iris);
    o << "rough " << f.rough << "\ndetail " << f.detail << "\nfreckles " << f.freckles << "\nblush " << f.blush << "\nlips " << f.lips << "\nbrows " << f.brows << "\nshaved " << f.shaved << "\nlashes " << f.lashes << "\n";
    return o.str();
}

bool read(const std::string& text, Face& out) {
    Face f;
    std::istringstream in(text);
    std::string line, key;
    bool ok = false;
    while (std::getline(in, line)) {
        std::istringstream l(line);
        if (!(l >> key)) continue;
        if (key == "face") { int v = 0; l >> v; ok = v == 1; }
        else if (key == "seed") l >> f.seed; else if (key == "type") l >> f.type; else if (key == "age") l >> f.age; else if (key == "woman") l >> f.woman; else if (key == "child") l >> f.child;
        else if (key == "shape") {
            const std::size_t a = line.find('"'), b = line.find('"', a + 1);
            if (a == std::string::npos || b == std::string::npos) continue;
            const std::string name = line.substr(a + 1, b - a - 1);
            std::istringstream rest(line.substr(b + 1));
            for (std::size_t k = 0; k < kIdentity; ++k) if (name == kIdentityName[k]) rest >> f.shape[k] >> f.uneven[k];
        } else if (key == "skin") l >> f.skin.x >> f.skin.y >> f.skin.z; else if (key == "hair") l >> f.hair.x >> f.hair.y >> f.hair.z; else if (key == "iris") l >> f.iris.x >> f.iris.y >> f.iris.z;
        else if (key == "rough") l >> f.rough; else if (key == "detail") l >> f.detail; else if (key == "freckles") l >> f.freckles; else if (key == "blush") l >> f.blush; else if (key == "lips") l >> f.lips; else if (key == "brows") l >> f.brows; else if (key == "shaved") l >> f.shaved; else if (key == "lashes") l >> f.lashes;
    }
    if (ok) f.type = std::clamp(f.type, 0, 8), f.bound(), out = f;
    return ok;
}

Expression mood(int k, float time) {
    Expression e{};
    const auto set = [&](int t, float w) { e[static_cast<std::size_t>(t)] = w; };
    const auto both_ = [&](int l, float w) { set(l, w), set(l + 1, w); };
    switch (k) {
        case 1: both_(ESmileL, 0.30f), both_(ECheekUpL, 0.15f); break;
        case 2: both_(ESmileL, 0.60f), both_(ECheekUpL, 0.55f), both_(ESquintL, 0.25f), set(EOpen, 0.20f); break;
        case 3: both_(ESmileL, 1.0f), both_(ECheekUpL, 0.85f), both_(ESquintL, 0.45f), set(EOpen, 0.75f), set(EJawOpen, 0.20f), set(EUpperUp, 0.25f); break;
        case 4: both_(EFrownL, 0.75f), set(EBrowInner, 0.90f), set(ELidsDown, 0.55f); break;
        case 5: both_(EBrowDownL, 0.90f), set(EBrowKnit, 1.0f), both_(ESquintL, 0.40f), both_(EWidenL, 0.25f), set(EPress, 0.75f), set(ENoseWrinkle, 0.25f); break;
        case 6: both_(EBrowUpL, 1.0f), both_(EWidenL, 1.0f), set(EJawOpen, 0.62f), set(EOpen, 0.35f); break;
        case 7: set(ENoseWrinkle, 1.0f), set(EUpperUp, 0.75f), both_(EBrowDownL, 0.45f), both_(ESquintL, 0.50f), set(EFrownR, 0.45f), set(EFrownL, 0.25f); break;
        case 8: both_(EBrowUpL, 0.70f), set(EBrowInner, 1.0f), set(EBrowKnit, 0.60f), both_(EWidenL, 0.85f), set(EJawOpen, 0.25f), set(EOpen, 0.20f), both_(ECornerOutL, 0.60f); break;
        case 9: set(EBrowKnit, 0.55f), both_(EBrowDownL, 0.30f), both_(ESquintL, 0.35f), set(EPress, 0.35f); break;
        case 10: set(ESquintL, 0.75f), set(ESquintR, 0.55f), set(EBrowDownL, 0.55f), set(EBrowUpR, 0.35f), set(EPress, 0.30f), set(ECornerOutR, 0.25f); break;
        case 11: set(ELidsDown, 1.0f), both_(EBlinkL, 0.18f), set(EBrowInner, 0.25f), set(EOpen, 0.08f), both_(EFrownL, 0.18f); break;
        case 12: {
            const float a = 0.5f + 0.5f * std::sin(time * 11.0f), b = 0.5f + 0.5f * std::sin(time * 6.7f + 1.0f), c = 0.5f + 0.5f * std::sin(time * 3.1f + 2.0f);
            set(EJawOpen, 0.20f * a * (0.4f + 0.6f * b)), set(EOpen, 0.45f * a * b), set(EPucker, 0.40f * std::max(c - 0.6f, 0.0f) / 0.4f), both_(ECornerOutL, 0.25f * (1.0f - c)), set(EBrowInner, 0.12f * b);
        } break;
        default: break;
    }
    return e;
}

namespace {
struct Shaped { std::vector<Vec3> at; };
Vec3 place(const Shaped& s, const HeadShape& h, int m) { return s.at[static_cast<std::size_t>(h.mark[static_cast<std::size_t>(m)])]; }
}  // namespace

std::vector<std::pair<std::string, float>> measures(const HeadShape& h, const Face& f) {
    Shaped s;
    shapeOf(h, f.shape, f.uneven, s.at);
    const auto d = [&](int a, int b) { return 1000.0f * length(place(s, h, a) - place(s, h, b)); };
    return {{"between pupils", d(LEyeL, LEyeR)}, {"eye width left", d(LInnerL, LOuterL)}, {"eye width right", d(LInnerR, LOuterR)}, {"between inner corners", d(LInnerL, LInnerR)},
            {"nose length", d(LNoseRoot, LNoseBase)}, {"nose projection", 1000.0f * (place(s, h, LNoseBase).z - place(s, h, LNoseTip).z)}, {"mouth width", d(LMouthL, LMouthR)},
            {"philtrum", d(LNoseBase, LLipUp)}, {"lips", d(LLipUp, LLipLow)}, {"chin height", d(LLipLow, LChin)}, {"face height", d(LNoseRoot, LChin)}, {"jaw width", d(LJawL, LJawR)}, {"cheekbone width", d(LBoneL, LBoneR)}};
}

MeshReport meshReport(const HeadShape& h, const Face& f, const Expression& asked) {
    MeshReport r;
    Expression e = asked;
    seemly(e);
    std::vector<Vec3> at;
    shapeOf(h, f.shape, f.uneven, at);
    for (std::size_t t = 0; t < kExpression; ++t) if (e[t] != 0.0f) for (std::size_t k = 0; k < at.size(); ++k) at[k] = at[k] + h.expression[t][k] * e[t];
    const auto& t = h.net[0];
    r.corners = static_cast<int>(at.size()), r.triangles = static_cast<int>(t.size() / 3);
    std::vector<int> root(at.size());
    for (std::size_t k = 0; k < root.size(); ++k) root[k] = static_cast<int>(k);
    const auto find = [&](int k) { while (root[static_cast<std::size_t>(k)] != k) k = root[static_cast<std::size_t>(k)] = root[static_cast<std::size_t>(root[static_cast<std::size_t>(k)])]; return k; };
    std::unordered_map<std::uint64_t, int> edges;
    std::vector<char> used(at.size(), 0);
    for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
        for (int i = 0; i < 3; ++i) {
            const std::uint32_t a = t[k + static_cast<std::size_t>(i)], b = t[k + static_cast<std::size_t>((i + 1) % 3)];
            used[a] = 1, ++edges[static_cast<std::uint64_t>(std::min(a, b)) << 32 | std::max(a, b)];
            root[static_cast<std::size_t>(find(static_cast<int>(a)))] = find(static_cast<int>(b));
        }
        if (length(cross(at[t[k + 1]] - at[t[k]], at[t[k + 2]] - at[t[k]])) < 1e-10f) ++r.thin;
    }
    for (const auto& [key, n] : edges) r.open += n == 1, r.branched += n > 2;
    for (std::size_t k = 0; k < at.size(); ++k) if (used[k] && find(static_cast<int>(k)) == static_cast<int>(k)) ++r.pieces;
    for (const HeadCorner& c : h.corner) if (!std::isfinite(c.uv.x + c.uv.y)) ++r.uv;
    std::vector<Vec3> n;
    turnsOf(h, at, n);
    for (const auto& [key, count] : edges) {
        const std::size_t a = key >> 32, b = key & 0xffffffffu;
        if (h.corner[a].part == 0 && h.corner[b].part == 0 && dot(n[a], n[b]) < -0.5f) ++r.backward;
    }
    // edges through triangles: the triangles of the skin are laid into small cubes, and each edge is tried against those of the cubes it lies in
    constexpr float kCube = 0.008f;
    const auto key = [](int x, int y, int z) { return static_cast<std::uint32_t>((x + 128) | (y + 128) << 9 | (z + 128) << 18); };
    const auto cube = [&](float v) { return static_cast<int>(std::floor(v / kCube)); };
    std::unordered_map<std::uint32_t, std::vector<std::uint32_t>> in;
    for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
        if (h.corner[t[k]].part != 0 || h.corner[t[k + 1]].part != 0 || h.corner[t[k + 2]].part != 0) continue;
        const Vec3 a = at[t[k]], b = at[t[k + 1]], c = at[t[k + 2]];
        for (int x = cube(std::min({a.x, b.x, c.x})); x <= cube(std::max({a.x, b.x, c.x})); ++x)
            for (int y = cube(std::min({a.y, b.y, c.y})); y <= cube(std::max({a.y, b.y, c.y})); ++y)
                for (int z = cube(std::min({a.z, b.z, c.z})); z <= cube(std::max({a.z, b.z, c.z})); ++z) in[key(x, y, z)].push_back(static_cast<std::uint32_t>(k));
    }
    for (const auto& [e_, count] : edges) {
        const std::uint32_t p = static_cast<std::uint32_t>(e_ >> 32), q = static_cast<std::uint32_t>(e_ & 0xffffffffu);
        if (h.corner[p].part != 0 || h.corner[q].part != 0) continue;
        const Vec3 o = at[p], d = at[q] - o, mid = o + d * 0.5f;
        const auto found = in.find(key(cube(mid.x), cube(mid.y), cube(mid.z)));
        if (found == in.end()) continue;
        for (const std::uint32_t k : found->second) {
            const std::uint32_t ia = t[k], ib = t[k + 1], ic = t[k + 2];
            if (ia == p || ia == q || ib == p || ib == q || ic == p || ic == q) continue;
            const Vec3 a = at[ia], u = at[ib] - a, v = at[ic] - a, c = cross(d, v);
            const float det = dot(u, c);
            if (std::abs(det) < 1e-14f) continue;
            const Vec3 s = o - a, w = cross(s, u);
            const float bu = dot(s, c) / det, bv = dot(d, w) / det, along = dot(v, w) / det;
            if (bu > 0.02f && bv > 0.02f && bu + bv < 0.98f && along > 0.02f && along < 0.98f) { ++r.through; break; }
        }
    }
    return r;
}

std::vector<Fault> lookOver(const HeadShape& h, const Face& f) {
    std::vector<Fault> out;
    const auto say = [&](const char* c, const char* what, float v) { char b[96]; std::snprintf(b, sizeof b, "%s %.2f", what, static_cast<double>(v)); out.push_back({c, b}); };
    Shaped s;
    shapeOf(h, f.shape, f.uneven, s.at);
    std::vector<Vec3> n;
    turnsOf(h, s.at, n);
    const auto m = measures(h, f);
    const auto get = [&](const char* k) { for (const auto& e : m) if (e.first == k) return e.second; return 0.0f; };
    const float between = get("between pupils"), wl = get("eye width left"), wr = get("eye width right"), inner = get("between inner corners");
    if (std::abs(place(s, h, LEyeL).y - place(s, h, LEyeR).y) > 0.0025f) say("eye alignment", "one pupil higher by mm", 1000.0f * std::abs(place(s, h, LEyeL).y - place(s, h, LEyeR).y));
    if (std::abs(wl - wr) > 2.5f) say("eye asymmetry", "widths differ by mm", std::abs(wl - wr));
    if (inner < 26.0f || inner > 42.0f) say("eye spacing", "between inner corners mm", inner);
    if (between < 52.0f || between > 74.0f) say("eye spacing", "between pupils mm", between);
    for (int e = 0; e < 2; ++e) {      // the ball within its lids and under its brow
        const Vec3 c = place(s, h, e ? LEyeR : LEyeL);
        const float front = c.z - 0.0139f * (1.0f + 0.015f * f.shape[IEyeSize]), brow = place(s, h, e ? LBrowR : LBrowL).z;
        if (front < brow - 0.0022f) say("bulging eye", "beyond the brow mm", 1000.0f * (brow - front));
    }
    const float jaw = get("jaw width"), bones = get("cheekbone width");
    if (jaw > bones * 1.08f) say("jaw", "wider than the cheekbones by mm", jaw - bones);
    if (get("nose projection") < (f.child > 0.5f ? 5.5f : f.woman > 0.5f ? 7.0f : 9.0f) || get("nose projection") > 34.0f) say("nose", "projection mm", get("nose projection"));
    if (get("lips") < 5.0f) say("lips", "flat, mm", get("lips"));
    if (get("mouth width") < 36.0f || get("mouth width") > 62.0f) say("mouth", "width mm", get("mouth width"));
    if (get("chin height") < 22.0f || get("chin height") > 56.0f) say("chin", "height mm", get("chin height"));
    float heavy = 0.0f;
    for (std::size_t k = 4; k < ILikeness; ++k) heavy += f.shape[k] * f.shape[k];
    heavy = std::sqrt(heavy / static_cast<float>(ILikeness - 4));
    if (heavy > 0.62f) say("implausible parameters", "too many measures far from the middle", heavy);
    // the net itself
    int flat = 0, turned = 0, bad = 0, stretched = 0;
    std::vector<Vec3> base;
    turnsOf(h, h.at, base);
    const auto& t = h.net[0];
    for (std::size_t k = 0; k + 2 < t.size(); k += 3) {
        const std::size_t a = t[k], b = t[k + 1], c = t[k + 2];
        if (h.corner[a].part >= 2 || h.corner[b].part >= 2 || h.corner[c].part >= 2) continue;      // (the lids' backs, the mouth and the ears fold on purpose)
        const Vec3 now = cross(s.at[b] - s.at[a], s.at[c] - s.at[a]), was = cross(h.at[b] - h.at[a], h.at[c] - h.at[a]);
        const float l = length(now), w = length(was);
        if (w < 4e-7f) continue;
        if (l < w * 0.02f) ++flat;
        else if (dot(normalize(now), normalize(was)) < -0.3f) { ++turned; if (std::getenv("MC_FOLDS")) { const Vec3 m = (s.at[a] + s.at[b] + s.at[c]) * (1.0f / 3.0f); std::printf("fold %.3f %.3f %.3f part %d\n", m.x, m.y, m.z, h.corner[a].part); } }
        if (l > w * 4.0f) ++stretched;
    }
    for (const Vec3& v : s.at) if (!std::isfinite(v.x + v.y + v.z)) ++bad;
    if (bad) say("invalid geometry", "corners not numbers", static_cast<float>(bad));
    if (flat > 12) say("degenerate triangles", "count", static_cast<float>(flat));
    if (turned > 12) say("inverted faces", "count", static_cast<float>(turned));
    if (stretched > 40) say("excessive deformation", "triangles stretched fourfold", static_cast<float>(stretched));
    return out;
}

}  // namespace lany
