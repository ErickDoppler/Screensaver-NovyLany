#include "sound.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <mutex>
#include <vector>

#include "core/log.hpp"

using namespace mc;

namespace lany {
namespace {
constexpr float kRate = 48000.0f, kStep = 1.0f / kRate;

struct Low { float v = 0; float at(float x, float hz) { v += (x - v) * (1.0f - std::exp(-kTau * hz * kStep)); return v; } };
struct Band {      // a state-variable filter
    float a = 0, b = 0;
    float at(float x, float hz, float q) { const float f = 2.0f * std::sin(kPi * std::min(hz, 11000.0f) * kStep); a += f * b; const float h = x - a - b / q; b += f * h; return b; }
};
struct Voice { int kind = -1; float t = 0, pan = 0, loud = 0, pitch = 1, length = 1, extra = 0; float ph = 0, ph2 = 0; Low low; Band band; };
}  // namespace

struct Sound::Impl {
    SDL_AudioStream* stream = nullptr;
    std::mutex lock;
    Cues want, now;
    float loud = 0, loudNow = 0;
    int steps = 0, splashes = 0, knocks = 0, bells = 0;
    int doSteps = 0, doSplash = 0, doKnock = 0, doBell = 0;
    std::uint32_t r = 2463534242u;
    double time = 0;
    Low wl[2], wl2[2], sl[2], sl2[2], ll[2], rl[2], out1[2];
    Band wb[2], lb[2], hb[2], rb[2], vb[2];
    float engine = 0, engine2 = 0, mill = 0, cricket = 0;
    std::vector<Voice> voices = std::vector<Voice>(40);
    std::vector<float> echo = std::vector<float>(2 * 24000, 0.0f);
    std::size_t echoAt = 0;

    float unit() { r ^= r << 13, r ^= r >> 17, r ^= r << 5; return static_cast<float>(r >> 8) * (1.0f / 16777216.0f); }
    float noise() { return unit() * 2.0f - 1.0f; }
    void begin(int kind, float loud_, float pan, float pitch, float length, float extra = 0.0f) { for (Voice& v : voices) if (v.kind < 0) { v = {}, v.kind = kind, v.loud = loud_, v.pan = pan, v.pitch = pitch, v.length = length, v.extra = extra; return; } }

    float voice(Voice& v) {
        const float t = v.t, u = t / v.length;
        v.t += kStep;
        if (u >= 1.0f) { v.kind = -1; return 0.0f; }
        switch (v.kind) {
            case 0: {      // a step: heel and sole; earth, grass, boards, water, sand
                const int under = static_cast<int>(v.extra);
                const float n = noise(), hit = std::exp(-t * 70.0f) + 0.55f * std::exp(-std::max(t - 0.075f, 0.0f) * 60.0f) * (t > 0.075f ? 1.0f : 0.0f);
                if (under == 2) return (0.55f * std::sin(kTau * 138.0f * v.pitch * t) * std::exp(-t * 32.0f) + 0.25f * std::sin(kTau * 262.0f * v.pitch * t) * std::exp(-t * 45.0f) + v.low.at(n, 900.0f) * hit * 0.8f);
                if (under == 3) return v.band.at(n, (700.0f + 900.0f * u) * v.pitch, 1.6f) * std::exp(-t * 9.0f) * 0.55f * std::min(t * 60.0f, 1.0f);
                if (under == 1) return v.band.at(n, 2600.0f * v.pitch, 0.8f) * (std::exp(-t * 22.0f) * std::min(t * 80.0f, 1.0f)) * 0.30f + v.low.at(n, 220.0f) * hit * 0.9f;
                if (under == 4) return v.band.at(n, 1500.0f * v.pitch, 0.7f) * std::exp(-t * 20.0f) * std::min(t * 60.0f, 1.0f) * 0.40f;
                return v.band.at(n, 1250.0f * v.pitch, 0.9f) * hit * 0.38f * (0.4f + 0.6f * unit()) + v.low.at(n, 170.0f) * hit * 1.3f;
            }
            case 1: {      // a splash
                return v.band.at(noise(), 500.0f + 1800.0f * u, 1.0f) * std::exp(-t * 4.5f) * std::min(t * 40.0f, 1.0f);
            }
            case 2: return (std::sin(kTau * 190.0f * v.pitch * t) * std::exp(-t * 38.0f) + 0.5f * std::sin(kTau * 431.0f * v.pitch * t) * std::exp(-t * 55.0f) + v.low.at(noise(), 1400.0f) * std::exp(-t * 90.0f));      // wood on something
            case 3: {      // the church's bell: its hum, prime, tierce, quint, nominal
                static const float f[7] = {0.5f, 1.0f, 1.19f, 1.5f, 2.0f, 2.66f, 4.1f}, a[7] = {0.55f, 0.50f, 0.42f, 0.20f, 0.45f, 0.18f, 0.10f}, d[7] = {0.35f, 0.6f, 0.75f, 1.1f, 1.2f, 2.2f, 4.0f};
                float s = 0; for (int k = 0; k < 7; ++k) s += a[k] * std::sin(kTau * 264.0f * v.pitch * f[k] * t) * std::exp(-t * d[k]);
                return s * 0.5f * std::min(t * 400.0f, 1.0f) * smoothstep(1.0f, 0.9f, u);
            }
            case 4: {      // a small bird's phrase: whistles that slide, in groups
                const float n = 5.0f + std::floor(v.extra * 6.0f), q = u * n, f = fract(q), k = std::floor(q), h = fract(std::sin((k + 1.0f) * 12.9898f + v.extra * 78.0f) * 43758.5f);
                const float hz = v.pitch * (2900.0f + 1900.0f * h + (h > 0.5f ? 900.0f : -700.0f) * f + 220.0f * std::sin(f * 40.0f) * (h > 0.7f ? 1.0f : 0.0f));
                v.ph = fract(v.ph + hz * kStep);
                return std::sin(kTau * v.ph) * smoothstep(0.0f, 0.12f, f) * smoothstep(0.86f, 0.55f, f) * 0.35f;
            }
            case 5: {      // a gull
                const float f = fract(u * 3.0f), hz = v.pitch * (1050.0f + 520.0f * std::sin(f * kPi) - 300.0f * f);
                v.ph = fract(v.ph + hz * kStep);
                const float s = std::sin(kTau * v.ph) + 0.5f * std::sin(kTau * 2.0f * v.ph + 0.4f) + 0.32f * std::sin(kTau * 3.0f * v.ph);
                return s * 0.24f * smoothstep(0.0f, 0.10f, f) * smoothstep(0.92f, 0.5f, f) * (1.0f - 0.25f * std::floor(u * 3.0f));
            }
            case 6: {      // a cuckoo, far off in the wood
                const float hz = u < 0.4f ? 655.0f : 524.0f, e = u < 0.4f ? smoothstep(0.0f, 0.06f, u) * smoothstep(0.36f, 0.24f, u) : smoothstep(0.45f, 0.52f, u) * smoothstep(1.0f, 0.75f, u);
                v.ph = fract(v.ph + hz * v.pitch * kStep);
                return (std::sin(kTau * v.ph) + 0.12f * std::sin(kTau * 2.0f * v.ph)) * e * 0.45f;
            }
            case 7: {      // frogs
                const float f = fract(t * 11.0f * v.pitch);
                v.ph = fract(v.ph + 560.0f * v.pitch * kStep);
                return (std::sin(kTau * v.ph) + 0.6f * std::sin(kTau * 2.02f * v.ph)) * std::exp(-f * 5.0f) * smoothstep(0.0f, 0.1f, u) * smoothstep(1.0f, 0.8f, u) * 0.25f;
            }
            case 8: {      // hens
                const float f = fract(u * 4.0f), hz = v.pitch * (520.0f + (u > 0.75f ? 420.0f : 90.0f) * std::sin(f * kPi));
                v.ph = fract(v.ph + hz * kStep);
                return v.band.at((v.ph * 2.0f - 1.0f), 1500.0f, 2.5f) * smoothstep(0.0f, 0.08f, f) * smoothstep(0.7f, 0.3f, f) * 0.45f;
            }
            case 9: {      // a sheep, or a dog two farms away
                if (v.extra > 0.5f) { const float hz = v.pitch * 430.0f * (1.0f - 0.25f * u); v.ph = fract(v.ph + hz * kStep * (1.0f + 0.05f * std::sin(t * 52.0f))); return v.band.at((v.ph * 2.0f - 1.0f) * (0.72f + 0.28f * std::sin(t * 58.0f)), 1100.0f, 1.8f) * smoothstep(0.0f, 0.12f, u) * smoothstep(1.0f, 0.6f, u) * 0.45f; }
                const float f = fract(u * 3.0f), hz = v.pitch * (340.0f + 260.0f * std::exp(-f * 7.0f)); v.ph = fract(v.ph + hz * kStep);
                return v.band.at((v.ph * 2.0f - 1.0f) + 0.5f * noise(), 850.0f, 1.6f) * std::exp(-f * 11.0f) * smoothstep(0.0f, 0.03f, f) * 0.8f;
            }
            case 10: return (std::sin(kTau * 1860.0f * v.pitch * t) * 0.5f + std::sin(kTau * 2790.0f * v.pitch * t) * 0.3f + std::sin(kTau * 4310.0f * v.pitch * t) * 0.2f) * std::exp(-t * 7.0f) * 0.5f;      // the smith's anvil
            default: v.kind = -1; return 0.0f;
        }
    }
    void add(float* both, int frames) {
        Cues c; float l;
        { std::lock_guard<std::mutex> g(lock); c = want, l = loud; std::swap(steps, doSteps), std::swap(splashes, doSplash), std::swap(knocks, doKnock), std::swap(bells, doBell); steps = splashes = knocks = bells = 0; }
        if (doSteps > 0) begin(0, 0.30f, 0.12f * noise(), 0.88f + 0.24f * unit(), 0.32f, static_cast<float>(c.under));
        if (doSplash > 0) begin(1, 0.8f, 0, 1, 1.0f);
        if (doKnock > 0) begin(2, 0.45f, 0.3f * noise(), 0.75f + 0.5f * unit(), 0.25f);
        if (doBell > 0 && c.bellNear > 0.02f) for (int k = 0; k < 3; ++k) begin(3, 0.55f * c.bellNear, 0.3f, 1.0f, 7.0f), voices[0].kind = voices[0].kind;
        doSteps = doSplash = doKnock = doBell = 0;
        const float part = static_cast<float>(frames) * kStep;
        const auto now_ = [&](float each) { return unit() < part * each; };      // so many a second
        if (now_(1.9f * c.birds)) begin(4, (0.05f + 0.16f * unit() * unit()) * std::min(c.birds, 1.0f), noise(), 0.75f + 0.6f * unit(), 0.5f + 1.3f * unit(), unit());
        if (now_(0.05f * c.birds + 0.10f * c.leaves * c.birds)) { const float p = noise(), q = 0.94f + 0.12f * unit(); begin(6, 0.10f, p, q, 0.72f); }
        if (now_(0.36f * c.gulls)) begin(5, 0.10f + 0.12f * unit(), noise(), 0.85f + 0.35f * unit(), 0.7f + 0.9f * unit());
        if (now_(1.6f * c.frogs)) begin(7, 0.13f * unit() * c.frogs, noise(), 0.7f + 0.6f * unit(), 0.4f + 0.9f * unit());
        if (now_(0.30f * c.village)) begin(8, 0.10f * unit(), noise(), 0.85f + 0.4f * unit(), 0.6f + 0.6f * unit());
        if (now_(0.05f * c.village)) begin(9, 0.05f + 0.06f * unit(), noise(), 0.8f + 0.4f * unit(), 0.9f, unit());
        if (now_(0.07f * c.village)) { const float p = noise(); begin(10, 0.05f, p, 1.0f, 0.6f); }
        const float glide = 1.0f - std::exp(-kStep * 1.4f);
        for (int k = 0; k < frames; ++k) {
            time += static_cast<double>(kStep);
            for (float Cues::* m : {&Cues::sea, &Cues::river, &Cues::wind, &Cues::leaves, &Cues::wet, &Cues::crickets, &Cues::engine, &Cues::hum, &Cues::mill, &Cues::seaPan}) now.*m += (c.*m - now.*m) * glide;
            now.speed += (c.speed - now.speed) * glide * 3.0f, loudNow += (l - loudNow) * glide * 3.0f;
            const float t = static_cast<float>(std::fmod(time, 5000.0));
            float s[2] = {0, 0};
            const float gust = 0.55f + 0.30f * std::sin(t * 0.37f) * std::sin(t * 0.13f + 1.0f) + 0.15f * std::sin(t * 1.1f);
            // waves: each comes up, breaks, and runs back over the stones; two shores, out of step
            const auto wave = [&](float at, float every) { const float u = fract(at / every); return 0.18f + 0.82f * smoothstep(0.0f, 0.24f, u) * std::pow(1.0f - smoothstep(0.24f, 1.0f, u), 1.5f); };
            const float w1 = wave(t, 9.3f), w2 = wave(t + 4.0f, 11.7f);
            for (int e = 0; e < 2; ++e) {
                const float n = noise();
                const float w = wl[e].at(n, 340.0f), b = wb[e].at(wl2[e].at(n, 900.0f), 300.0f + 260.0f * gust, 1.4f);
                s[e] += now.wind * (0.24f * w * gust + 0.10f * b * gust);
                const float side = e ? 1.0f + now.seaPan : 1.0f - now.seaPan, a = e ? w1 * 0.6f + w2 * 0.4f : w1 * 0.4f + w2 * 0.6f;
                s[e] += now.sea * side * (sl[e].at(n, 210.0f + 420.0f * a) * 1.15f * a + sl2[e].at(n, 2600.0f) * 0.13f * a * a);
                s[e] += now.leaves * 0.16f * lb[e].at(n, 3300.0f + 900.0f * gust, 0.7f) * gust;
                s[e] += now.river * 0.17f * rb[e].at(n * (0.75f + 0.25f * std::sin(t * 9.0f + std::sin(t * 23.0f) * 3.0f)), 780.0f + 260.0f * std::sin(t * 1.7f + static_cast<float>(e)), 1.1f);
                s[e] += now.wet * (0.17f * hb[e].at(n, 5200.0f, 0.6f) + (unit() < 0.0011f ? 0.25f * noise() : 0.0f));
                const float air = smoothstep(4.0f, 60.0f, now.speed);
                s[e] += air * 0.40f * vb[e].at(ll[e].at(n, 1500.0f), 380.0f + 500.0f * air, 0.8f);
            }
            if (now.crickets > 0.01f) {      // three of them and a field of them behind
                float q = 0; for (int m = 0; m < 3; ++m) { const float f = static_cast<float>(m), on = std::max(std::sin(kTau * (t * (1.9f + 0.23f * f) + f * 0.3f)), 0.0f), beat = std::max(std::sin(kTau * t * (31.0f + 3.0f * f)), 0.0f); q = std::sin(kTau * fract(t * (4150.0f + 310.0f * f))) * on * beat * 0.030f; s[m & 1] += q * now.crickets, s[1 - (m & 1)] += q * 0.4f * now.crickets; }
            }
            if (now.engine > 0.003f || now.hum > 0.003f) {      // electric, unhurried: a hum with a little wood and iron in it
                engine = fract(engine + (48.0f + 105.0f * now.engine) * kStep), engine2 = fract(engine2 + (57.0f + 4.0f * std::sin(t * 0.8f)) * kStep);
                const float a = now.engine * (0.085f * std::sin(kTau * engine) + 0.04f * std::sin(kTau * 2.0f * engine + 0.5f) + 0.018f * std::sin(kTau * 5.0f * engine)) + rl[0].at(noise(), 240.0f) * 0.5f * now.engine, b = now.hum * (0.09f * std::sin(kTau * engine2) + 0.05f * std::sin(kTau * 3.0f * engine2) + 0.12f * rl[1].at(noise(), 700.0f) * (0.6f + 0.4f * std::sin(t * 8.0f)));
                s[0] += a + b, s[1] += a + b;
            }
            if (now.mill > 0.01f) { const float u = fract(t * 0.33f); const float a = now.mill * (0.16f * std::sin(kTau * (92.0f + 30.0f * u) * t) * std::exp(-u * 13.0f) + 0.05f * std::sin(kTau * (310.0f + 90.0f * std::sin(t * 2.1f)) * t) * smoothstep(0.55f, 0.65f, u) * smoothstep(0.85f, 0.75f, u)); s[0] += a, s[1] += a; }
            float send = 0;
            for (Voice& v : voices) if (v.kind >= 0) { const bool dry = v.kind <= 2; const float a = voice(v) * v.loud; s[0] += a * (1.0f - 0.7f * std::max(v.pan, 0.0f)), s[1] += a * (1.0f + 0.7f * std::min(v.pan, 0.0f)); send += dry ? a * 0.05f : a * 0.6f; }
            // the open air's own answer
            const std::size_t n = echo.size() / 2; const auto back = [&](std::size_t d, int e) { return echo[((echoAt + n - d) % n) * 2 + static_cast<std::size_t>(e)]; };
            const float e0 = 0.33f * back(7919, 0) + 0.25f * back(12347, 1) + 0.18f * back(17011, 0), e1 = 0.33f * back(8821, 1) + 0.25f * back(11003, 0) + 0.18f * back(18517, 1);
            echo[echoAt * 2] = out1[0].at(send + e0 * 0.9f, 2300.0f), echo[echoAt * 2 + 1] = out1[1].at(send + e1 * 0.9f, 2300.0f), echoAt = (echoAt + 1) % n;
            s[0] += e0, s[1] += e1;
            for (int e = 0; e < 2; ++e) { const float a = s[e] * loudNow * 1.5f; both[k * 2 + e] = a / (1.0f + std::abs(a) * 0.55f); }
        }
    }
};

Sound::Sound() : p_(std::make_unique<Impl>()) {}
Sound::~Sound() { stop(); }
bool Sound::start() {
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return false;
    const SDL_AudioSpec spec{SDL_AUDIO_F32, 2, 48000};
    p_->stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, [](void* s, SDL_AudioStream* to, int more, int) {
        float both[1024];
        for (int left = more / 8; left > 0; left -= 512) { const int n = std::min(left, 512); static_cast<Impl*>(s)->add(both, n); SDL_PutAudioStreamData(to, both, n * 8); }
    }, p_.get());
    if (!p_->stream) { logMessage("lany: no sound: %s", SDL_GetError()); return false; }
    SDL_ResumeAudioStreamDevice(p_->stream);
    return true;
}
void Sound::stop() { if (p_ && p_->stream) SDL_DestroyAudioStream(p_->stream), p_->stream = nullptr; }
void Sound::hear(const Cues& c, float loud) {
    Impl& s = *p_;
    std::lock_guard<std::mutex> g(s.lock);
    s.steps += c.steps - s.want.steps, s.splashes += c.splashes - s.want.splashes, s.knocks += c.knocks - s.want.knocks, s.bells += c.bells - s.want.bells;
    s.want = c, s.loud = loud;
}
void Sound::render(const char* wav, const Cues& cues, float seconds) {
    const int n = static_cast<int>(seconds * kRate);
    std::vector<float> all(static_cast<std::size_t>(n) * 2);
    Cues c = cues;
    hear(c, 1.0f);
    for (int k = 0; k + 480 <= n; k += 480) { if (k % 26400 < 480) ++c.steps; hear(c, 1.0f); p_->add(&all[static_cast<std::size_t>(k) * 2], 480); }
    float peak = 0, sum = 0; for (const float v : all) peak = std::max(peak, std::abs(v)), sum += v * v;
    logMessage("sound: %.1f s, peak %.3f, rms %.4f", static_cast<double>(seconds), static_cast<double>(peak), static_cast<double>(std::sqrt(sum / static_cast<float>(all.size()))));
    if (std::FILE* f = std::fopen(wav, "wb")) {
        const std::uint32_t bytes = static_cast<std::uint32_t>(all.size() * 2), rate = 48000, size = 36 + bytes, fmt = 16, per = rate * 4; const std::uint16_t pcm = 1, ch = 2, al = 4, bits = 16;
        std::fwrite("RIFF", 1, 4, f), std::fwrite(&size, 4, 1, f), std::fwrite("WAVEfmt ", 1, 8, f), std::fwrite(&fmt, 4, 1, f), std::fwrite(&pcm, 2, 1, f), std::fwrite(&ch, 2, 1, f), std::fwrite(&rate, 4, 1, f), std::fwrite(&per, 4, 1, f), std::fwrite(&al, 2, 1, f), std::fwrite(&bits, 2, 1, f), std::fwrite("data", 1, 4, f), std::fwrite(&bytes, 4, 1, f);
        for (const float v : all) { const auto q = static_cast<std::int16_t>(std::clamp(v, -1.0f, 1.0f) * 32767.0f); std::fwrite(&q, 2, 1, f); }
        std::fclose(f);
    }
}
}  // namespace lany
