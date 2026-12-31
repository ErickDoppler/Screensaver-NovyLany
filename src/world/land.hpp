// The land: hills, shore, rivers, places, roads, fields. Endless, and never stored: all of it follows from where one stands and one seed (docs/WORLD-PLAN.md).
//
// x is east, z is south (the sea lies there), y is up, metres. Doubles where a place in the world is meant: a float has no centimetres left a hundred kilometres out.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>
#include <vector>

#include "core/mathx.hpp"

namespace lany {

struct D2 { double x = 0.0, z = 0.0; };

enum class Kind : std::uint8_t { Village, Harbour, Cliffs, Lighthouse, Meadow, Farm, Harvest, Mills, Ruins, Forest, Church, Orchard, Fields, Plateau, Khutir };
const char* nameOf(Kind k);

constexpr double kLattice = 1500.0;   // metres from one place to the next

struct Site {
    int i = 0, j = 0;                 // the lattice: east, and inland from the shore (0)
    Kind kind = Kind::Fields;
    D2 at;
    float radius = 120.0f, level = 0.0f;
    std::uint64_t seed = 0;
    int homes = 0;                    // how many houses, about
    bool market = false, gone = false;   // gone: another lies too near, nothing is there
    int stop = -1;                    // its number on the loop, or -1
    std::string name;
};

struct Bridge { D2 at; float yaw, half, y0, y1; };   // yaw: the road's; its ends' heights, back and front
struct Road {
    std::vector<D2> p;
    std::vector<float> s, y;          // metres from its start; the ground there
    float half = 1.7f;                // half its width
    bool lane = false, loop = false;
    int from[2] = {0, 0}, to[2] = {0, 0};
    std::vector<Bridge> bridges;
    double x0 = 0, z0 = 0, x1 = 0, z1 = 0;
    float length() const { return s.empty() ? 0.0f : s.back(); }
    D2 at(float metres, float* yaw = nullptr) const;   // yaw as basisFromYawPitch has it: 0 looks north, a quarter turn looks east
};
struct Pond { D2 at; float r, level; };
struct Cell {                         // a place, the roads that begin there (to the east, inland, its own lanes)
    Site site;
    std::vector<std::shared_ptr<const Road>> roads;
    std::vector<Pond> ponds;
};

enum class Crop : std::uint8_t { None, Wheat, Rye, Sunflower, Flax, Barley, Plough, Clover, Buckwheat, Meadow, Bloom };
struct Parcel { Crop crop = Crop::None; float edge = 0.0f, blockEdge = 0.0f; std::uint64_t id = 0; float yaw = 0.0f, fork = 1e9f; };   // fork: how near two roads are at once, their distances together
   // edge: metres to where the next one begins

struct RoadNear { float d = 1e9f, half = 0.0f, y = 0.0f, s = 0.0f, yaw = 0.0f, bridge = 1e9f; bool lane = false; };   // bridge: metres from the end of one

struct Ground {
    mc::Vec3 tint{0.1f, 0.15f, 0.05f};
    float road = 0.0f, crop = 0.0f, sand = 0.0f, flowers = 0.0f, forest = 0.0f, village = 0.0f, fringe = 0.0f;   // fringe: a wood's edge, all bushes and tall grass
    Parcel parcel;
};

class Land {
public:
    explicit Land(std::uint64_t seed);

    // What bears on a rectangle: gathered once, asked many times.
    struct Near {
        double x0 = 0, z0 = 0, x1 = 0, z1 = 0;
        std::vector<std::shared_ptr<const Cell>> cells;
        struct Seg { std::shared_ptr<const Road> road; int k; };
        std::vector<Seg> segs;
        bool far = false;             // for ground seen from kilometres off: fields need not know how near a wood is
        int n = 0;                    // its buckets, n by n
        std::vector<std::vector<std::uint16_t>> bucket;
        struct Far { std::shared_ptr<const Road> road; D2 a, b; float s0, s1; };   // the roads once more, coarsely, for the fields that lie along them
        std::vector<Far> fars;
        int m = 0;
        std::vector<std::vector<std::uint16_t>> wide;
    };
    Near near(double x0, double z0, double x1, double z1, bool roads = true) const;

    double coast(double x) const;                                   // the z where the land ends, but for its small crags
    float inland(double x, double z) const { return static_cast<float>(coast(x) - z); }
    float cliff(double x) const;                                    // how high the shore stands
    double river(double x, double z, float* half = nullptr) const;  // metres to the middle of the nearest river, 1000 where none is near
    float height(const Near& n, double x, double z) const;
    RoadNear road(const Near& n, double x, double z) const;
    void ground(const Near& n, double x, double z, float h, float slope, Ground& out) const;
    float forest(const Near& n, double x, double z) const;
    float wood(const Near& n, double x, double z, int octaves = 6) const;   // how deep in one: fields end at 0.10, its bushes thicken to 0.18, beyond that stand trees
    float toWood(double x, double z) const;          // metres to the bushes of the nearest one, below 0 within; measured up to 200
    Parcel parcel(const Near& n, double x, double z) const;

    std::shared_ptr<const Cell> cell(int i, int j) const;
    static int cellI(double x);
    int cellJ(double x, double z) const;
    std::shared_ptr<const Road> between(int i, int j, int i2, int j2) const;   // the road from one place to its neighbour, if there is one (it may run the other way)
    std::vector<std::pair<int, int>> neighbours(int i, int j) const;           // where one can go from there by road

    std::vector<std::pair<std::shared_ptr<const Road>, bool>> ways(int i, int j) const;   // the roads that meet there and its lanes; true: it is the road's far end
    struct Stop { int i, j; Kind kind; const char* name; };
    static const std::vector<Stop>& loop();
    static const std::vector<std::pair<std::pair<int, int>, std::pair<int, int>>>& exits();   // the six roads that leave the loop for the mainland
    static bool onLoop(int i, int j, int i2, int j2);

private:
    std::uint64_t seed_;
    mutable std::mutex lock_;
    mutable std::map<std::pair<int, int>, std::shared_ptr<const Cell>> cells_;
    mutable std::map<std::pair<int, int>, std::shared_ptr<const Site>> sites_;

    struct Woods { float d[33 * 33]; };       // 512 m of land: how far it is to a wood, every 16 m
    mutable std::mutex woodLock_;
    mutable std::map<std::pair<int, int>, std::shared_ptr<const Woods>> woods_;
    std::shared_ptr<const Woods> woods(int i, int j) const;

    // Rivers: every one flows into another or into the sea. A net of nodes, each of which drains into one of the two below it; so they join on the way, and grow.
    struct Mouth { double x, z; float half, fan; int arms; bool there; };      // where its delta begins, and how far that spreads to each side
    struct Stream { std::vector<D2> p; std::vector<float> half; double x0, z0, x1, z1; };
    struct Waters { struct Bit { D2 a, b; float h0, h1; }; std::vector<Bit> bits; std::vector<std::uint16_t> at[64]; };      // 512 m of land, in squares of 64
    mutable std::mutex riverLock_;
    mutable std::map<std::pair<int, int>, int> drains_;
    mutable std::map<std::pair<int, int>, std::shared_ptr<const std::vector<Stream>>> streams_;
    mutable std::map<std::pair<int, int>, std::shared_ptr<const Waters>> waters_;
    double shoreline(double x) const;          // the coast without its deltas
    D2 node(int k, int l) const;
    int below(int k, int l) const;
    int drains(int k, int l, int deep = 9) const;      // how much runs together there; under 2 there is no river yet
    float wide(int k, int l) const;
    Mouth mouth(int k) const;
    float delta(double x, double z, float s) const;    // 0 .. 1
    std::shared_ptr<const std::vector<Stream>> streams(int k, int l) const;
    std::shared_ptr<const Waters> waters(int i, int j) const;

    Kind kindOf(int i, int j) const;
    D2 placeOf(int i, int j) const;
    float raw(double x, double z) const;
    float settled(const std::vector<std::shared_ptr<const Site>>& near, double x, double z) const;
    std::shared_ptr<const Site> site(int i, int j) const;
    bool lost(int i, int j) const;
    bool joined(int i, int j, int i2, int j2) const;
    std::shared_ptr<Road> lay(int i, int j, int i2, int j2) const;
    void finish(Road& r) const;
};

// Noise of the land's own, -1 .. 1, the same on every machine.
float landNoise(double x, double z, std::uint64_t seed);
float landFbm(double x, double z, std::uint64_t seed, int octaves);

}  // namespace lany
