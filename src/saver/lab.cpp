// The face laboratory. One screen: the heads to the left, the panel to the right. Nothing here makes a face its own way: who a head is comes from world/face,
// its shape from world/head, its picture from the renderer and the shaders of the world.
#include "lab.hpp"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "world.hpp"
#include "core/log.hpp"
#include "core/rng.hpp"
#include "gfx/gl.hpp"
#include "render/textpage.hpp"
#include "stb_image_write.h"
#include "world/neck.hpp"
#include "world/ornament.hpp"

namespace lany {
namespace {

using mc::Vec3;
using mc::Vec4;
constexpr float kHalfTan = 0.176f;      // (ten degrees up and ten down: a portrait's lens)

// ---- flat things over the picture ----
struct Ui {
    GLuint flat = 0, none = 0;
    int w = 1, h = 1, px = 15;
    struct Text { GLuint tex = 0; int w = 0, h = 0; };
    std::map<std::string, Text> texts;
    struct Item { float x, y, w, h; Vec4 colour; GLuint tex; int picture = 0; };
    std::vector<Item> items;

    bool start() {
        const char* vs = "#version 330 core\nuniform vec4 uBox;\nuniform vec2 uWindow;\nout vec2 vAt;\nvoid main() { vec2 q = vec2(gl_VertexID & 1, gl_VertexID >> 1); vAt = q; vec2 p = (uBox.xy + q * uBox.zw) / uWindow;"
                         " gl_Position = vec4(p.x * 2.0 - 1.0, 1.0 - p.y * 2.0, 0.0, 1.0); }\n";
        const char* fs = "#version 330 core\nuniform sampler2D uText;\nuniform vec4 uColour;\nuniform int uIsText;\nin vec2 vAt;\nout vec4 oColour;\n"
                         "void main() { float a = uIsText == 1 ? texture(uText, vAt).r : 1.0; oColour = uIsText == 2 ? vec4(texture(uText, vAt).rgb, 1.0) : vec4(uColour.rgb, uColour.a * a); }\n";
        flat = glCreateProgram();
        for (int k = 0; k < 2; ++k) {
            const GLuint s = glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
            const char* src = k ? fs : vs;
            glShaderSource(s, 1, &src, nullptr), glCompileShader(s), glAttachShader(flat, s), glDeleteShader(s);
        }
        glLinkProgram(flat);
        GLint ok = 0;
        glGetProgramiv(flat, GL_LINK_STATUS, &ok);
        glGenVertexArrays(1, &none);
        return ok != 0;
    }
    void box(float x, float y, float bw, float bh, Vec4 c) { items.push_back({x, y, bw, bh, c, 0}); }
    void picture(float x, float y, float bw, float bh, GLuint tex) { items.push_back({x, y, bw, bh, {1, 1, 1, 1}, tex, 1}); }
    const Text& set(const std::string& s) {
        const auto found = texts.find(s);
        if (found != texts.end()) return found->second;
        if (texts.size() > 1500) { for (auto& t : texts) glDeleteTextures(1, &t.second.tex); texts.clear(); }
        Text t;
        mc::render::TextPage page;
        if (mc::render::layoutPage(s.c_str(), 1400, px, page)) {
            int used = 1;
            for (int y = 0; y < page.height; ++y) for (int x = page.width - 1; x >= used; --x) if (page.pixels[static_cast<std::size_t>(y * page.width + x) * 2]) { used = x + 1; break; }
            std::vector<unsigned char> red(static_cast<std::size_t>(used) * static_cast<std::size_t>(page.height));
            for (int y = 0; y < page.height; ++y) for (int x = 0; x < used; ++x) red[static_cast<std::size_t>(y * used + x)] = page.pixels[static_cast<std::size_t>(y * page.width + x) * 2];
            t.w = used, t.h = page.height;
            glGenTextures(1, &t.tex), glActiveTexture(GL_TEXTURE0), glBindTexture(GL_TEXTURE_2D, t.tex), glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, t.w, t.h, 0, GL_RED, GL_UNSIGNED_BYTE, red.data());
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
        return texts.emplace(s, t).first->second;
    }
    // align: 0 from the left, 1 about the middle
    void text(const std::string& s, float x, float y, Vec4 c = {0.88f, 0.90f, 0.93f, 1.0f}, int align = 0) {
        if (s.empty()) return;
        const Text& t = set(s);
        if (t.tex) items.push_back({std::floor(x - (align ? 0.5f * static_cast<float>(t.w) : 0.0f)), std::floor(y), static_cast<float>(t.w), static_cast<float>(t.h), c, t.tex});
    }
    void draw() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0), glViewport(0, 0, w, h);
        glDisable(GL_DEPTH_TEST), glDisable(GL_CULL_FACE), glEnable(GL_BLEND), glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram(flat), glBindVertexArray(none), glActiveTexture(GL_TEXTURE0);
        glUniform1i(glGetUniformLocation(flat, "uText"), 0), glUniform2f(glGetUniformLocation(flat, "uWindow"), static_cast<float>(w), static_cast<float>(h));
        const GLint box_ = glGetUniformLocation(flat, "uBox"), col = glGetUniformLocation(flat, "uColour"), is = glGetUniformLocation(flat, "uIsText");
        for (const Item& i : items) {
            if (i.tex) glBindTexture(GL_TEXTURE_2D, i.tex);
            glUniform1i(is, i.picture ? 2 : i.tex ? 1 : 0), glUniform4f(box_, i.x, i.y, i.w, i.h), glUniform4f(col, i.colour.x, i.colour.y, i.colour.z, i.colour.w);
            glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        }
        glDisable(GL_BLEND), glBindVertexArray(0), glUseProgram(0);
        items.clear();
    }
};

// ---- light ----
struct Lamp { const char* name; Vec3 sun, colour, high, low, wall; };
const Lamp kLights[] = {
    {"studio", {-0.28f, 0.45f, 0.85f}, {1.45f, 1.43f, 1.42f}, {0.62f, 0.65f, 0.70f}, {0.36f, 0.34f, 0.32f}, {0.33f, 0.33f, 0.34f}},
    {"bright sun", {0.45f, 0.72f, 0.53f}, {3.3f, 3.0f, 2.6f}, {0.35f, 0.48f, 0.75f}, {0.38f, 0.30f, 0.22f}, {0.46f, 0.56f, 0.70f}},
    {"overcast", {0.10f, 0.90f, 0.42f}, {0.55f, 0.57f, 0.62f}, {0.85f, 0.90f, 0.98f}, {0.40f, 0.41f, 0.43f}, {0.55f, 0.57f, 0.60f}},
    {"warm indoor", {0.75f, 0.30f, 0.58f}, {2.3f, 1.35f, 0.65f}, {0.16f, 0.12f, 0.08f}, {0.13f, 0.09f, 0.06f}, {0.17f, 0.12f, 0.08f}},
    {"cold indoor", {-0.80f, 0.35f, 0.48f}, {1.2f, 1.45f, 2.0f}, {0.14f, 0.18f, 0.25f}, {0.09f, 0.10f, 0.12f}, {0.15f, 0.17f, 0.21f}},
    {"sunset", {0.93f, 0.10f, 0.35f}, {2.1f, 1.30f, 0.75f}, {0.24f, 0.27f, 0.42f}, {0.34f, 0.24f, 0.19f}, {0.34f, 0.27f, 0.27f}},
    {"low light", {-0.30f, 0.60f, 0.75f}, {0.15f, 0.19f, 0.27f}, {0.030f, 0.052f, 0.105f}, {0.050f, 0.062f, 0.085f}, {0.035f, 0.045f, 0.070f}},
    {"from the side", {1.0f, 0.12f, 0.02f}, {2.6f, 2.5f, 2.4f}, {0.22f, 0.24f, 0.27f}, {0.12f, 0.11f, 0.10f}, {0.22f, 0.22f, 0.23f}},
    {"from before", {0.0f, 0.12f, 1.0f}, {2.4f, 2.35f, 2.3f}, {0.30f, 0.32f, 0.35f}, {0.18f, 0.17f, 0.16f}, {0.30f, 0.30f, 0.31f}},
};
constexpr int kLightCount = static_cast<int>(std::size(kLights));
const char* const kViews[] = {"shaded", "wireframe", "lines over", "normals", "UV", "deformation", "stress", "density", "base colour", "roughness", "specular", "scatter"};
constexpr int kViewCount = static_cast<int>(std::size(kViews));
const char* const kAngles[] = {"front", "3/4 left", "3/4 right", "profile L", "profile R", "above", "below"};
const float kTurns[] = {0.0f, 0.75f, -0.75f, 1.5708f, -1.5708f, 0.0f, 0.0f}, kTilts[] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -0.42f, 0.42f};
const char* const kTabs[] = {"General", "Head", "Eyes", "Nose", "Mouth", "Jaw, cheeks", "Ears", "Skin", "Uneven", "Expression"};
constexpr int kTabCount = static_cast<int>(std::size(kTabs));
const std::vector<int> kGroups[] = {
    {},
    {IHeadWide, IHeadHigh, IHeadDeep, IForeheadHigh, IForeheadWide, ITemples, IFaceLong, IMidfaceLong, INeckThick, ILikeness, ILikeness + 1, ILikeness + 2, ILikeness + 3, ILikeness + 4, ILikeness + 5},
    {IEyeSize, IEyesApart, IEyeDeep, IEyeSlant, ISocketDeep, IUpperLid, ILowerLid, IBrowRidge, IBrowHigh},
    {INoseLong, INoseWide, IBridgeHigh, IBridgeCurve, ITipOut, ITipWide, ITipUp, INostrilWide},
    {IMouthWide, IUpperLip, ILowerLip, ICupid, IMouthOut, IPhiltrum, IMouthCurve},
    {ICheekboneWide, ICheekboneOut, ICheekFull, ILowCheekFull, IJawWide, IJawAngle, IChinWide, IChinHigh, IChinOut, IChinDimple, IFolds},
    {IEarSize, IEarOut, IEarAngle, ILobe},
};
const int kUneven[] = {IEyeSize, IEyeSlant, IUpperLid, IBrowHigh, ICheekFull, ICheekboneOut, IMouthCurve, IEarOut};
const char* const kLandmarkNames[kLandmarks] = {"eye L", "eye R", "inner L", "inner R", "outer L", "outer R", "brow L", "brow R", "nose root", "nose tip", "nose base", "mouth L", "mouth R", "lip up", "lip low", "chin",
                                                "jaw L", "jaw R", "bone L", "bone R", "ear L", "ear R"};

struct Lab {
    SDL_Window* win;
    World& world;
    const HeadShape& head;
    Ui ui;
    std::vector<Face> people, first;      // as they are, and as they were made
    std::vector<int> looked;              // 0: not yet looked over, 1: passes, 2: rejected
    std::vector<std::vector<Fault>> faults;
    std::set<std::string> logged;
    std::uint64_t crowd = 1000;
    int count = 32, sel = 0, pinned = -1, tab = 0, light = 0, view = 0;
    bool inspect = false, dress = false, marks = false, cycle = false, all = true;
    float turn = 0.0f, tilt = 0.0f, zoom = 1.0f, scroll = 0.0f;
    Vec3 pan{0, 0, 0};
    Expression expr{};
    float gazeX = 0.0f, gazeY = 0.0f;
    int moodAt = -1;
    std::string note;
    double time = 0, noteAt = -10, frameMs = 0;
    // the mouse
    float mx = 0, my = 0, pressX = 0, pressY = 0;
    bool down = false, pressed = false, released = false, wheelDrag = false;
    std::string grip;      // the slider held
    bool running = true;
    std::mutex asked;
    std::string chosen;
    bool chosenIsCrowd = false;
    float clickX = -1, clickY = -1; bool clicking = false;      // (a script's press of the mouse: down one frame, up the next)

    Lab(SDL_Window* w, World& wo, const HeadShape& h) : win(w), world(wo), head(h) {}

    void say(const std::string& s) { note = s, noteAt = time; }
    Face made(std::uint64_t seed, int k) const {
        mc::Rng dice(seed ^ 0x6c61626f7261746full, 3);
        const bool child = k % 8 == 5, she = (k / 1) % 2 == 1;
        const float u = dice.range(0.0f, 1.0f), age = child ? 0.0f : u < 0.55f ? dice.range(0.08f, 0.40f) : u < 0.80f ? dice.range(0.40f, 0.70f) : dice.range(0.72f, 1.0f);
        return faceOfSeed(seed, she, age, child ? 1.0f : 0.0f);
    }
    void populate() {
        people.clear();
        for (int k = 0; k < count; ++k) people.push_back(made(crowd * 1009u + static_cast<std::uint64_t>(k), k));
        first = people, forget(), sel = std::min(sel, count - 1), pinned = -1;
    }
    void forget() { looked.assign(people.size(), 0), faults.assign(people.size(), {}); }
    void changed(int k) { looked[static_cast<std::size_t>(k)] = 0; }

    // looked over a few at a time, and every rejection written down (none is ever thrown away)
    void inspectSome(int many) {
        for (std::size_t k = 0; k < people.size() && many > 0; ++k) {
            if (looked[k]) continue;
            --many;
            const Face& f = people[k];
            faults[k] = lookOver(head, f), looked[k] = faults[k].empty() ? 1 : 2;
            for (const Fault& q : faults[k]) {
                std::ostringstream line;
                line << "seed " << f.seed << "  " << q.category << "  (" << q.detail << ")  type \"" << kTypeName[f.type] << "\" age " << f.age << " woman " << f.woman << " child " << f.child;
                if (!logged.insert(line.str()).second) continue;
                SDL_CreateDirectory("facelab");
                if (std::FILE* o = std::fopen("facelab/rejected.txt", "a")) std::fprintf(o, "%s\n", line.str().c_str()), std::fclose(o);
                mc::logMessage("lany: face rejected: %s", line.str().c_str());
            }
        }
    }

    // ---- keeping ----
    static std::string slurp(const std::string& path) {
        std::size_t n = 0;
        void* d = SDL_LoadFile(path.c_str(), &n);
        std::string s = d ? std::string(static_cast<const char*>(d), n) : std::string();
        SDL_free(d);
        return s;
    }
    bool put(const std::string& path, const std::string& text) {
        SDL_CreateDirectory("facelab");
        return SDL_SaveFile(path.c_str(), text.data(), text.size());
    }
    void save() {
        const Face& f = people[static_cast<std::size_t>(sel)];
        const std::string path = "facelab/face_" + std::to_string(f.seed) + ".face";
        say(put(path, written(f)) ? "saved " + path : "could not save " + path);
    }
    void exportAll() {
        std::string all_;
        for (const Face& f : people) all_ += written(f);
        const std::string path = "facelab/crowd_" + std::to_string(crowd) + ".faces";
        say(put(path, all_) ? "exported " + std::to_string(people.size()) + " faces to " + path : "could not write " + path);
    }
    void take(const std::string& path, bool isCrowd) {
        const std::string text = slurp(path);
        if (text.rfind("neck ", 0) == 0) { setCloth(false), setNeck(true), takeNeck(path, text); return; }
        if (text.rfind("embroidery ", 0) == 0) { setNeck(false), setCloth(true), takeShirt(path, text); return; }
        std::vector<Face> got;
        for (std::size_t a = text.find("face 1"); a != std::string::npos;) {
            const std::size_t b = text.find("face 1", a + 6);
            Face f;
            if (read(text.substr(a, b == std::string::npos ? std::string::npos : b - a), f)) got.push_back(f);
            a = b;
        }
        if (got.empty()) { say("no face in " + path); return; }
        if (isCrowd) people = got, first = got, count = static_cast<int>(got.size()), sel = 0, pinned = -1, forget();
        else people[static_cast<std::size_t>(sel)] = got[0], changed(sel);
        say("loaded " + std::to_string(got.size()) + " from " + path);
    }
    static void SDLCALL picked(void* me, const char* const* files, int) {
        Lab& l = *static_cast<Lab*>(me);
        if (files && files[0]) { std::lock_guard<std::mutex> lock(l.asked); l.chosen = files[0]; }
    }
    void ask(bool isCrowd) {
        static const SDL_DialogFileFilter filters[] = {{"faces", "face;faces"}}, shirts[] = {{"embroidery", "vysh"}}, necks[] = {{"neck", "neck"}};
        chosenIsCrowd = isCrowd;
        SDL_ShowOpenFileDialog(picked, this, win, necking ? necks : cloth ? shirts : filters, 1, nullptr, false);
    }
    // the regression baseline: the measures of the crowd as approved. Written once; never over an old one.
    std::string measured() {
        std::ostringstream o;
        o << "crowd " << crowd << " " << people.size() << "\n";
        for (std::size_t k = 0; k < people.size(); ++k) for (const auto& [name, v] : measures(head, people[k])) o << k << "|" << name << "|" << v << "\n";
        return o.str();
    }
    void approve() {
        SDL_PathInfo info;
        if (SDL_GetPathInfo("facelab/baseline.txt", &info)) { say("a baseline is there already; it is not written over (facelab/baseline.txt)"); return; }
        say(put("facelab/baseline.txt", measured()) ? "baseline written: facelab/baseline.txt" : "could not write the baseline");
    }
    void check() {
        const std::string old = slurp("facelab/baseline.txt");
        if (old.empty()) { say("no baseline yet (Approve baseline writes one)"); return; }
        std::map<std::string, float> was;
        std::istringstream in(old);
        std::string line, header;
        std::getline(in, header);
        while (std::getline(in, line)) { const std::size_t a = line.rfind('|'); if (a != std::string::npos) was[line.substr(0, a)] = std::strtof(line.c_str() + a + 1, nullptr); }
        std::istringstream now(measured());
        std::string head_;
        std::getline(now, head_);
        if (head_ != header) { say("the baseline is of another crowd: " + header + ", this is " + head_); return; }
        int differ = 0, total = 0;
        float worst = 0.0f;
        while (std::getline(now, line)) {
            const std::size_t a = line.rfind('|');
            const auto f = was.find(line.substr(0, a));
            if (f == was.end()) continue;
            const float d = std::abs(std::strtof(line.c_str() + a + 1, nullptr) - f->second);
            ++total, differ += d > 0.5f, worst = std::max(worst, d);
        }
        char b[160];
        std::snprintf(b, sizeof b, "against the baseline: %d of %d measures differ by more than 0.5 mm; the most %.1f mm", differ, total, static_cast<double>(worst));
        say(b);
        mc::logMessage("lany: %s", b);
    }

    // ---- acting on the chosen one ----
    void randomise() {
        Face& f = people[static_cast<std::size_t>(sel)];
        const std::uint64_t seed = f.seed * 6364136223846793005ull % 1000000007ull + 1u;
        f = faceOfSeed(seed, f.woman > 0.5f, f.age, f.child), changed(sel);
    }
    void regenerate() { Face& f = people[static_cast<std::size_t>(sel)]; f = faceOfSeed(f.seed, f.woman > 0.5f, f.age, f.child, f.type), changed(sel); }
    void duplicate() {
        const Face f = people[static_cast<std::size_t>(sel)], o = first[static_cast<std::size_t>(sel)];
        people.insert(people.begin() + sel + 1, f), first.insert(first.begin() + sel + 1, o);
        ++sel, count = static_cast<int>(people.size()), forget();
    }

    // ---- widgets ----
    float panelX = 0, panelW = 440, y = 0, row = 23;
    bool over(float x, float yy, float bw, float bh) const { return mx >= x && mx < x + bw && my >= yy && my < yy + bh; }
    bool button(const std::string& label, float x, float yy, float bw, bool on = false) {
        const bool hot = over(x, yy, bw, row - 3);
        ui.box(x, yy, bw, row - 3, on ? Vec4{0.20f, 0.42f, 0.60f, 1.0f} : hot ? Vec4{0.27f, 0.28f, 0.31f, 1.0f} : Vec4{0.19f, 0.20f, 0.22f, 1.0f});
        ui.text(label, x + bw * 0.5f, yy + 1, {0.92f, 0.93f, 0.95f, 1.0f}, 1);
        return hot && pressed;
    }
    // several in a row; returns which was pressed, or -1
    int strip(const char* const* labels, int n, int perRow, int on) {
        int got = -1;
        const float bw = (panelW - 12) / static_cast<float>(perRow);
        for (int k = 0; k < n; ++k) if (button(labels[k], panelX + 6 + bw * static_cast<float>(k % perRow), y + row * static_cast<float>(k / perRow), bw - 3, k == on)) got = k;
        y += row * static_cast<float>((n + perRow - 1) / perRow);
        return got;
    }
    bool slider(const std::string& label, float& v, float lo, float hi, float top = 0.0f) {
        const float x = panelX + 6, yy = y;
        y += row - 2;
        if (yy < top || yy + row > static_cast<float>(ui.h)) return false;
        const float bx = x + panelW * 0.38f, bw = panelW * 0.46f;
        ui.text(label, x, yy);
        ui.box(bx, yy + 7, bw, 4, {0.24f, 0.25f, 0.27f, 1.0f});
        const float t = (v - lo) / (hi - lo), zero = std::clamp((0.0f - lo) / (hi - lo), 0.0f, 1.0f);
        ui.box(bx + bw * std::min(t, zero), yy + 7, bw * std::abs(t - zero), 4, {0.30f, 0.60f, 0.85f, 1.0f});
        ui.box(bx + bw * t - 3, yy + 2, 6, 14, {0.90f, 0.92f, 0.95f, 1.0f});
        char b[16];
        std::snprintf(b, sizeof b, "%+.2f", static_cast<double>(v));
        ui.text(b, bx + bw + 8, yy);
        if (pressed && over(bx - 6, yy, bw + 12, row - 2)) grip = label;
        if (grip != label) return false;
        const float was = v;
        v = lo + (hi - lo) * std::clamp((mx - bx) / bw, 0.0f, 1.0f);
        return v != was;
    }

#include "labcloth.inl"
#include "labneck.inl"

    // ---- the panel ----
    void panel() {
        panelW = std::round(440.0f * static_cast<float>(ui.h) / 1080.0f), panelW = std::max(panelW, 400.0f), panelX = static_cast<float>(ui.w) - panelW;
        ui.box(panelX, 0, panelW, static_cast<float>(ui.h), {0.095f, 0.10f, 0.11f, 1.0f});
        y = 6;
        {
            static const char* const kLabs[] = {"Faces", "Embroidery", "Neck"};
            const int which = strip(kLabs, 3, 3, necking ? 2 : cloth ? 1 : 0);
            if (which >= 0) setNeck(false), setCloth(which == 1), setNeck(which == 2);
            y += 4;
            if (cloth) { clothPanel(); return; }
            if (necking) {
                std::string path;
                { std::lock_guard<std::mutex> lock(asked); path.swap(chosen); }
                if (!path.empty()) take(path, false);
                neckPanel();
                return;
            }
        }
        static const char* const kModes[] = {"Grid", "Inspect", "Compare"};
        const int m = strip(kModes, 3, 3, pinned >= 0 ? 2 : inspect ? 1 : 0);
        if (m == 0) inspect = false, pinned = -1, pan = {0, 0, 0}, zoom = 1, turn = tilt = 0;
        if (m == 1) inspect = true, pinned = -1, pan = {0, 0, 0}, zoom = 1;
        if (m == 2) { if (pinned >= 0) pinned = -1; else pinned = sel, inspect = true, say("pinned; now choose another with the arrow keys"); }
        static const char* const kCounts[] = {"8", "16", "32", "48", "-1", "+1"};
        static const int kN[] = {8, 16, 32, 48};
        int on = -1;
        for (int k = 0; k < 4; ++k) if (count == kN[k]) on = k;
        const int c = strip(kCounts, 6, 6, on);
        if (c >= 0) { count = c < 4 ? kN[c] : std::clamp(count + (c == 4 ? -1 : 1), 1, 64); populate(); }
        const int a = strip(kAngles, 7, 4, -1);
        if (a >= 0) turn = kTurns[a], tilt = kTilts[a];
        if (button("reset view", panelX + 6 + 3 * (panelW - 12) / 4, y - row, (panelW - 12) / 4 - 3)) turn = tilt = 0, zoom = 1, pan = {0, 0, 0};
        const char* lights[kLightCount];
        for (int k = 0; k < kLightCount; ++k) lights[k] = kLights[k].name;
        const int l = strip(lights, kLightCount, 3, light);
        if (l >= 0) light = l;
        const int v = strip(kViews, kViewCount, 4, view);
        if (v >= 0) view = v;
        {
            const float bw = (panelW - 12) / 3;
            if (button("landmarks", panelX + 6, y, bw - 3, marks)) marks = !marks;
            if (button("hair and dress", panelX + 6 + bw, y, bw - 3, dress)) dress = !dress;
            if (button("cycle moods", panelX + 6 + 2 * bw, y, bw - 3, cycle)) cycle = !cycle;
            y += row;
        }
        static const char* const kDo[] = {"randomise", "regenerate", "new crowd", "duplicate", "save", "load", "export all", "import", "reset", "approve baseline", "check baseline", "quit"};
        switch (strip(kDo, 12, 4, -1)) {
            case 0: randomise(); break;
            case 1: regenerate(); break;
            case 2: ++crowd, populate(); break;
            case 3: duplicate(); break;
            case 4: save(); break;
            case 5: ask(false); break;
            case 6: exportAll(); break;
            case 7: ask(true); break;
            case 8: people[static_cast<std::size_t>(sel)] = first[static_cast<std::size_t>(sel)], changed(sel), expr = {}, gazeX = gazeY = 0, moodAt = -1; break;
            case 9: approve(); break;
            case 10: check(); break;
            case 11: running = false; break;
            default: break;
        }
        y += 4;
        const int t = strip(kTabs, kTabCount, 5, tab);
        if (t >= 0) tab = t, scroll = 0;
        y += 2;
        const float top = y;
        y -= scroll;
        parameters(top);
    }
    void parameters(float top) {
        Face& f = people[static_cast<std::size_t>(sel)];
        const auto line = [&](const std::string& s) { if (y >= top && y + row < static_cast<float>(ui.h)) ui.text(s, panelX + 6, y); y += row - 2; };
        if (tab == 0) {
            const std::uint64_t seed = f.seed;
            line("face " + std::to_string(sel + 1) + " of " + std::to_string(people.size()) + "    seed " + std::to_string(seed));
            const float bw = (panelW - 12) / 4;
            if (button("seed -1", panelX + 6, y, bw - 3)) f = faceOfSeed(seed - 1, f.woman > 0.5f, f.age, f.child), changed(sel);
            if (button("seed +1", panelX + 6 + bw, y, bw - 3)) f = faceOfSeed(seed + 1, f.woman > 0.5f, f.age, f.child), changed(sel);
            if (button("woman", panelX + 6 + 2 * bw, y, bw - 3, f.woman > 0.5f)) f.woman = 1, f.shaved = 0, settle(f), changed(sel);
            if (button("man", panelX + 6 + 3 * bw, y, bw - 3, f.woman <= 0.5f)) f.woman = 0, settle(f), changed(sel);
            y += row;
            line("built as");
            const int k = strip(kTypeName, 9, 3, f.type);
            if (k >= 0) f = faceOfSeed(f.seed, f.woman > 0.5f, f.age, f.child, k), changed(sel);
            bool c = slider("age", f.age, 0, 1, top);
            c |= slider("child", f.child, 0, 1, top);
            c |= slider("womanliness", f.woman, 0, 1, top);
            if (c) settle(f), changed(sel);
        } else if (tab >= 1 && tab <= 6) {
            for (const int k : kGroups[tab]) if (slider(kIdentityName[k], f.shape[static_cast<std::size_t>(k)], -1, 1, top)) changed(sel);
            if (tab == 2) {
                line("iris");
                slider("iris red", f.iris.x, 0.01f, 0.25f, top), slider("iris green", f.iris.y, 0.01f, 0.25f, top), slider("iris blue", f.iris.z, 0.01f, 0.35f, top);
                slider("lashes", f.lashes, 0, 1, top), slider("brow hair", f.brows, 0, 1, top);
            }
            if (tab == 4) slider("lip colour", f.lips, 0, 1, top);
        } else if (tab == 7) {
            slider("skin red", f.skin.x, 0.06f, 0.65f, top), slider("skin green", f.skin.y, 0.03f, 0.45f, top), slider("skin blue", f.skin.z, 0.02f, 0.35f, top);
            slider("roughness", f.rough, 0.25f, 0.85f, top), slider("pores, lines", f.detail, 0, 1, top), slider("freckles", f.freckles, 0, 1, top), slider("blush", f.blush, 0, 1, top);
            slider("shaven shadow", f.shaved, 0, 1, top);
            slider("hair red", f.hair.x, 0.005f, 0.40f, top), slider("hair green", f.hair.y, 0.004f, 0.36f, top), slider("hair blue", f.hair.z, 0.003f, 0.32f, top);
        } else if (tab == 8) {
            line("what the left side has more than the right");
            for (const int k : kUneven) if (slider(kIdentityName[k], f.uneven[static_cast<std::size_t>(k)], -0.25f, 0.25f, top)) changed(sel);
        } else {
            const int k = strip(kMoodName, 13, 3, moodAt);
            if (k >= 0) moodAt = k, expr = mood(k, static_cast<float>(time)), cycle = false;
            if (button("shown by all", panelX + 6, y, panelW * 0.4f, all)) all = !all;
            if (button("clear", panelX + 6 + panelW * 0.42f, y, panelW * 0.25f)) expr = {}, gazeX = gazeY = 0, moodAt = -1, cycle = false;
            y += row;
            slider("look left, right", gazeX, -0.5f, 0.5f, top), slider("look down, up", gazeY, -0.35f, 0.35f, top);
            for (std::size_t e = 0; e < kExpression; ++e) if (slider(kExpressionName[e], expr[e], 0, 1, top)) moodAt = -1, cycle = false;
        }
        f.bound();
    }

    // ---- the heads ----
    Expression showing(int k) const {
        if (cycle) return mood((static_cast<int>(time / 1.6) + (inspect ? 0 : k)) % 13, static_cast<float>(time) + static_cast<float>(k));
        if (moodAt == 12 && (all || k == sel)) return mood(12, static_cast<float>(time) + static_cast<float>(k));
        return all || k == sel ? expr : Expression{};
    }
    void frame() {
        SDL_GetWindowSizeInPixels(win, &ui.w, &ui.h);
        ui.px = std::max(ui.h / 74, 13), row = static_cast<float>(ui.px) * 1.55f;
        {
            std::string path;
            { std::lock_guard<std::mutex> lock(asked); path.swap(chosen); }
            if (!path.empty()) take(path, chosenIsCrowd);
        }
        if (moodAt == 12) expr = mood(12, static_cast<float>(time));
        panel();
        if (!down) grip.clear();
        if (cloth) { clothFrame(); return; }
        if (necking) { neckFrame(); return; }
        inspectSome(3);

        LabScene s;
        const float free = static_cast<float>(ui.w) - panelW, aspect = free / static_cast<float>(ui.h);
        const int n = static_cast<int>(people.size());
        std::vector<int> shown;
        int cols = 1, rows = 1;
        if (!inspect) {
            cols = n <= 2 ? n : n <= 6 ? 3 : n <= 16 ? 4 : n <= 24 ? 6 : n <= 48 ? 8 : 10;
            rows = (n + cols - 1) / cols;
            for (int k = 0; k < n; ++k) shown.push_back(k);
        } else {
            if (pinned >= 0 && pinned != sel) shown = {pinned, sel}; else shown = {sel};
            cols = static_cast<int>(shown.size());
        }
        const float cw = 0.25f, ch = dress ? 0.40f : 0.32f;
        const float need = std::max(static_cast<float>(rows) * ch * 0.5f / kHalfTan, static_cast<float>(cols) * cw * 0.5f / (kHalfTan * aspect));
        const float dist = (need * 1.06f + 0.10f) / zoom;
        for (std::size_t i = 0; i < shown.size(); ++i) {
            const int k = shown[i];
            LabHead q;
            q.face = people[static_cast<std::size_t>(k)], q.expr = showing(k), q.gazeX = gazeX, q.gazeY = gazeY, q.turn = turn;
            q.at = {(static_cast<float>(static_cast<int>(i) % cols) - 0.5f * static_cast<float>(cols - 1)) * cw, (0.5f * static_cast<float>(rows - 1) - static_cast<float>(static_cast<int>(i) / cols)) * ch, 0};
            s.heads.push_back(q);
        }
        const mc::Basis b = mc::basisFromYawPitch(0.0f, tilt);
        s.eye = pan + b.z * dist;
        const Lamp& lamp = kLights[light];
        s.light.sun = mc::normalize(lamp.sun), s.light.colour = lamp.colour, s.light.high = lamp.high, s.light.low = lamp.low;
        s.light.mist = 0, s.light.cover = 0, s.light.wind = 0, s.light.rain = 0, s.light.wet = 0, s.light.night = 0, s.light.sunIs = 0, s.light.hour = 12;
        s.backdrop = lamp.wall, s.dress = dress, s.time = time;
        s.wire = view == 1, s.over = view == 2, s.view = view >= 3 ? view - 2 : 0;
        Looks look;
        look.basis = b, look.head = {0, 0, 0};
        const float t = kHalfTan, a = t * static_cast<float>(ui.w) / static_cast<float>(ui.h), shift = panelW / static_cast<float>(ui.w);
        look.up = t, look.down = -t, look.left = -a + a * shift, look.right = a + a * shift;
        const std::vector<Xf> where = world.lab(s, look, ui.w, ui.h);

        // names under the heads, landmarks, choosing by the mouse
        const auto onScreen = [&](Vec3 rel, float& sx, float& sy) {      // rel: from the eye
            const float depth = -mc::dot(rel, b.z);
            if (depth <= 0.02f) return false;
            const float x = mc::dot(rel, b.x) / depth, yy = mc::dot(rel, b.y) / depth;
            sx = (x - look.left) / (look.right - look.left) * static_cast<float>(ui.w);
            sy = (look.up - yy) / (look.up - look.down) * static_cast<float>(ui.h);
            return true;
        };
        int bad = 0, seen = 0;
        for (std::size_t k = 0; k < looked.size(); ++k) bad += looked[k] == 2, seen += looked[k] != 0;
        int nearest = -1;
        float best = 1e9f;
        for (std::size_t i = 0; i < where.size() && i < shown.size(); ++i) {
            const int k = shown[i];
            float sx = 0, sy = 0;
            if (!onScreen(s.heads[i].at - s.eye, sx, sy)) continue;
            const float d = std::hypot(sx - pressX, sy - pressY), size = static_cast<float>(ui.h) * 0.5f * ch / (kHalfTan * dist);
            if (d < best && d < size * 0.45f) best = d, nearest = k;
            float nx = 0, ny = 0;
            if (onScreen(s.heads[i].at + Vec3{0, -0.150f, 0} - s.eye, nx, ny)) {
                const Face& f = people[static_cast<std::size_t>(k)];
                std::string name = "#" + std::to_string(k + 1) + (f.child > 0.5f ? " child" : f.woman > 0.5f ? " w" : " m") + " " + std::to_string(f.child > 0.5f ? 8 : static_cast<int>(18 + 62 * f.age));
                if (inspect) name += "   " + std::string(kTypeName[f.type]) + "   seed " + std::to_string(f.seed);
                const bool rejected = looked[static_cast<std::size_t>(k)] == 2;
                if (rejected) name += "  REJECTED: " + faults[static_cast<std::size_t>(k)][0].category;
                ui.text(" " + name, nx, ny, rejected ? Vec4{1.0f, 0.45f, 0.35f, 1.0f} : k == sel ? Vec4{0.45f, 0.85f, 1.0f, 1.0f} : Vec4{0.80f, 0.82f, 0.85f, 1.0f}, 1);
                if (rejected && inspect) { float ly = ny + row; for (const Fault& q : faults[static_cast<std::size_t>(k)]) ui.text(q.category + ": " + q.detail, nx, ly, {1.0f, 0.55f, 0.45f, 1.0f}, 1), ly += row; }
            }
            if (marks) {
                const Face& f = people[static_cast<std::size_t>(k)];
                std::vector<Vec3> at_;
                shapeOf(head, f.shape, f.uneven, at_);
                for (int j = 0; j < kLandmarks; ++j) {
                    const std::size_t c = static_cast<std::size_t>(head.mark[static_cast<std::size_t>(j)]);
                    Vec3 p = at_[c];
                    for (std::size_t e = 0; e < kExpression; ++e) if (s.heads[i].expr[e] != 0.0f) p = p + head.expression[e][c] * s.heads[i].expr[e];
                    float lx = 0, ly = 0;
                    if (!onScreen(where[i].point(p), lx, ly)) continue;
                    ui.box(lx - 2, ly - 2, 5, 5, {0.15f, 1.0f, 0.55f, 1.0f});
                    if (inspect && zoom >= 1.0f) ui.text(kLandmarkNames[j], lx + 6, ly - row * 0.4f, {0.55f, 1.0f, 0.75f, 0.9f});
                }
            }
        }
        if (inspect && pinned < 0) {      // what it measures
            float ly = 40;
            for (const auto& [name, v] : measures(head, people[static_cast<std::size_t>(sel)])) { char bf[64]; std::snprintf(bf, sizeof bf, "%s  %.1f mm", name.c_str(), static_cast<double>(v)); ui.text(bf, 10, ly, {0.70f, 0.74f, 0.80f, 1.0f}); ly += row - 4; }
        }
        {
            char bf[200];
            std::snprintf(bf, sizeof bf, "%d faces, crowd %llu    looked over %d, rejected %d    light: %s    view: %s    %.1f ms", n, static_cast<unsigned long long>(crowd), seen, bad, lamp.name, kViews[view], frameMs);
            ui.box(0, 0, free, row + 2, {0.0f, 0.0f, 0.0f, 0.45f}), ui.text(bf, 8, 3);
            if (time - noteAt < 6.0) ui.box(0, static_cast<float>(ui.h) - row - 4, free, row + 4, {0.0f, 0.0f, 0.0f, 0.6f}), ui.text(note, 8, static_cast<float>(ui.h) - row - 2);
        }
        if (released && std::hypot(mx - pressX, my - pressY) < 5 && pressX < panelX && nearest >= 0) sel = nearest;
        ui.draw();
    }

    void event(const SDL_Event& e) {
        switch (e.type) {
            case SDL_EVENT_QUIT: running = false; break;
            case SDL_EVENT_MOUSE_MOTION: {
                const float s = SDL_GetWindowPixelDensity(win), dx = e.motion.xrel * s, dy = e.motion.yrel * s;
                mx = e.motion.x * s, my = e.motion.y * s;
                if (down && grip.empty() && pressX < panelX) turn += dx * 0.008f, tilt = std::clamp(tilt - dy * 0.005f, -0.9f, 0.9f);
                if (wheelDrag) { const float per = 0.0009f / zoom * (inspect ? 0.6f : 3.0f); pan = pan + Vec3{-dx * per, dy * per, 0}; }
            } break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN:
                if (e.button.button == SDL_BUTTON_LEFT) {
                    const float s = SDL_GetWindowPixelDensity(win);
                    mx = pressX = e.button.x * s, my = pressY = e.button.y * s, down = pressed = true;
                    if (e.button.clicks >= 2 && mx < panelX) inspect = true, pan = {0, 0, 0}, zoom = 1;
                } else wheelDrag = true;
                break;
            case SDL_EVENT_MOUSE_BUTTON_UP:
                if (e.button.button == SDL_BUTTON_LEFT) down = false, released = true; else wheelDrag = false;
                break;
            case SDL_EVENT_MOUSE_WHEEL:
                if (mx >= panelX) scroll = std::max(scroll - e.wheel.y * row * 3, 0.0f);
                else zoom = std::clamp(zoom * std::exp(0.15f * e.wheel.y), 0.4f, 8.0f);
                break;
            case SDL_EVENT_KEY_DOWN:
                switch (e.key.scancode) {
                    case SDL_SCANCODE_ESCAPE: running = false; break;
                    case SDL_SCANCODE_LEFT: sel = (sel + static_cast<int>(people.size()) - 1) % static_cast<int>(people.size()); break;
                    case SDL_SCANCODE_RIGHT: sel = (sel + 1) % static_cast<int>(people.size()); break;
                    case SDL_SCANCODE_RETURN: inspect = !inspect, pan = {0, 0, 0}, zoom = 1; break;
                    default: break;
                }
                break;
            default: break;
        }
    }

    void dump(const std::string& path) {
        std::vector<unsigned char> px(static_cast<std::size_t>(ui.w) * static_cast<std::size_t>(ui.h) * 3);
        glBindFramebuffer(GL_FRAMEBUFFER, 0), glPixelStorei(GL_PACK_ALIGNMENT, 1), glReadPixels(0, 0, ui.w, ui.h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
        stbi_flip_vertically_on_write(1);
        stbi_write_png(path.c_str(), ui.w, ui.h, 3, px.data(), ui.w * 3);
        stbi_flip_vertically_on_write(0);
    }
    // a command of the script: "count 32", "select 3", "inspect", "grid", "angle 1", "light 2", "view 5", "tab 9", "mood 3", "set child 1", "expr blink left 1", "zoom 2", "crowd 1001",
    // "landmarks", "dress", "pin", "save", "export", "take <file>", "approve", "check", "report", "dump <file>"
    void command(const std::string& c) {
        std::istringstream in(c);
        std::string k;
        if (!(in >> k)) return;
        const auto number = [&](float d) { float v = d; in >> v; return v; };
        const auto name = [&](float& value) { std::string rest; std::getline(in, rest); const std::size_t a = rest.find_first_not_of(' '), b = rest.rfind(' '); if (a == std::string::npos || b == std::string::npos || b <= a) return std::string(); value = std::strtof(rest.c_str() + b, nullptr); return rest.substr(a, b - a); };
        if (neckCommand(k, in)) return;
        if (clothCommand(k, in)) return;
        if (k == "count") count = std::clamp(static_cast<int>(number(32)), 1, 64), populate();
        else if (k == "crowd") crowd = static_cast<std::uint64_t>(number(1000)), populate();
        else if (k == "select") sel = std::clamp(static_cast<int>(number(1)) - 1, 0, static_cast<int>(people.size()) - 1);
        else if (k == "inspect") inspect = true;
        else if (k == "grid") inspect = false, pinned = -1;
        else if (k == "pin") pinned = sel, inspect = true;
        else if (k == "angle") { const int a = std::clamp(static_cast<int>(number(0)), 0, 6); turn = kTurns[a], tilt = kTilts[a]; }
        else if (k == "light") light = std::clamp(static_cast<int>(number(0)), 0, kLightCount - 1);
        else if (k == "view") view = std::clamp(static_cast<int>(number(0)), 0, kViewCount - 1);
        else if (k == "tab") tab = std::clamp(static_cast<int>(number(0)), 0, kTabCount - 1), scroll = 0;
        else if (k == "mood") moodAt = std::clamp(static_cast<int>(number(0)), 0, 12), expr = mood(moodAt);
        else if (k == "zoom") zoom = number(1);
        else if (k == "landmarks") marks = !marks;
        else if (k == "dress") dress = !dress;
        else if (k == "gaze") { float x = 0, y = 0; in >> x >> y; gazeX = x, gazeY = y; }
        else if (k == "skin") { float r = 0.5f, g = 0.3f, b = 0.2f; in >> r >> g >> b; Face& f = people[static_cast<std::size_t>(sel)]; f.skin = {r, g, b}, changed(sel); }
        else if (k == "set") { float v = 0; const std::string n = name(v); for (std::size_t i = 0; i < kIdentity; ++i) if (n == kIdentityName[i]) { Face& f = people[static_cast<std::size_t>(sel)]; f.shape[i] = v; if (i == IChild) f.child = v, settle(f); changed(sel); } }
        else if (k == "expr") { float v = 0; const std::string n = name(v); for (std::size_t i = 0; i < kExpression; ++i) if (n == kExpressionName[i]) expr[i] = v; }
        else if (k == "save") save();
        else if (k == "export") exportAll();
        else if (k == "take") { std::string p; in >> p; take(p, p.size() > 6 && p.compare(p.size() - 6, 6, ".faces") == 0); }
        else if (k == "approve") approve();
        else if (k == "check") check();
        else if (k == "report") report();
        else if (k == "click") clickX = number(0), clickY = number(0);
    }
    // every face looked over, the net tried, and written down
    void report() {
        inspectSome(1000);
        std::ostringstream o;
        const MeshReport n = meshReport(head, Face{});
        int bad = 0;
        for (const int v : looked) bad += v == 2;
        o << "crowd " << crowd << ": " << people.size() << " faces, " << bad << " rejected\n";
        for (std::size_t k = 0; k < people.size(); ++k) for (const Fault& q : faults[k]) o << "  #" << k + 1 << " seed " << people[k].seed << " " << kTypeName[people[k].type] << ": " << q.category << " (" << q.detail << ")\n";
        const auto net = [&](const char* what, const MeshReport& r) {
            o << what << ": corners " << r.corners << ", triangles " << r.triangles << ", rims " << r.open << ", branched edges " << r.branched << ", pieces " << r.pieces << ", thin " << r.thin << ", backward " << r.backward << ", bad uv " << r.uv << ", edges through " << r.through << "\n";
        };
        net("the net as made", n);
        for (std::size_t k = 0; k < std::min<std::size_t>(people.size(), 4); ++k) net(("face #" + std::to_string(k + 1)).c_str(), meshReport(head, people[k]));
        for (int m = 1; m < 12; ++m) net((std::string("mood ") + kMoodName[m]).c_str(), meshReport(head, people[0], mood(m)));
        put("facelab/report.txt", o.str());
        say("report written: facelab/report.txt");
    }
};

}  // namespace

int runLab(SDL_Window* win, World& world, const char* script) {
    const HeadShape* head = world.headShape();
    if (!head) { mc::logMessage("lany: there is no head to look at"); return 1; }
    Lab lab(win, world, *head);
    if (!lab.ui.start()) return 1;
    SDL_GetWindowSizeInPixels(win, &lab.ui.w, &lab.ui.h);
    SDL_SetWindowRelativeMouseMode(win, false);
    SDL_ShowCursor();
    lab.populate();
    std::vector<std::string> todo;
    if (script) { std::istringstream in(script); std::string c; while (std::getline(in, c, ';')) todo.push_back(c); }
    std::size_t next = 0;
    int wait = 8;
    std::string shot;
    Uint64 last = SDL_GetTicksNS();
    while (lab.running) {
        const Uint64 now = SDL_GetTicksNS();
        const double dt = static_cast<double>(now - last) * 1e-9;
        last = now, lab.time += script ? 0.016 : dt, lab.frameMs += (dt * 1000.0 - lab.frameMs) * 0.05;
        lab.pressed = lab.released = false;
        SDL_Event e;
        while (SDL_PollEvent(&e)) if (!script) lab.event(e);
        if (lab.clickX >= 0) lab.mx = lab.pressX = lab.clickX, lab.my = lab.pressY = lab.clickY, lab.down = lab.pressed = true, lab.clickX = -1, lab.clicking = true;
        else if (lab.clicking) lab.down = false, lab.released = true, lab.clicking = false;
        lab.frame();
        if (script && --wait <= 0) {
            if (!shot.empty()) lab.dump(shot), shot.clear();
            while (next < todo.size() && shot.empty() && wait <= 0) {
                std::istringstream in(todo[next]);
                std::string k;
                in >> k;
                if (k == "dump") in >> shot, wait = 6; else lab.command(todo[next]);
                if (k == "click") wait = 4;
                ++next;
            }
            if (next >= todo.size() && shot.empty()) lab.running = false;
        }
        SDL_GL_SwapWindow(win);
    }
    return 0;
}

}  // namespace lany
