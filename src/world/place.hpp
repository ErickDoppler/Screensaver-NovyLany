// What stands where. The land says where places, roads and fields are; from that every house, fence, tree and lamp follows, and who works or grazes there.
#pragma once

#include <memory>

#include "world/land.hpp"
#include "world/library.hpp"

namespace lany {

constexpr double kBlock = 128.0;      // metres: things are kept and drawn by squares of that

struct Thing {                        // 48 bytes; `at` from its square's corner (y as it is)
    Vec3 at, grow{1, 1, 1};
    std::int16_t turn[4] = {0, 0, 0, 32767};
    std::uint8_t dye[3] = {128, 128, 128};   // square root of the colour
    std::uint8_t seed = 0;
    std::uint16_t model = 0;
    std::uint8_t lit = 0;             // does somebody live there: when the lamp goes out, 0 never lit
    std::uint8_t how = 0;             // kSwims, kTurns
};
enum : std::uint8_t { kSwims = 1, kTurns = 2 };   // rides on the water; a mill's sails

enum class Does : std::uint8_t { Stand, Sit, Hoe, Rake, Walk, Fish, Carry, Smith, Reap, Tend, Lean };
struct Soul { D2 at; float yaw = 0.0f, room = 0.0f; Does does = Does::Stand; std::uint8_t who = 0; bool she = false, machine = false; std::uint64_t seed = 0; float up = 0.0f; };   // up: what he stands or sits on, over the ground; below -100: not the ground but this + 1000 
enum class Kin_ : std::uint8_t { Sheep, Hen, Wader, Grazer, Spider, Drone, Carrier, Autocart, Duck, Oxen, Cock, Chick, Cat, Dog };
struct Beast { D2 at; float room = 10.0f; Kin_ kind = Kin_::Sheep; std::uint64_t seed = 0; };
struct Lamp { D2 at; float y = 0.0f; bool window = false; };
struct Loose { D2 at; float y = 0.0f, yaw = 0.0f; std::uint16_t model = 0; };
struct Smoke { D2 at; float y = 0.0f; std::uint64_t seed = 0; };
struct Engine_ { D2 at; float yaw = 0.0f; std::uint64_t seed = 0; };        // a harvester, and the way it goes

struct Block {
    int i = 0, j = 0;                 // times kBlock: its corner
    double x = 0, z = 0;              // that corner
    float low = 0.0f, high = 0.0f;
    std::vector<Thing> things;        // the far-seen ones first
    std::vector<std::uint16_t> hard;  // those that stop a walker
    std::size_t big = 0;              // how many of the first are seen from further than 700 m
    std::vector<Soul> souls;
    std::vector<Beast> beasts;
    std::vector<Lamp> lamps;
    std::vector<Loose> loose;
    std::vector<Smoke> smokes;
    std::vector<Engine_> engines;
};

class Places {
public:
    Places(const Land& land, const Library& lib) : land_(land), lib_(lib) {}
    std::shared_ptr<Block> block(int i, int j) const;       // made anew each time; on any thread
    std::shared_ptr<Block> landmarks(int i, int j, float least) const;   // of a place and its roads: what is seen from further than that; i, j are the place's, everything from its own middle
    void forget(int i, int j, int far) const;               // plans of places further off than that

private:
    struct Laid { Thing t; D2 at; };
    struct Taken { D2 at; float r; };
    struct Plan { std::vector<Laid> things; std::vector<Taken> taken; std::vector<Soul> souls; std::vector<Beast> beasts; std::vector<Lamp> lamps; std::vector<Loose> loose; std::vector<Smoke> smokes; std::vector<Engine_> engines; };
    const Land& land_;
    const Library& lib_;
    mutable std::mutex lock_;
    mutable std::map<std::pair<int, int>, std::shared_ptr<const Plan>> plans_;
    std::shared_ptr<const Plan> plan(int i, int j) const;
    struct Maker;
};

void turnTo(Thing& t, const mc::Basis& b);

}  // namespace lany
