// Everything that can stand, walk or fly in this world, made once at the start (docs/WORLD-PLAN.md, 4).
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "world/shape.hpp"

namespace lany {

struct Set { int first = 0, many = 0; int pick(std::uint64_t h) const { return first + static_cast<int>(h % static_cast<std::uint64_t>(many > 0 ? many : 1)); } };

// Somebody's parts, each about the joint it turns on. Everybody looks along -z.
// What is carried (props.cpp).
enum Prop { PCrook = 0, PStick, PLantern, PBasket, PSack, PBook, PDoll, PHorse, PJug, PRadio, PFlask, PSickle, PRope, PCabbage, kProps };
struct Folk {
    int body = -1, head = -1, arm = -1, fore = -1, thigh = -1, shin = -1, skirt = -1;
    int whole = -1;                   // or all of it in one, bent by its bones (world/body.hpp)
    std::vector<Xf> back;             // from where each bone was when it was made
    float size = 1.0f; bool exact = false, child = false, she = false;
    float age = 0.4f, face = 1.6f;    // face: how high the middle of its head was when it was made
    mc::Vec3 skin{0.47f, 0.262f, 0.176f}, locks{0.070f, 0.042f, 0.024f}, iris{0.10f, 0.085f, 0.055f};      // its own colours
    float nose = 0.0f, jawed = 0.0f, stubble = 0.0f;       // what its sheet says of its face
    float hip = 0.92f, shoulder = 0.50f, wide = 0.19f, neck = 0.56f, armLong = 0.29f, legLong = 0.44f, hipWide = 0.10f;
};

// A beast's bones: a body, a neck and a head, a tail in two, and two or four legs of two bones each (world/creature.hpp).
enum CreatureBone { CBody = 0, CNeck, CJaw, CHead, CTail, CTail2, CThigh, CShin = CThigh + 4, kCreatureBones = 15 };
struct Creature {
    int model = -1, legs = 4;
    Vec3 hip[4], knee[4], foot[4], pole[4], neck, head, tail, tail2;
    float l1[4] = {}, l2[4] = {};
    Xf back[kCreatureBones];
    struct Stance {
        Vec3 foot[4] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}};      // where each stands, from its own place
        float down = 0.0f, pitch = 0.0f, roll = 0.0f;                    // the body
        float neckUp = 0.0f, neckTurn = 0.0f, headUp = 0.0f, headTurn = 0.0f, tailUp = 0.0f, tailTurn = 0.0f, tailCurl = 0.0f;
    };
    void leg(int k, Vec3 h, Vec3 f, float a, float b, Vec3 to);
    void bones(const Stance& s, Xf (&o)[kCreatureBones]) const;
    void done();
};

struct Library {
    std::vector<Model> all;
    // the village
    Set khata, barn, shed, well, crane, wattle, picket, gate, bench, haystack, woodpile, cart, autocart, laundry, hive, lantern, church, millBody, millSails, greenhouse, smithy, stall;
    Set barrel, basket, crate, pumpkin, can, hayroll;      // what can be pushed about, and thrown
    // the shore
    Set lighthouse, pier, rowboat, fisher, nets, stack, pillar, boathouse;
    // the second atlas
    Set whiteChurch, shrine, stoneGate, wagon, oven, outhouse, table, armWell, duck, lilies, signpost, rail, woodBridge, solar, halt, storehouse;
    // the old and the new
    Set ruinArch, ruinWall, ruinTower, stoneWall, bridge, standing, harvester, reel, drone, airship, fortress, spider;
    // what grows
    Set oak, birch, poplar, willow, apple, cherry, pine, bush, kalyna, hollyhock, sunflower, boulder, crag, stump, reeds;
    // what lives
    std::vector<Folk> men, women, hands, plain;          // plain: a man, a woman and a child in the shirt alone, for the laboratory                    // hands: the machines that work the fields on two legs
    Folk walker;
    std::vector<std::uint8_t> ornaments;                   // the sheets of the shirts' embroidery (world/ornament.hpp)
    std::shared_ptr<const struct HeadShape> head; int headModel = -1;      // the one head (world/head.hpp), for everybody
    std::array<int, kProps> prop = [] { std::array<int, kProps> a{}; a.fill(-1); return a; }();
    int walkerCane = -1, hoe = -1, rake = -1, sheaf = -1, rod = -1, bucket = -1, hammer = -1, basketHeld = -1;
    std::vector<Creature> cats, birds;                      // beasts.cpp: cats of four coats; a cock, a brown hen, a barred one, a chick
    Creature ironDog, oxen;
    int dogBody = -1, dogThigh = -1, dogShin = -1, carrierBody = -1;
    Set sheep, wader;
    int gullBody = -1, gullArm = -1, gullHand = -1, songBody = -1, songWing = -1;
    int grazerBody = -1, grazerNeck = -1, grazerThigh = -1, grazerShin = -1;

    void make();                                            // on all cores
    double millions() const;                                // of triangles, for the log
};

// (each file of them)
void makeVillage(Library& l);
void makeNature(Library& l);
void makeShore(Library& l);
void makeLife(Library& l);
void makeBeasts(Library& l);
void makeAtlas(Library& l);
void makeFortress(Library& l);

inline int keep(Library& l, Model&& m) { l.all.push_back(std::move(m)); return static_cast<int>(l.all.size()) - 1; }
template <class Make> Set several(Library& l, int many, const Make& make) {
    Set s{static_cast<int>(l.all.size()), many};
    for (int k = 0; k < many; ++k) l.all.push_back(make(k));
    return s;
}

// The plants' pictures, painted by the program itself: kLeafLayers squares of kLeafSize, RGBA, each with its smaller ones.
constexpr int kLeafSize = 512, kLeafLayers = 21, kLeafMips = 10;
enum LeafLayer { LOak = 0, LBirch, LWillow, LPine, LGrass, LWheat, LPoppy, LCornflower, LDaisy, LSunflower, LTall, LHolly, LRye, LNettle, LFlax, LYellow, LApple, LReed, LSunHead, LBuckwheat, LSunPlant };
std::vector<std::vector<std::uint8_t>> paintLeaves();       // [mip] all layers one after another

void makePeople(Library& l);
void makeProps(Library& l);
}  // namespace lany
