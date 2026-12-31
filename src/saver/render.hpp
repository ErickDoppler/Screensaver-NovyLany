// Draws the world: brings the land, what stands on it and what grows there in from the other cores as one goes along, and lets it go again behind.
#pragma once

#include <memory>
#include <vector>

#include "core/mathx.hpp"
#include "world/land.hpp"
#include "world/library.hpp"
#include "world/place.hpp"

namespace lany {

struct Light {                       // of an hour, and its weather
    mc::Vec3 sun{0, 1, 0}, colour{1, 1, 1}, high, low, moon{0, 1, 0}, pole{0, 0.75f, -0.66f};
    float night = 0.0f, wheel = 0.0f, sunIs = 1.0f, mist = 0.1f, wet = 0.0f, rain = 0.0f, cover = 0.2f, wind = 1.0f, hour = 12.0f;
    mc::Vec2 drift;
};
struct Actor { int model; Xf at; mc::Vec3 dye{0.5f, 0.5f, 0.5f}; float seed = 0.0f, glow = 0.0f; int bones = -1; };   // from the camera; bones: where its own begin in Scene::bones
struct Puff { mc::Vec3 at; float size; mc::Vec3 tint; float thick; float kind = 0.0f, turn = 0.0f, seed = 0.0f, tall = 0.0f; };   // from the camera; kind 0 smoke, 1 a halo, 2 a drop

struct Looks { mc::Basis basis; mc::Vec3 head; float left = -1, right = 1, down = -1, up = 1; };

struct Scene {
    double x = 0, y = 0, z = 0;      // the camera
    double time = 0;
    Light light;
    std::vector<Actor> actors;
    std::vector<Xf> bones;           // nineteen to each that has any
    std::vector<Puff> puffs;         // the furthest first
    mc::Vec4 drink{0, 0, 0, 0};      // the surface in the companion's drum
    bool studio = false, wire = false, over = false; int view = 0; mc::Vec3 backdrop{0.30f, 0.30f, 0.31f};   // (the face laboratory: no world, its own wall, ways of looking)
    float fade = 1.0f, narrow = 0.0f, close = 0.95f;      // close: nearer than this things thin out
};

float lampLit(const Light& l, std::uint8_t lit, std::uint8_t seed);      // how a house's lamps burn at that hour

class Renderer {
public:
    Renderer(const Land& land, const Library& lib, const Places& places);
    ~Renderer();
    bool start();
    void stop();
    // What is near a place is brought in; whole: all of it, now. Returns how much of it is there, 0 .. 1.
    float gather(double x, double z, bool whole);
    void ahead(double x, double z);                     // a second place, that will be looked at soon
    void things(double x, double z);                    // (development) only what stands near there, now, without a picture
    void draw(const Scene& s, const Looks* looks, int n, int w, int h, const unsigned* framebuffers);
    // What stands about a place, for whoever walks there (what has not come yet is not among it).
    const std::vector<std::shared_ptr<Block>>& around(double x, double z, double far_);
    std::shared_ptr<Block> blockAt(int i, int j) const;
    void log() const;
    void ornament(int layer, const std::uint8_t* sheet);      // (the laboratory) one embroidery sheet, changed

private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};

}  // namespace lany
