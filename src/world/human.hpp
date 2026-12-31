// Who somebody is: everything that tells one person from the next, drawn once from a number and always the same from the same number.
// The body and the clothes come from the cast (people.cpp); this is what bends that body, that face and those colours into one person.
#pragma once

#include <algorithm>
#include <array>
#include <cstdint>

#include "core/rng.hpp"
#include "world/face.hpp"
#include "world/shape.hpp"

namespace lany {

// What passes over it.
enum FaceMove { MJaw = 0, MSmile, MBrows, MKnit, MBlink, MGazeX, MGazeY, kMoves };

struct HumanProfile {
    std::uint64_t id = 0;
    int archetype = 0;               // which of the cast: age, sex, build and wardrobe
    float height = 1.0f, broad = 1.0f, limbs = 1.0f, stoop = 0.0f;
    Face face{};
    Vec3 skin{1, 1, 1}, hair{1, 1, 1}, shirt{1, 1, 1}, cloth{1, 1, 1};      // by how much each differs from the cast's
    float dirt = 0.0f;

    void validate() {
        height = std::clamp(height, 0.93f, 1.07f), broad = std::clamp(broad, 0.72f, 1.14f), limbs = std::clamp(limbs, 0.74f, 1.10f), stoop = std::clamp(stoop, 0.0f, 0.30f);
    }
};

inline HumanProfile humanOf(std::uint64_t id, int archetype, bool she, float age, bool child, bool exact) {
    HumanProfile h;
    h.id = id, h.archetype = archetype;
    mc::Rng dice(id ^ 0x6c6f6f6b736c696bull, 77);
    const auto about = [&dice] { return dice.range(-1.0f, 1.0f) * 0.5f + dice.range(-1.0f, 1.0f) * 0.5f; };      // most lie near the middle
    h.face = faceOfSeed(id, she, age, child ? 1.0f : 0.0f);
    h.height = exact ? 1.0f : 1.0f + 0.045f * about();
    const float build = buildOf(id) * (child ? 0.45f : 1.0f);      // (skinny people among them, and stout ones)
    h.broad = 1.0f + (build < 0.0f ? 0.24f : 0.13f) * build + 0.02f * about(), h.limbs = 1.0f + (build < 0.0f ? 0.24f : 0.06f) * build + 0.03f * about();
    h.stoop = age > 0.8f ? 0.16f * dice.range(0.0f, 1.0f) * dice.range(0.3f, 1.0f) : 0.0f;      // not everyone old is bent
    const float sunned = about(), red = about(), l = 1.0f + 0.10f * sunned;
    h.skin = {l * (1.0f + 0.02f * red), l * (1.0f - 0.05f * red + 0.03f * sunned), l * (1.0f - 0.07f * red - 0.02f * sunned)};
    const float dark = age > 0.8f ? dice.range(0.75f, 1.15f) : dice.range(0.45f, 1.15f), warm = 0.06f * about();
    h.hair = {dark * (1.0f + warm), dark, dark * (1.0f - warm)};
    const float w = dice.range(0.82f, 1.08f), y = 0.05f * about();
    h.shirt = {w * (1.0f + y), w, w * (1.0f - y)};
    const float d = dice.range(0.72f, 1.40f), hue = 0.16f * about();
    h.cloth = {d * (1.0f + hue), d, d * (1.0f - hue)};
    h.dirt = dice.range(0.0f, 1.0f);
    h.validate();
    return h;
}

}  // namespace lany
