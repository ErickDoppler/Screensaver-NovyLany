// What things are made of, painted by the program itself: squares that run on into themselves, each with its colours, its relief and its wear.
#pragma once

#include <cstdint>
#include <vector>

namespace lany {

constexpr int kStuffSize = 512;
enum StuffIs : int { SPlaster = 0, SThatch, SWood, SStones, SRock, SBark, SWeave, SMetal, SBrick, SShingle, SStraw, SFleece, SSkin, SEarth, STurf, SSand, SFolds, kStuffLayers };

struct StuffPictures {
    std::vector<std::uint8_t> colour;     // half of what the thing's own colour is multiplied by
    std::vector<std::uint8_t> relief;     // which way it leans (x, y), how rough, and how worn: bare clay, rust, the deep of a rock
};
StuffPictures paintStuff();               // all layers one after another, RGBA

}  // namespace lany
