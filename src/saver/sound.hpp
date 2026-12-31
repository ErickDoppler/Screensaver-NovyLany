// What there is to be heard, made as it is heard: wind, waves, birds, steps, a bell. No recording is played.
#pragma once
#include <memory>
#include "world.hpp"
namespace lany {
class Sound {
public:
    Sound();
    ~Sound();
    bool start();
    void stop();
    void hear(const Cues& c, float loud);
    void render(const char* wav, const Cues& c, float seconds);      // (development) to a file, not to the ears
private:
    struct Impl;
    std::unique_ptr<Impl> p_;
};
}  // namespace lany
