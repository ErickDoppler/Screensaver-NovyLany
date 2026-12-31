// The world as it goes on: its hours and weather, the one who walks through it, everybody else, what falls and floats, and the cameras.
#pragma once

#include "world/neck.hpp"
#include <functional>
#include <memory>
#include <string>

#include "render.hpp"
#include "world/face.hpp"

namespace lany {

enum class Mode { Walk, Free, Place, Film };

struct Input {
    mc::Vec3 move;                   // right, up, forward: -1 .. 1
    float lookX = 0.0f, lookY = 0.0f;   // pixels
    bool fast = false, jump = false, use = false, toss = false, touched = false, headset = false;
    mc::Vec3 gaze{0, 0, -1};         // where the wearer of a headset looks
};
struct Cues {                        // what there is to be heard
    float sea = 0, river = 0, wind = 0, leaves = 0, wet = 0, birds = 0, crickets = 0, frogs = 0, gulls = 0, engine = 0, hum = 0, mill = 0, village = 0, speed = 0, bellNear = 0;
    float seaPan = 0;
    int steps = 0, splashes = 0, knocks = 0, bells = 0, bleats = 0, clucks = 0;
    int under = 0;                   // the last step's ground: 0 earth, 1 grass, 2 boards, 3 water, 4 sand
};

// The face laboratory's table: heads standing by themselves, seen with the world's own shapes, skin and light.
struct LabHead { Face face; Expression expr{}; mc::Vec3 at; float turn = 0.0f, gazeX = 0.0f, gazeY = 0.0f; bool own = false; NeckProfile neck{}; float headTurn = 0.0f, headNod = 0.0f; };
// And a whole body in a shirt: wearer 0 man, 1 woman, 2 child; shirt: which embroidery sheet; look: what of it is held before the eye (0 front or back, 1 sleeve, 2 collar, 3 cuff).
// (own: this face and this neck, not the lab mannequin's usual; look 4: the neck)
struct LabBody { int wearer = 1, shirt = 0, look = 0; mc::Vec3 at; float turn = 0.0f; bool own = false; Face face{}; NeckProfile neck{}; float headTurn = 0.0f, headNod = 0.0f; };
struct LabScene {
    std::vector<LabHead> heads;
    std::vector<LabBody> bodies;
    mc::Vec3 eye, backdrop{0.3f, 0.3f, 0.31f};
    Light light;
    bool dress = false, wire = false, over = false;
    int view = 0;
    double time = 0;
};

class World {
public:
    // Draws them; gives back, for each, where the head's own places (about its middle) stand, measured from the eye.
    std::vector<Xf> lab(const LabScene& v, const Looks& look, int w, int h);
    const HeadShape* headShape() const;
    void shirt(int layer, const std::uint8_t* sheet);      // (the laboratory)
    World();
    ~World();
    void prepare();                  // on another thread
    float ready() const;
    bool start();                    // with the picture's context
    void stop();
    void advance(float dt, const Input& in);
    void draw(const Looks* looks, int n, int w, int h, const unsigned* framebuffers, float fade, float narrow);
    Looks look(float aspect, float zoom) const;

    void choose(int camera);         // 0 .. 9
    void toFilm();
    void seize();                    // the keys take the camera from where it is
    const char* onward();            // F: the walk goes on by itself; again: from the next place. What to say
    void nextHour();
    void setHour(float h);
    float hour() const;
    void slower();
    void faster();
    void nearer(float by);           // the wheel, behind the walker
    const char* use();               // E: to take, to put down, to ride
    const char* call();              // C: the cart

    Mode mode() const;
    int camera() const;
    int cuts() const;
    float cameraYaw() const;
    float speed() const;
    float lit() const;               // 0 while one place gives way to another
    bool riding() const;
    bool autopilot() const;
    std::string whereabouts() const; // the nearest place's name
    Cues cues() const;
    void log() const;

    // (development)
    void put(double x, double y, double z, float yaw, float pitch);   // the free camera there; y above the ground
    void place(double x, double z, float yaw);                        // the walker there
    void weather(float rain, float cover);
    void settle();                   // everything about the camera, now
    void survey(const char* to);     // walks the whole way without pictures, and tells what it met
    double x() const;
    double z() const;

private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};

}  // namespace lany
