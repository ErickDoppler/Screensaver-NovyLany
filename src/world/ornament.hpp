// Vyshyvanka: the embroidery of the shirts. A design is composed here as a grid of counted stitches (which thread, which kind of stitch, in every
// square of the cloth); the shader draws the threads themselves. All from a number, the same number giving the same shirt. docs/EMBROIDERY.md.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "core/mathx.hpp"

namespace lany {

constexpr int kOrnW = 256, kOrnH = 448;                        // one design's sheet, a texel a stitch
constexpr int kOrnMen = 40, kOrnWomen = 44, kOrnChildren = 12, kOrnDesigns = kOrnMen + kOrnWomen + kOrnChildren;
constexpr int kOrnRegions = 14;
extern const char* const kRegionName[kOrnRegions];

enum Wearer { kForMan = 0, kForWoman, kForChild };
// the rows of the sheet each part of the shirt is laid out in
constexpr int kChestAt = 0, kChestHigh = 160, kChestWide = 96, kBandAt = 160, kBandHigh = 72, kFieldAt = 232, kFieldHigh = 152, kCuffAt = 384, kCuffHigh = 32, kCollarAt = 416, kCollarHigh = 16;

struct Design {
    std::uint64_t seed = 0;
    int wearer = 0, region = 0, palette = 0;
    float cell = 0.0022f;                                      // metres to a stitch
    int density = 1;                                           // 0 restrained, 1 everyday, 2 festive
    int chest = 0, sleeve = 0;                                 // how each is composed
    int stitch = 1;                                            // 1 cross, 2 satin, 3 mixed
    int main = 0, second = 0, edge = 0, small = 0;             // motifs and borders taken from the library
    mc::Vec3 thread[3];
    int parts = 31;                                            // which are worked: 1 collar, 2 breast, 4 sleeve band, 8 sleeve field, 16 cuff
    int chestDown = 0, bandDown = 0;                           // millimetres the breast and the sleeve's work are set lower
};

Design designOf(std::uint64_t seed, int wearer, int region = -1);
// kOrnW x kOrnH x 4: the thread's colour (its square root) and the kind of stitch (0: bare cloth)
void paintDesign(const Design& d, std::uint8_t* rgba);
// what is wrong with a painted sheet (empty: nothing)
std::vector<std::string> checkDesign(const Design& d, const std::uint8_t* rgba);
std::string written(const Design& d);
bool readDesign(const std::string& text, Design& d);
const char* paletteName(int k);
const char* stitchName(int k);
const char* chestName(int k);
const char* sleeveName(int k);
std::string motifName(int k);                              // of the breast's figure: 0..39
std::string edgeName(int k);                               // 0..23
void paletteThreads(Design& d);                            // the threads of its palette, put in
constexpr int kPalettesCount = 14;
// What a stretch of a sheet looks like close to, `scale` points to a stitch: 0 the colour on linen, 1 where thread lies, 2 its height, 3 how the surface turns, 4 how rough, 5 which stitch.
constexpr int kMaps = 6;
extern const char* const kMapName[kMaps];
std::vector<std::uint8_t> mapOf(const std::uint8_t* squares, int width, int height, int map, int scale);      // RGB
// the worked pieces laid flat beside each other, as squares like a sheet's: breast, sleeve (band and field), cuff, collar
constexpr int kFlatW = 204, kFlatH = 184;
std::vector<std::uint8_t> flatPieces(const std::uint8_t* sheet);
// the sheets of the village's shirts, one after another: men's, women's, children's
std::vector<std::uint8_t> villageOrnaments();
int motifCount(int family);                                    // 0 geometric, 1 geometric border, 2 floral, 3 botanical border, 4 central, 5 small

}  // namespace lany
