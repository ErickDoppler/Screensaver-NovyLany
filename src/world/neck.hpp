// Whose neck it is: one record, the same from the same number, sex, years and build. It moves the twelve neck shapes of the head
// (tools/gnm/convert.py neck_deltas), says how low the head sits, and how creased the skin is. docs/NECK.md.
#pragma once

#include <array>
#include <cstdint>
#include <sstream>
#include <string>

#include "core/mathx.hpp"
#include "core/rng.hpp"
#include "world/head.hpp"

namespace lany {

struct NeckProfile {
    std::uint64_t seed = 0;
    float years = 30.0f, woman = 0.0f;
    float build = 0.0f;                                   // -1 lean .. 1 heavy
    float muscle = 0.35f;                                 // 0 .. 1
    // the neck's own measures, about the usual for such a person: -1 .. 1
    float length = 0.0f, width = 0.0f, depth = 0.0f, around = 0.0f, curve = 0.0f, foot = 0.0f;
    float scm = 0.0f, trapezius = 0.0f, larynx = 0.0f, submental = 0.0f, nape = 0.0f, sag = 0.0f, asym = 0.0f;
    float soft = 0.0f;                                    // soft tissue under the skin, -1 .. 1
    float elastic = 1.0f;                                 // 1 firm .. 0 slack
    float wrinkle = 0.0f;                                 // 0 .. 1
    float detail = 0.5f;                                  // the grain of its skin, 0 .. 1
};

// The one list of what can be set by hand, for the laboratory, the file and the checks.
struct NeckKnob { const char* name; float NeckProfile::*at; float low, high; };
inline constexpr int kNeckKnobs = 21;
inline const std::array<NeckKnob, kNeckKnobs> kNeckKnob = {{
    {"age, years", &NeckProfile::years, 1, 90}, {"womanliness", &NeckProfile::woman, 0, 1}, {"body build", &NeckProfile::build, -1, 1}, {"muscle", &NeckProfile::muscle, 0, 1},
    {"length", &NeckProfile::length, -1, 1}, {"width", &NeckProfile::width, -1, 1}, {"depth", &NeckProfile::depth, -1, 1}, {"circumference", &NeckProfile::around, -1, 1},
    {"cervical curve", &NeckProfile::curve, -1, 1}, {"lower flare", &NeckProfile::foot, -1, 1}, {"side muscles", &NeckProfile::scm, -1, 1}, {"trapezius", &NeckProfile::trapezius, -1, 1},
    {"larynx", &NeckProfile::larynx, -1, 1}, {"under the chin", &NeckProfile::submental, -1, 1}, {"nape", &NeckProfile::nape, -1, 1}, {"slack skin", &NeckProfile::sag, 0, 1},
    {"unevenness", &NeckProfile::asym, -1, 1}, {"soft tissue", &NeckProfile::soft, -1, 1}, {"skin spring", &NeckProfile::elastic, 0, 1}, {"creases", &NeckProfile::wrinkle, 0, 1},
    {"skin grain", &NeckProfile::detail, 0, 1},
}};

inline NeckProfile neckOf(std::uint64_t seed, float years, float woman, float build) {
    NeckProfile n;
    n.seed = seed, n.years = years, n.woman = woman, n.build = mc::clampf(build, -1.0f, 1.0f);
    mc::Rng dice(seed ^ 0x6e65636b6e65636bull, 31);
    const auto about = [&dice] { return dice.range(-0.5f, 0.5f) + dice.range(-0.5f, 0.5f); };      // most lie near the middle
    const float old = mc::smoothstep(45.0f, 80.0f, years), grown = mc::smoothstep(10.0f, 19.0f, years), man = (1.0f - woman) * grown;
    n.muscle = mc::saturate(0.30f + 0.18f * man + 0.55f * about() - 0.15f * old - 0.25f * (1.0f - grown));
    n.length = 0.8f * about(), n.width = 0.7f * about(), n.depth = 0.6f * about(), n.around = 0.5f * about(), n.curve = 0.6f * about() + 0.25f * old;
    n.foot = 0.7f * about(), n.trapezius = 0.9f * (n.muscle - 0.35f) + 0.3f * about(), n.nape = 0.6f * about() + 0.25f * n.build;
    n.soft = mc::clampf(0.75f * n.build + 0.35f * about() + 0.45f * (1.0f - grown), -1.0f, 1.0f);
    // the side muscles show with muscle and leanness, and in the old who are lean
    n.scm = mc::clampf(1.1f * (n.muscle - 0.35f) - 0.55f * n.soft + 0.25f * old - 0.5f * (1.0f - grown), -1.0f, 1.0f);
    n.larynx = mc::clampf((man > 0.5f ? 0.40f : -0.15f) * grown + 0.45f * about() - 0.3f * (1.0f - grown), -1.0f, 1.0f);
    n.submental = mc::clampf(0.6f * std::max(n.build, -0.4f) + 0.30f * about() + 0.25f * old + 0.3f * (1.0f - grown), -1.0f, 1.0f);
    n.elastic = mc::saturate(1.0f - mc::smoothstep(25.0f, 85.0f, years) * (0.85f + 0.3f * about()));
    n.sag = mc::saturate(old * (0.55f + 0.7f * about()) + 0.2f * old * std::max(n.build, 0.0f));
    n.wrinkle = mc::saturate((0.7f * mc::smoothstep(32.0f, 75.0f, years) + 0.25f * about() * grown) * (1.0f - 0.3f * std::max(n.build, 0.0f)));
    n.asym = 0.6f * about(), n.detail = mc::saturate(0.45f + 0.3f * old + 0.3f * about());
    return n;
}

// The shapes are added to the neck as GNM made it. Reshaping that neck's surface instead (NECK_EDITS in tools/gnm/convert.py) made it worse and is off.
// Sizes aim near ANSUR II (398 mm round for men, 330 for women; soldiers, so a little more than farming folk) and about 270 mm at eight years.
// GNM's own neck is thinner than a grown man's, so grown necks are widened; a child's head is enlarged 1.36 times, and its neck with it, taken in
// again here. The shapes' full reach is 20% of the width and 18% of the depth. tools/faces.cpp measures the result (lanyfaces neck).
inline std::array<float, kNeck> neckShapes(const NeckProfile& n) {
    const float grown = mc::smoothstep(10.0f, 19.0f, n.years), little = 1.0f - grown, womanly = n.woman * grown;
    const auto held = [](float v) { return mc::clampf(v, -1.0f, 1.0f); };
    const float manly = (1.0f - n.woman) * grown;
    return {held(0.55f * n.width + 0.45f * n.around + 0.15f * manly + 0.02f * womanly - 1.05f * little + 0.20f * n.muscle * manly),
            held(0.55f * n.depth + 0.45f * n.around + 0.15f * manly - 0.03f * womanly - 1.0f * little),
            held(n.foot - 0.2f * womanly - 0.3f * little),
            // (a muscle or a cartilage can be hidden, but not turned inside out: below nought these go only a little way. At rest the side
            // muscles add nothing to the soft slant the neck already has: they stand out only with much muscle and little flesh over it)
            mc::clampf(0.6f * std::max(n.scm - 0.10f, 0.0f), 0.0f, 0.6f) * (1.0f - 0.75f * little), mc::clampf(n.larynx * (1.0f - 0.35f * womanly) * (1.0f - 0.7f * little), -0.4f, 1.0f),
            mc::clampf(n.trapezius, -0.4f, 1.0f), mc::clampf(n.submental, -0.3f, 1.0f), held(n.nape), held(n.sag * (1.15f - 0.4f * n.elastic)),
            held(n.asym), held(n.curve), held(n.soft - 0.2f * n.muscle - 0.45f * little)};
}

// How much lower than it was made the head stands, metres in the body's own measure: a child's short neck, and each one's own length. The neck's
// skin takes this up over 70 mm, so more than about 40 mm would fold it.
inline float neckDrop(const NeckProfile& n) {
    const float grown = mc::smoothstep(8.0f, 19.0f, n.years);
    return mc::clampf(mc::lerp(0.022f, mc::lerp(0.0f, 0.004f, n.woman), grown) - 0.010f * n.length, -0.012f, 0.038f);
}

inline std::string written(const NeckProfile& n) {
    std::ostringstream o;
    o << "neck 1\nseed " << n.seed << "\n";
    for (const NeckKnob& k : kNeckKnob) o << "\"" << k.name << "\" " << n.*k.at << "\n";
    return o.str();
}
inline bool readNeck(const std::string& text, NeckProfile& n) {
    std::istringstream in(text);
    std::string word;
    int version = 0;
    if (!(in >> word >> version) || word != "neck" || version != 1 || !(in >> word >> n.seed) || word != "seed") return false;
    for (std::string line; std::getline(in, line);) {
        const std::size_t a = line.find('"'), b = line.rfind('"');
        if (a == std::string::npos || b <= a) continue;
        const std::string name = line.substr(a + 1, b - a - 1);
        for (const NeckKnob& k : kNeckKnob) if (name == k.name) { float v = 0; std::istringstream(line.substr(b + 1)) >> v; n.*k.at = mc::clampf(v, k.low, k.high); }
    }
    return true;
}

}  // namespace lany
