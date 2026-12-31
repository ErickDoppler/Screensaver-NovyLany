// Novy Lany: a screen saver, and the beginning of a game. A village by a misty sea, a road that comes back to itself after twenty-five kilometres, and a land that
// goes on for as long as one walks; an old man on it, and a machine on four legs that goes with him.
//
//   NovyLany        full screen (so does /s, as Windows starts a screen saver; /c and /p, its settings and its little preview, do nothing)
//   NovyLany --window 1920x1080 [--vr|--novr] [--camera 0..9|--film] [--hour 0..24] [--fast] [--mute] [--frames N --dump out.png] [--hidden] [--log file]
//
// F1 says what the keys are (kHelp). It opens on the walker, who walks by himself until a key takes him over; a minute with nothing touched, and he goes on alone.
// Only Esc ends it. It is one file, and writes none but the pictures it is asked for. As a screen saver it makes no sound: only the .exe does.
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <array>
#include <windows.h>
#endif
#include <SDL3/SDL.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include "stb_image_write.h"
#pragma GCC diagnostic pop

#include "core/jobs.hpp"
#include "core/log.hpp"
#include "gfx/gl.hpp"
#include "render/textpage.hpp"
#include "vr/vr.hpp"
#undef near
#undef far
#include "sound.hpp"
#include "sticks.hpp"
#include "world.hpp"
#include "lab.hpp"

using namespace mc;

namespace {

constexpr float kFast = 10.0f;   // J
const char* const kName = "Novy Lany";

// What F1 shows.
const char* const kHelp =
    "# NOVY LANY\n"
    "\n"
    "## THE WALKER, 1\n"
    "W A S D - walk\n"
    "Mouse - look round, Wheel - how near\n"
    "Shift - run, Space - jump\n"
    "E - take a thing, put it down\n"
    "Left button - throw it, or push it\n"
    "C - call the cart, E - ride it\n"
    "F - he walks on by himself\n"
    "F again - on to the next place\n"
    "1 again - through his own eyes\n"
    "In deep water he swims\n"
    "A minute untouched, and he walks on alone\n"
    "|||\n"
    "# \xC2\xA0\n"
    "\n"
    "## CAMERAS\n"
    "1 - the walker\n"
    "2 - the village over the sea\n"
    "3 - the harvest\n"
    "4 - the lighthouse\n"
    "5 - the harbour\n"
    "6 - the windmills\n"
    "7 - the market\n"
    "8 - the church on the hill\n"
    "9 - the meadow\n"
    "0 - from above\n"
    "Enter - the film, again: its next picture\n"
    "\n"
    "## FLYING (from any camera but the first)\n"
    "W A S D - fly, Space / Ctrl - up / down\n"
    "Mouse - look round, Wheel - zoom\n"
    "Shift - five times faster\n"
    "Q / E - slower / faster\n"
    "|||\n"
    "# \xC2\xA0\n"
    "\n"
    "## EVERYTHING\n"
    "T - two hours on\n"
    "J - ten times as fast, on and off\n"
    "N - sound on and off\n"
    "F12, Print Screen - save the picture beside this program\n"
    "V - headset on and off\n"
    "F1 - this page\n"
    "Esc - end\n"
    "\n"
    "The road by the sea comes back to where it began; eight others leave it, and the land beyond them has no end.\n"
    "\n"
    "F1 again - game pad, headset\n";
const char* const kHands =
    "# WITH YOUR HANDS\n"
    "\n"
    "## GAME PAD\n"
    "Left stick - walk, or fly\n"
    "Right stick - look round\n"
    "Left stick click - run, faster\n"
    "A - jump\n"
    "B - take, put down, ride\n"
    "RT - throw\n"
    "X - he walks on by himself; to the next place\n"
    "Y - his own eyes / from behind\n"
    "LB / RB - down / up, when flying\n"
    "Cross left / right - cameras\n"
    "Back - two hours on, Start - this page\n"
    "|||\n"
    "# \xC2\xA0\n"
    "\n"
    "## HEADSET, THE WALKER\n"
    "Left stick - walk where you look\n"
    "Right stick - turn yourself\n"
    "Either grip - run\n"
    "Right trigger - throw\n"
    "A - jump, B - by himself, to the next place\n"
    "X - take, put down, ride\n"
    "Y - this page\n"
    "Left stick click - next camera\n"
    "Right stick click - two hours on\n"
    "|||\n"
    "# \xC2\xA0\n"
    "\n"
    "## HEADSET, ELSEWHERE\n"
    "Left stick - fly where you look\n"
    "Right stick - turn yourself, up / down\n"
    "Either grip - faster\n"
    "A / X - next / last camera\n"
    "B - the film, Y - this page\n"
    "\n"
    "## ALWAYS\n"
    "Both sticks held in for a second, or R - sit straight ahead again\n"
    "B on the keyboard - the darkened edges when you move fast\n";
const char* const kNoHeadset =
    "# NO HEADSET\n"
    "\n"
    "Switch the headset on, connect it to this computer (Meta Quest Link, SteamVR) and press V again.\n";
const char* const kLoading =
    "# NOVY LANY\n"
    "\n"
    "# \xC2\xA0\n";

GLuint makeProgram(const char* vert, const char* frag) {
    GLuint p = glCreateProgram();
    for (int k = 0; k < 2; ++k) {
        GLuint s = glCreateShader(k ? GL_FRAGMENT_SHADER : GL_VERTEX_SHADER);
        const char* src = k ? frag : vert;
        glShaderSource(s, 1, &src, nullptr);
        glCompileShader(s);
        GLint ok = 0;
        glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char log[2048];
            glGetShaderInfoLog(s, sizeof log, nullptr, log);
            logMessage("lany: page: %s", log);
            return 0;
        }
        glAttachShader(p, s);
    }
    glLinkProgram(p);
    GLint ok = 0;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    return ok ? p : 0;
}
#ifdef _WIN32
// The picture to the clipboard, as Print Screen should have it: Windows itself can get only black from a full screen of this kind.
bool clip(int w, int h, const char* toFile) {
    const std::size_t row = static_cast<std::size_t>(w) * 4u, bytes = row * static_cast<std::size_t>(h);
    BITMAPINFOHEADER head{};
    head.biSize = sizeof head;
    head.biWidth = w;
    head.biHeight = h;   // (from the bottom up, as GL reads)
    head.biPlanes = 1;
    head.biBitCount = 32;
    head.biSizeImage = static_cast<DWORD>(bytes);
    HGLOBAL block = GlobalAlloc(GMEM_MOVEABLE, sizeof head + bytes);
    if (!block) return false;
    auto* p = static_cast<unsigned char*>(GlobalLock(block));
    std::memcpy(p, &head, sizeof head);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, w, h, GL_BGRA, GL_UNSIGNED_BYTE, p + sizeof head);
    if (toFile) {   // (development: a .bmp instead, so that nobody's clipboard is touched)
        BITMAPFILEHEADER file{0x4D42, static_cast<DWORD>(sizeof file + sizeof head + bytes), 0, 0, static_cast<DWORD>(sizeof file + sizeof head)};
        if (std::FILE* f = std::fopen(toFile, "wb")) {
            std::fwrite(&file, sizeof file, 1, f);
            std::fwrite(p, 1, sizeof head + bytes, f);
            std::fclose(f);
        }
        GlobalUnlock(block);
        GlobalFree(block);
        return true;
    }
    GlobalUnlock(block);
    bool ok = false;
    if (OpenClipboard(nullptr)) {
        EmptyClipboard();
        ok = SetClipboardData(CF_DIB, block) != nullptr;
        CloseClipboard();
    }
    if (!ok) GlobalFree(block);
    return ok;
}
#endif

// The picture as a .png beside this program; where that folder takes no files (an installed screen saver's), in Pictures.
// (packed in its own thread: the picture goes on meanwhile)
std::thread savePicture(int w, int h) {
    std::vector<unsigned char> px(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    char when[64] = "";
    const std::time_t now = std::time(nullptr);
    std::strftime(when, sizeof when, "NovyLany %Y-%m-%d %H-%M-%S", std::localtime(&now));
    return std::thread([w, h, px = std::move(px), name = std::string(when)] {
        for (const char* dir : {SDL_GetBasePath(), SDL_GetUserFolder(SDL_FOLDER_PICTURES)}) {
            if (!dir) continue;
            std::string path = std::string(dir) + name + ".png";
            for (int n = 2; SDL_GetPathInfo(path.c_str(), nullptr); ++n) path = std::string(dir) + name + " (" + std::to_string(n) + ").png";
            SDL_IOStream* f = SDL_IOFromFile(path.c_str(), "wb");
            if (!f) continue;
            // (GL's rows run from the bottom up: packed from the last one back)
            const int packed = stbi_write_png_to_func([](void* to, void* data, int size) { SDL_WriteIO(static_cast<SDL_IOStream*>(to), data, static_cast<std::size_t>(size)); },
                                                      f, w, h, 3, px.data() + static_cast<std::size_t>(h - 1) * static_cast<std::size_t>(w) * 3, -w * 3);
            const bool ok = SDL_CloseIO(f) && packed;
            if (ok) {
                logMessage("lany: picture saved as %s", path.c_str());
                return;
            }
            SDL_RemovePath(path.c_str());
        }
        logMessage("lany: the picture could not be saved");
    });
}


// A page of text over the picture.
class Pages {
public:
    bool start() {
        program_ = makeProgram(
            "#version 330 core\nuniform mat4 uAt;\nuniform vec4 uPart;\nout vec2 vUV;\n"
            "void main() { vec2 q = vec2(gl_VertexID & 1, gl_VertexID >> 1); vUV = uPart.xy + q * uPart.zw; gl_Position = uAt * vec4(q * 2.0 - 1.0, 0.0, 1.0); }\n",
            "#version 330 core\nuniform sampler2D uPage;\nuniform int uKind;\nuniform float uShow;\nin vec2 vUV;\nout vec4 oColour;\n"
            "void main() {\n"
            "    vec4 t = texture(uPage, vUV);\n"
            "    vec3 ink = vec3(0.86, 0.92, 0.98) * t.r + vec3(0.25, 0.92, 0.95) * t.g;\n"
            "    float a = max(t.r, t.g);\n"
            "    oColour = vec4(mix(vec3(0.008, 0.016, 0.030), ink / max(a, 0.01), a), mix(0.80, 1.0, a) * uShow);\n"
            "    if (uKind == 1) oColour.rgb *= oColour.a;\n"
            "}\n");
        glGenVertexArrays(1, &none_);
        return program_ != 0;
    }
    // Text as a texture, its body `px` pixels high.
    void set(const std::string& text, int width, int px) {
        if (text == text_ && width == width_) return;
        text_ = text;
        width_ = width;
        render::TextPage page;
        if (!render::layoutPage(text.c_str(), width, px, page)) {   // (no system fonts to set it in: to the console)
            for (const std::string& l : render::plainLines(text.c_str())) std::fprintf(stderr, "%s\n", l.c_str());
            w_ = h_ = 0;
            return;
        }
        // With a margin all round.
        const int m = px * 2;
        w_ = page.width + 2 * m;
        h_ = page.height + 2 * m;
        std::vector<unsigned char> all(static_cast<std::size_t>(w_) * static_cast<std::size_t>(h_) * 2u, 0);
        for (int y = 0; y < page.height; ++y)
            std::memcpy(&all[(static_cast<std::size_t>(h_ - 1 - m - y) * static_cast<std::size_t>(w_) + static_cast<std::size_t>(m)) * 2u],
                        &page.pixels[static_cast<std::size_t>(y) * static_cast<std::size_t>(page.width) * 2u], static_cast<std::size_t>(page.width) * 2u);
        if (!texture_) glGenTextures(1, &texture_);
        glBindTexture(GL_TEXTURE_2D, texture_);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RG8, w_, h_, 0, GL_RG, GL_UNSIGNED_BYTE, all.data());
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }
    // In the middle of the window, or its foot, a pixel of it on a pixel.
    void flat(int w, int h, float show, bool foot = false) {
        Mat4 m;
        m.m[0] = static_cast<float>(w_) / static_cast<float>(w);
        m.m[5] = static_cast<float>(h_) / static_cast<float>(h);
        m.m[12] = (w - w_) % 2 ? 1.0f / static_cast<float>(w) : 0.0f;   // (on whole pixels)
        m.m[13] = (h - h_) % 2 ? 1.0f / static_cast<float>(h) : 0.0f;
        if (foot) m.m[13] = static_cast<float>(h_ + (h / 24) * 2 - h) / static_cast<float>(h);
        quad(texture_, m, {0.0f, 0.0f, 1.0f, 1.0f}, 0, show);
    }
    // Standing in a room, `wide` metres across.
    void standing(const Mat4& view, Vec3 at, Vec3 right, float wide, float show) {
        const float x = 0.5f * wide, y = x * static_cast<float>(h_) / static_cast<float>(std::max(w_, 1));
        const Vec3 n = cross(right, Vec3{0.0f, 1.0f, 0.0f});
        Mat4 m;
        m.m[0] = right.x * x; m.m[1] = 0.0f; m.m[2] = right.z * x;
        m.m[5] = y;
        m.m[8] = n.x; m.m[9] = n.y; m.m[10] = n.z;
        m.m[12] = at.x; m.m[13] = at.y; m.m[14] = at.z;
        quad(texture_, view * m, {0.0f, 0.0f, 1.0f, 1.0f}, 0, show);
    }
    // Alone, filling what is bound: a sheet the headset hangs up by itself (premultiplied, as it wants it).
    void whole(float show) {
        glViewport(0, 0, w_, h_), glClearColor(0.0f, 0.0f, 0.0f, 0.0f), glClear(GL_COLOR_BUFFER_BIT);
        quad(texture_, Mat4{}, {0.0f, 0.0f, 1.0f, 1.0f}, 1, show);
    }
    int width() const { return w_; }
    int height() const { return h_; }

private:
    void quad(GLuint texture, const Mat4& at, Vec4 part, int kind, float show) {
        if (!texture) return;
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        if (kind == 0) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        glUseProgram(program_);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, texture);
        glUniform1i(glGetUniformLocation(program_, "uPage"), 0);
        glUniform1i(glGetUniformLocation(program_, "uKind"), kind);
        glUniform1f(glGetUniformLocation(program_, "uShow"), show);
        glUniform4f(glGetUniformLocation(program_, "uPart"), part.x, part.y, part.z, part.w);
        glUniformMatrix4fv(glGetUniformLocation(program_, "uAt"), 1, GL_FALSE, at.m);
        glBindVertexArray(none_);
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        glBindVertexArray(0);
        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
    }
    GLuint program_ = 0, none_ = 0, texture_ = 0;
    std::string text_;
    int width_ = 0, w_ = 0, h_ = 0;
};

// The room the headset's wearer is in: it goes where the camera goes, and turns only by the stick, and at a cut.
struct Room {
    float yaw = 0.0f;
    Vec3 out(Vec3 v) const {   // a direction of the room's in the world
        const Vec3 f{std::sin(yaw), 0.0f, -std::cos(yaw)};
        return cross(f, Vec3{0.0f, 1.0f, 0.0f}) * v.x + Vec3{0.0f, v.y, 0.0f} - f * v.z;
    }
};

// Is this file the screen saver, by its name? Then it is silent, however it was started.
bool namedSaver(const char* self) {
    const std::string s = self ? self : "";
    return s.size() > 4 && SDL_strcasecmp(s.c_str() + s.size() - 4, ".scr") == 0;
}

void writePng(const char* path, unsigned framebuffer, int w, int h) {
    std::vector<unsigned char> px(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 3);
    glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px.data());
    stbi_flip_vertically_on_write(1);
    stbi_write_png(path, w, h, 3, px.data(), w * 3);
    stbi_flip_vertically_on_write(0);
}

// (development) What changes all at once, and not as things do that move: in squares of 24 pixels, much more stir in one frame than in the one before and the
// one after (MegaCities-TheJar/docs/STABLE-VIEW.md, check B).
struct Jumps {
    static constexpr int kTile = 24;
    std::vector<unsigned char> seen[2], was, is;
    std::vector<float> stir[3];
    int many = 0, x = 0, y = 0, at = 0, w = 0, h = 0;
    float most = 0.0f;
    std::vector<int> when = std::vector<int>(200, 0);
    void take(int w_, int h_, int local, double) {
        w = w_, h = h_;
        const int tw = w / kTile, th = h / kTile;
        std::vector<unsigned char> now(static_cast<std::size_t>(w * h * 3));
        glBindFramebuffer(GL_FRAMEBUFFER, 0), glPixelStorei(GL_PACK_ALIGNMENT, 1), glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, now.data());
        std::vector<float> d(static_cast<std::size_t>(tw * th), 0.0f);
        if (local > 0) parallelFor(th, [&](int j) {
            for (int i = 0; i < tw; ++i) {
                int s = 0;
                for (int r = 0; r < kTile; ++r) { const std::size_t o = static_cast<std::size_t>(((j * kTile + r) * w + i * kTile) * 3); for (std::size_t k = 0; k < kTile * 3; ++k) s += std::abs(static_cast<int>(now[o + k]) - static_cast<int>(seen[1][o + k])); }
                d[static_cast<std::size_t>(j * tw + i)] = static_cast<float>(s) / static_cast<float>(kTile * kTile * 3);
            }
        });
        stir[0].swap(stir[1]), stir[1].swap(stir[2]), stir[2] = d;
        if (local > 14) for (int j = 1; j + 1 < th; ++j) for (int i = 1; i + 1 < tw; ++i) {
            float side = 0.0f;
            for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) { const auto k = static_cast<std::size_t>((j + b) * tw + i + a); side = std::max({side, stir[0][k], stir[2][k]}); }
            const float score = stir[1][static_cast<std::size_t>(j * tw + i)] - 1.3f * side;
            if (score > 2.0f) ++many, ++when[static_cast<std::size_t>(local - 1)];
            if (score > most) most = score, at = local - 1, x = i * kTile, y = h - (j + 1) * kTile, was = seen[0], is = seen[1];
        }
        seen[0].swap(seen[1]), seen[1].swap(now);
    }
    void tell(const char* to, int place, double into) {
        std::string frames_;
        for (std::size_t k = 0; k < when.size(); ++k) if (when[k]) frames_ += " " + std::to_string(k) + ":" + std::to_string(when[k]);
        logMessage("jumps: place %d, %.0f s in: %d squares, the worst %.1f of 255 at frame %d, %d %d; by frame:%s", place, into, many, static_cast<double>(most), at, x, y, frames_.substr(0, 180).c_str());
        if (most > 2.0f) {
            std::vector<unsigned char> two(static_cast<std::size_t>(480 * 240 * 3));
            const int x0 = std::clamp(x - 108, 0, w - 240), y0 = std::clamp(y - 108, 0, h - 240);
            for (int r = 0; r < 240; ++r) for (int k = 0; k < 2; ++k) std::memcpy(&two[static_cast<std::size_t>((r * 480 + k * 240) * 3)], &(k ? is : was)[static_cast<std::size_t>(((h - 1 - y0 - r) * w + x0) * 3)], 720);
            stbi_write_png((std::string(to) + std::to_string(place) + ".png").c_str(), 480, 240, 3, two.data(), 480 * 3);
        }
        many = 0, most = 0.0f, std::fill(when.begin(), when.end(), 0);
    }
};

}  // namespace

#ifdef _WIN32
// On a laptop with two graphics cards: the fast one.
extern "C" {
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

int main(int argc, char** argv) {
    using lany::Mode;
    int width = 0, height = 0, frames = 0, held = -1;
    bool lab = false;
    const char* labScript = nullptr;
    bool hidden = false, headset = false, noHeadset = false, asSaver = false, help = false, mute = false, film = false, wantedPicture = false, survey = false;
    float hour = -1.0f, rate = 1.0f;
    std::vector<std::string> shots;   // (development) one picture after another in one go: "walk x,z,yaw", "fly x,z,up,yaw,pitch", "camera 3", "hour 1", "rain 1,0.9", "wait 60"; apart by ;
    const char *dump = nullptr, *grab = nullptr, *log = nullptr, *jumps = nullptr, *wav = nullptr;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        const auto next = [&]() { return i + 1 < argc ? argv[++i] : ""; };
        if ((a[0] == '/' || a[0] == '-') && (a[1] == 'c' || a[1] == 'C' || a[1] == 'p' || a[1] == 'P') && (a[2] == 0 || a[2] == ':')) return 0;
        if ((a[0] == '/' || a[0] == '-') && (a[1] == 's' || a[1] == 'S') && a[2] == 0) asSaver = true;   // (Windows started it as the screen saver)
        else if (!std::strcmp(a, "--window")) std::sscanf(next(), "%dx%d", &width, &height);
        else if (!std::strcmp(a, "--camera")) held = std::clamp(std::atoi(next()), 0, 9);
        else if (!std::strcmp(a, "--film")) film = true;
        else if (!std::strcmp(a, "--frames")) frames = std::atoi(next());
        else if (!std::strcmp(a, "--dump")) dump = next();
        else if (!std::strcmp(a, "--log")) log = next();
        else if (!std::strcmp(a, "--grab")) grab = next();             // (development: where Print Screen writes instead of the clipboard)
        else if (!std::strcmp(a, "--hidden")) hidden = true;
        else if (!std::strcmp(a, "--lab")) lab = true;           // the face laboratory (docs/FACES.md)
        else if (!std::strcmp(a, "--lab-script")) lab = true, labScript = next();
        else if (!std::strcmp(a, "--vr")) headset = true;
        else if (!std::strcmp(a, "--novr")) noHeadset = true;          // (no looking for a headset)
        else if (!std::strcmp(a, "--mute")) mute = true;
        else if (!std::strcmp(a, "--jumps")) jumps = next();           // (development) 200 frames at each of six places: what changes all at once; the worst of each to <this>N.png
        else if (!std::strcmp(a, "--hour")) hour = static_cast<float>(std::atof(next()));   // (development) 0 to 24
        else if (!std::strcmp(a, "--shots")) {
            std::string all = next();
            for (std::size_t k = 0; k <= all.size();) { const std::size_t e = std::min(all.find(';', k), all.size()); shots.push_back(all.substr(k, e - k)), k = e + 1; }
        }
        else if (!std::strcmp(a, "--help-page")) help = true;
        else if (!std::strcmp(a, "--survey")) survey = true;      // (development) walks the whole loop without a picture
        else if (!std::strcmp(a, "--wav")) wav = next();          // (development) half a minute of what is heard, to a file
        else if (!std::strcmp(a, "--fast")) rate = kFast;
    }
    // One file, and it leaves none behind: no log unless one is asked for.
#ifdef _WIN32
    logSetFile(log ? log : "NUL");
#else
    logSetFile(log ? log : "/dev/null");
#endif
    if (survey || wav) {
        lany::World w;
        w.prepare();
        if (survey) w.survey("");
        if (wav) { lany::Sound s; lany::Cues c; c.sea = 0.5f, c.wind = 0.8f, c.birds = 1.0f, c.leaves = 0.3f, c.gulls = 0.6f, c.village = 0.5f, c.bellNear = 0.6f; s.render(wav, c, 24.0f); }
        w.stop(), logFlush();
        return 0;
    }
    if (!SDL_Init(SDL_INIT_VIDEO)) return 1;
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    const bool full = width <= 0;
    SDL_Window* win = SDL_CreateWindow(kName, full ? 1920 : width, full ? 1080 : height,
                                       SDL_WINDOW_OPENGL | SDL_WINDOW_HIGH_PIXEL_DENSITY | (full ? SDL_WINDOW_FULLSCREEN : 0) | (hidden ? SDL_WINDOW_HIDDEN : 0));
    SDL_GLContext ctx = win ? SDL_GL_CreateContext(win) : nullptr;
    if (!ctx || gl::loadFunctions()) {
        if (!hidden) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kName, "This computer's graphics driver has no OpenGL 3.3. A newer driver may have it.", win);
        return 1;
    }
    SDL_GL_SetSwapInterval(1);
    if (full) SDL_HideCursor();
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    SDL_GL_SwapWindow(win);

    lany::World world;
    Pages pages, foot;
    bool good = pages.start() && foot.start();
    if (good) {   // it is built on the other cores, some seconds long; the window goes on answering meanwhile
        std::atomic<bool> built{false};
        std::thread builder([&] { world.prepare(), built = true; });
        const Uint64 t0 = SDL_GetTicksNS();
        while (!built) {
            SDL_Event e;
            while (SDL_PollEvent(&e))
                if (e.type == SDL_EVENT_QUIT || (e.type == SDL_EVENT_KEY_DOWN && e.key.scancode == SDL_SCANCODE_ESCAPE)) {
                    SDL_HideWindow(win);
                    logFlush();
                    std::_Exit(0);   // (the builders cannot be stopped half way; nothing of it is worth waiting for)
                }
            int w = width, h = height;
            SDL_GetWindowSizeInPixels(win, &w, &h);
            glViewport(0, 0, w, h), glClear(GL_COLOR_BUFFER_BIT);
            const float t = static_cast<float>(static_cast<double>(SDL_GetTicksNS() - t0) * 1e-9);
            const int px = std::max(std::min(h / 26, w / 46), 12);
            pages.set(kLoading, px * 24, px), pages.flat(w, h, 0.75f * smoothstep(0.3f, 1.6f, t));
            glEnable(GL_SCISSOR_TEST);   // and how far it is: a thin line
            const int wide = w / 5;
            glScissor((w - wide) / 2, h * 2 / 5, std::max(static_cast<int>(static_cast<float>(wide) * world.ready()), 1), std::max(h / 540, 1));
            const float s = 0.45f * smoothstep(0.3f, 1.6f, t);
            glClearColor(s, s * 0.80f, s * 0.60f, 1.0f), glClear(GL_COLOR_BUFFER_BIT), glClearColor(0.0f, 0.0f, 0.0f, 1.0f), glDisable(GL_SCISSOR_TEST);
            SDL_GL_SwapWindow(win);
            if (hidden) SDL_Delay(15);
        }
        builder.join();
    }
    if (!good || !world.start()) {
        logFlush();
        if (!hidden) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, kName, "This computer's graphics driver refused to draw the world. A newer driver may do it.", win);
        return 1;
    }
    if (lab) {
        const int code = lany::runLab(win, world, labScript);
        logFlush();
        return code;
    }
    lany::Input none;
    if (hour >= 0.0f) world.setHour(hour);
    if (held >= 0 && held != 1) world.choose(held);
    if (film) world.toFilm();

    lany::Sound sound;
    const bool heard = !asSaver && !mute && !namedSaver(argc > 0 ? argv[0] : "") && !(hidden && dump) && sound.start();
    bool loud = true;

    struct Hand {
        bool key[7] = {};   // W S A D up down, Shift
        static int which(SDL_Scancode k) {
            switch (k) {
                case SDL_SCANCODE_W: return 0;
                case SDL_SCANCODE_S: return 1;
                case SDL_SCANCODE_A: return 2;
                case SDL_SCANCODE_D: return 3;
                case SDL_SCANCODE_SPACE: return 4;
                case SDL_SCANCODE_LCTRL:
                case SDL_SCANCODE_RCTRL: return 5;
                case SDL_SCANCODE_LSHIFT:
                case SDL_SCANCODE_RSHIFT: return 6;
                default: return -1;
            }
        }
        void letGo() { std::fill(std::begin(key), std::end(key), false); }
    } hand;
    graveyard::Sticks sticks;
    sticks.start(hidden);
    SDL_Joystick* made = nullptr;              // (development: a stick that is not there)
    bool jump = false, use = false, toss = false;
    std::string caption;                       // what is said at the picture's foot, and how long yet
    float captionFor = 0.0f, captionShow = 0.0f;
    const auto say = [&](std::string what, float how) { caption = std::move(what), captionFor = how; };
    const auto told = [&](const char* what) { if (what && !asSaver) say(what, 4.0f); };
    Room room;
    float turned = 0.0f;   // how far the stick has turned the wearer from where the camera looks
    room.yaw = world.cameraYaw();

    bool running = true, blanked = false, comfort = true;
    std::int64_t shownWas = 0;
    int frame = 0, slow = 0, pace = -1, cutsWas = world.cuts();
    std::vector<float> times;   // (development) every frame's length
    float page = 0.0f, note = 0.0f, stir = 0.0f, zoom = 1.0f, narrow = 0.0f, bothHeld = 0.0f, opening = 0.0f;
    Basis boardWay;
    Vec3 boardAt{0.0f, 0.0f, 0.0f};   // the page in the headset's room
    bool board = false;
    const char* words = kHelp;
    bool hands_ = false;              // the second page of it
    const auto setPace = [&](int interval) {
        if (std::getenv("MC_NOVSYNC")) interval = 0;   // (development: what a frame really costs)
        if (pace != interval) SDL_GL_SetSwapInterval(interval), pace = interval;
    };
    const auto toHeadset = [&](bool on) {
        if (on && !vr::running()) {
            if (vr::init(kName)) board = false, turned = 0.0f;
            else note = 7.0f;
        } else if (!on && vr::running()) vr::shutdown();
    };
    if (headset) toHeadset(true);
    // A headset is looked for by itself: at the start, and again every little while until one is there (V puts it away, and then it is not looked for).
    // Not when Windows started it as the screen saver: nobody asked for the headset then (V still takes it up).
    const bool lookFor = !asSaver && !headset && !noHeadset && !hidden && !dump && frames <= 0 && !grab;
    bool putAway = false;
    Uint64 lastLook = SDL_GetTicksNS();
    if (lookFor && vr::init(kName)) board = false;
    if (!hidden) SDL_RaiseWindow(win);   // (the keys and the mouse are its own from the start)
    if (!hidden) SDL_SetWindowRelativeMouseMode(win, true);
    std::thread saving;
    Uint64 was = SDL_GetTicksNS();
    const Uint64 began = was;
    float mouseX = 0.0f, mouseY = 0.0f;
    while (running) {
        // The headset's frame comes first: it waits for the headset, and says where the head will be.
        if (vr::running() && vr::ended()) vr::shutdown();
        if (lookFor && !putAway && !vr::running() && SDL_GetTicksNS() - lastLook > 15000000000ull) {
            lastLook = SDL_GetTicksNS();
            if (vr::init(kName)) board = false, turned = 0.0f;
        }
        const bool worn = vr::running() && vr::beginFrame(), stereo = worn && vr::shouldRender();
        SDL_Event e;
        stir *= 0.9f;
        mouseX = mouseY = 0.0f;
        bool touched = false;
        while (SDL_PollEvent(&e)) {
            switch (e.type) {
                case SDL_EVENT_QUIT: running = false; break;
                case SDL_EVENT_WINDOW_FOCUS_LOST: hand.letGo(); break;
                case SDL_EVENT_MOUSE_MOTION:
                    if (stereo || frame <= 20) break;
                    stir += std::abs(e.motion.xrel) + std::abs(e.motion.yrel);   // a real movement, not a table's trembling
                    if (world.mode() != Mode::Free && stir < (world.mode() == Mode::Film ? 24.0f : 8.0f)) break;
                    if (world.mode() == Mode::Film || world.mode() == Mode::Place) world.seize();
                    mouseX += e.motion.xrel / zoom, mouseY += e.motion.yrel / zoom, touched = true;
                    break;
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                    if (!stereo && world.mode() == Mode::Walk && e.button.button == SDL_BUTTON_LEFT) toss = touched = true;
                    if (!stereo && world.mode() == Mode::Walk && e.button.button == SDL_BUTTON_RIGHT) use = touched = true;
                    break;
                case SDL_EVENT_MOUSE_WHEEL:
                    if (world.mode() == Mode::Walk) world.nearer(e.wheel.y);   // (behind the walker the wheel moves the camera, not the lens)
                    else zoom = std::clamp(zoom * std::exp(0.18f * e.wheel.y), 0.7f, 12.0f);
                    break;
                case SDL_EVENT_KEY_UP:
                    if (e.key.scancode == SDL_SCANCODE_PRINTSCREEN) wantedPicture = true;   // (on release: after Windows has put its own there)
                    if (const int k = Hand::which(e.key.scancode); k >= 0) hand.key[k] = false;
                    break;
                case SDL_EVENT_KEY_DOWN: {
                    if (e.key.repeat) break;
                    const SDL_Scancode c = e.key.scancode;
                    if (c == SDL_SCANCODE_ESCAPE) {
                        if (help) help = false;   // (the panel first: Escape closes what is open, and only then the program)
                        else if (note > 0.0f) note = 0.0f;   // (then the message about the headset, then the program)
                        else running = false;
                    }
                    else if (c == SDL_SCANCODE_F1) { if (!help) help = true, hands_ = false; else if (!hands_) hands_ = true; else help = false; note = 0.0f; }
                    else if (c == SDL_SCANCODE_F12) wantedPicture = true;
                    else if (c == SDL_SCANCODE_T) world.nextHour();
                    else if (c == SDL_SCANCODE_F) { if (world.mode() != Mode::Walk) zoom = 1.0f; told(world.onward()); }
                    else if (world.mode() == Mode::Walk && c == SDL_SCANCODE_E) use = touched = true;
                    else if (world.mode() == Mode::Walk && c == SDL_SCANCODE_C) told(world.call()), touched = true;
                    else if (world.mode() != Mode::Walk && c == SDL_SCANCODE_Q) world.slower(), touched = true;
                    else if (world.mode() != Mode::Walk && c == SDL_SCANCODE_E) world.faster(), touched = true;
                    else if (c == SDL_SCANCODE_J) rate = rate > 1.0f ? 1.0f : kFast;
                    else if (c == SDL_SCANCODE_N) loud = !loud;
                    else if (c == SDL_SCANCODE_R) vr::recenter(), turned = 0.0f;
                    else if (c == SDL_SCANCODE_B) comfort = !comfort;
                    else if (c == SDL_SCANCODE_V) {
                        if (note > 0.0f) note = 0.0f;
                        else toHeadset(!vr::running()), putAway = !vr::running();
                    }
                    else if ((c >= SDL_SCANCODE_1 && c <= SDL_SCANCODE_0) || (c >= SDL_SCANCODE_KP_1 && c <= SDL_SCANCODE_KP_0)) {
                        world.choose((static_cast<int>(c) - static_cast<int>(c >= SDL_SCANCODE_KP_1 ? SDL_SCANCODE_KP_1 : SDL_SCANCODE_1) + 1) % 10), zoom = 1.0f, stir = 0.0f;
                    }
                    else if (c == SDL_SCANCODE_RETURN || c == SDL_SCANCODE_KP_ENTER) world.toFilm(), zoom = 1.0f;
                    else if (const int k = Hand::which(c); k >= 0) {
                        hand.key[k] = true;
                        if (k == 4 && world.mode() == Mode::Walk) jump = true;
                        if (k != 6 && (world.mode() == Mode::Film || world.mode() == Mode::Place)) world.seize();
                    }
                    break;
                }
                case SDL_EVENT_JOYSTICK_ADDED:
                case SDL_EVENT_JOYSTICK_REMOVED: sticks.on(e); break;
                default: break;
            }
        }
        const Uint64 now = SDL_GetTicksNS();
        const float real = static_cast<float>(static_cast<double>(now - was) * 1e-9);
        float dt = dump || jumps ? 1.0f / 60.0f : std::min(real, 0.1f);
        if (stereo && !dump) {
            // In the headset the world is stepped by the time between the frames' display times, not by the clock of the loop: the loop's own time
            // wanders by a millisecond or two a frame, and the eyes see that as everything going forward, back and forward again.
            const std::int64_t shown = vr::displayTimeNs();
            if (shownWas > 0 && shown > shownWas) dt = std::min(static_cast<float>(static_cast<double>(shown - shownWas) * 1e-9), 0.1f);
            else dt = 1.0f / vr::displayRate();
            shownWas = shown;
        } else shownWas = 0;
        was = now;
        if (frame > 2 && real > (stereo ? 1.5f / vr::displayRate() : 0.0185f)) ++slow;
        if (frame > 2) times.push_back(real);

        // The hands, the headset's controllers among them.
        lany::Input in;
        in.lookX = mouseX, in.lookY = mouseY;
        in.fast = hand.key[6];
        const bool walks = world.mode() == Mode::Walk;
        in.move = {static_cast<float>(hand.key[3] - hand.key[2]), walks ? 0.0f : static_cast<float>(hand.key[4] - hand.key[5]), static_cast<float>(hand.key[0] - hand.key[1])};
        in.headset = stereo;
        // Sticks and pads.
        sticks.read();
        if (!sticks.arrived.empty()) { if (!asSaver) say(sticks.arrived + " is ready. F1 twice says what it does", 5.0f); sticks.arrived.clear(); }
        const auto nextCamera = [&](int by) { const int at = world.camera(); world.choose(at < 0 ? (by > 0 ? 1 : 0) : (at + by + 10) % 10), zoom = 1.0f; };
        if (walks) {
            in.move = in.move + Vec3{sticks.moveX, 0.0f, sticks.moveZ}, in.fast = in.fast || sticks.fast;
            jump = jump || sticks.smoke, use = use || sticks.again;
            static bool fired = false;
            if (sticks.fire && !fired) toss = true;
            fired = sticks.fire;
            if (sticks.view) world.choose(1);
        } else {
            in.move = in.move + Vec3{sticks.moveX, sticks.moveY, sticks.moveZ}, in.fast = in.fast || sticks.fast;
            if (sticks.view) world.choose(1), zoom = 1.0f;
            if ((sticks.moveX != 0.0f || sticks.moveZ != 0.0f || sticks.lookX != 0.0f) && (world.mode() == Mode::Film || world.mode() == Mode::Place)) world.seize();
        }
        in.lookX += sticks.lookX * 900.0f * dt, in.lookY += sticks.lookY * 700.0f * dt;
        if (sticks.autopilot) { if (!walks) zoom = 1.0f; told(world.onward()); }
        if (sticks.hour) world.nextHour();
        if (sticks.help) help = !help, hands_ = true, note = 0.0f;
        if (sticks.next || sticks.last) nextCamera(sticks.next ? 1 : -1);
        touched = touched || sticks.any;
        float spinning = 0.0f;
        if (stereo) {
            const vr::Input& pad = vr::input();
            in.gaze = room.out(vr::view(0)->basis.z * -1.0f);
            const auto dead = [](float v) { return std::abs(v) < 0.18f ? 0.0f : (v - (v > 0.0f ? 0.18f : -0.18f)) / 0.82f; };
            const Vec3 push{dead(pad.stickX[0]), std::abs(pad.stickY[1]) > std::abs(pad.stickX[1]) ? dead(pad.stickY[1]) : 0.0f, dead(pad.stickY[0])};
            static bool pulled = false;
            in.move = in.move + (walks ? Vec3{push.x, 0.0f, push.z} : push);
            if (walks && pad.trigger[1] > 0.5f && !pulled) toss = true;
            pulled = pad.trigger[1] > 0.5f;
            if (pad.squeeze[1] > 0.5f || pad.squeeze[0] > 0.5f) in.fast = true;
            if (length(push) > 0.0f && (world.mode() == Mode::Film || world.mode() == Mode::Place)) world.seize();
            if (std::abs(pad.stickX[1]) >= std::abs(pad.stickY[1])) spinning = dead(pad.stickX[1]), turned += spinning * 1.75f * dt;   // (about 100 degrees a second at the end)
            if (walks) {
                if (pad.lowerEdge[1]) jump = true;
                if (pad.lowerEdge[0]) use = true;
                if (pad.upperEdge[1]) told(world.onward());
                if (pad.stickClickEdge[0] && !pad.stickClick[1]) nextCamera(1);
            } else {
                if (pad.lowerEdge[1]) nextCamera(1);
                if (pad.lowerEdge[0]) nextCamera(-1);
                if (pad.upperEdge[1]) world.toFilm();
            }
            if (pad.upperEdge[0]) help = !help, hands_ = true, note = 0.0f;
            if (pad.stickClick[0] && pad.stickClick[1]) {
                if (bothHeld < 1.0f && (bothHeld += dt) >= 1.0f) vr::recenter(), turned = 0.0f;
            } else {
                bothHeld = 0.0f;
                if (pad.stickClickEdge[0] && !walks) rate = rate > 1.0f ? 1.0f : kFast;
                if (pad.stickClickEdge[1]) world.nextHour();
            }
        }
        in.jump = jump, in.toss = toss, in.touched = touched || jump || use || toss || spinning != 0.0f || length(in.move) > 0.0f;
        if (use) told(world.use());
        jump = use = toss = false;
        const Mode modeWas = world.mode();
        world.advance(dt * (frame > 0 ? 1.0f : 0.0f) * rate, in);
        if (world.cuts() != cutsWas) cutsWas = world.cuts(), turned = 0.0f, room.yaw = world.cameraYaw();   // a cut: the headset's room turns to the new camera
        (void)modeWas;
        if (stereo) room.yaw += spinning * 1.75f * dt;
        else room.yaw = world.cameraYaw();
        // The edges darken when the wearer is moved fast or turned: what is seen moving at the edge of the eye is what makes people sick.
        const float moving = !stereo || !comfort ? 0.0f : std::max(world.mode() == Mode::Film ? 0.35f : smoothstep(3.0f, 60.0f, world.speed()), std::abs(spinning));
        narrow += (0.55f * moving - narrow) * (1.0f - std::exp(-dt * 5.0f));

        note = std::max(note - dt, 0.0f);
        page += std::clamp((help || note > 0.0f ? 1.0f : 0.0f) - page, -dt * 4.0f, dt * 4.0f);
        if (help || note > 0.0f) words = help ? (hands_ ? kHands : kHelp) : kNoHeadset;
        opening = dump || jumps ? 1.0f : std::min(opening + dt / 1.6f, 1.0f);
        const float fade = world.lit() * smoothstep(0.0f, 1.0f, opening);
        if (heard) sound.hear(world.cues(), loud ? opening * (0.35f + 0.65f * world.lit()) : 0.0f);
        int w = width, h = height;
        SDL_GetWindowSizeInPixels(win, &w, &h);
        if (stereo) {
            setPace(0);
            if (page <= 0.0f) board = false;
            else {
                if (!board) {   // it hangs where the wearer looked when it was called
                    const vr::View& v = *vr::view(0);
                    Vec3 f{-v.basis.z.x, 0.0f, -v.basis.z.z};
                    f = length(f) > 0.05f ? normalize(f) : Vec3{0.0f, 0.0f, -1.0f};
                    boardAt = v.position + f * 1.7f;
                    boardWay.x = cross(f, Vec3{0.0f, 1.0f, 0.0f}), boardWay.y = {0.0f, 1.0f, 0.0f}, boardWay.z = f * -1.0f;
                    board = true;
                }
                pages.set(words, words != kNoHeadset ? 1700 : 900, 26);
            }
            lany::Looks eyes[2];
            unsigned into_[2] = {0, 0};
            const int n = std::min(vr::viewCount(), 2);
            for (int i = 0; i < n; ++i) {
                const vr::View& v = *vr::view(i);
                eyes[i].basis.x = room.out(v.basis.x), eyes[i].basis.y = room.out(v.basis.y), eyes[i].basis.z = room.out(v.basis.z);
                eyes[i].head = room.out(v.position);
                eyes[i].left = v.tanLeft, eyes[i].right = v.tanRight, eyes[i].down = v.tanDown, eyes[i].up = v.tanUp;
                into_[i] = v.framebuffer;
            }
            world.draw(eyes, n, vr::view(0)->width, vr::view(0)->height, into_, fade, narrow);
            for (int i = 0; i < n && page > 0.0f && pages.width() > 0; ++i) {
                // The page hangs on a sheet the headset puts in its place itself, sharp whatever the world's pace; where it has none, in the picture.
                const float wide = words != kNoHeadset ? 2.0f : 1.1f, show = smoothstep(0.0f, 1.0f, page);
                if (const unsigned s = vr::sheet(vr::kSheetHud, i, pages.width(), pages.height())) {
                    glBindFramebuffer(GL_FRAMEBUFFER, s);
                    pages.whole(show);
                    vr::sheetAt(vr::kSheetHud, i, boardWay, boardAt, wide, wide * static_cast<float>(pages.height()) / static_cast<float>(pages.width()));
                } else {
                    const vr::View& v = *vr::view(i);
                    glBindFramebuffer(GL_FRAMEBUFFER, v.framebuffer), glViewport(0, 0, v.width, v.height);
                    pages.standing(mat4Frustum(v.tanLeft, v.tanRight, v.tanDown, v.tanUp, 0.05f, 50.0f) * mat4View(v.basis, v.position), boardAt, boardWay.x, wide, show);
                }
            }
            // Nothing is mirrored onto the screen while the headset is worn: a window swapped beside it costs a frame of the headset's time. The window is
            // blanked once, and left alone.
            if (!blanked) {
                glBindFramebuffer(GL_FRAMEBUFFER, 0);
                glViewport(0, 0, w, h);
                glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT);
                SDL_GL_SwapWindow(win);
                blanked = true;
            }
        } else if (worn) {
            setPace(0);   // (the headset is worn but wants no picture this frame: the window is still left alone)
        } else if (w > 0 && h > 0) {
            setPace(1);
            const lany::Looks eye = world.look(static_cast<float>(w) / static_cast<float>(h), world.mode() == Mode::Walk ? 1.0f : zoom);
            const unsigned screen = 0;
            world.draw(&eye, 1, w, h, &screen, fade, 0.0f);
            if (page > 0.0f) {
                const int px = std::max(std::min(h / 45, w / 80), 11);
                pages.set(words, words != kNoHeadset ? px * 70 : px * 36, px);
                pages.flat(w, h, smoothstep(0.0f, 1.0f, page));
            }
            captionFor = std::max(captionFor - dt, 0.0f), captionShow += std::clamp((captionFor > 0.0f && page <= 0.0f ? 1.0f : 0.0f) - captionShow, -dt * 3.0f, dt * 5.0f);
            if (captionShow > 0.0f) {
                const int px = std::max(std::min(h / 50, w / 80), 11);
                foot.set(caption, px * std::clamp(static_cast<int>(caption.size()) * 3 / 5, 8, 60), px), foot.flat(w, h, 0.85f * smoothstep(0.0f, 1.0f, captionShow), true);
            }
        }
        if (jumps && w > 0 && h > 0) {
            static Jumps look;
            const int local = frame % 200;
            look.take(w, h, local, 0.0);
            if (local == 199) {
                look.tell(jumps, frame / 200, 0.0);
                if (frame / 200 == 5) running = false;
                world.onward(), world.setHour(std::array<float, 6>{18.4f, 22.0f, 7.0f, 12.0f, 20.0f, 16.0f}[static_cast<std::size_t>(frame / 200) % 6]);
            }
        }
        ++frame;
        if (dump && !shots.empty()) {   // (development)
            static std::size_t shot = 0;
            static int wait = 0;
            static bool taken = true;
            if (!taken && --wait <= 0) {
                const std::string to = std::string(dump) + "." + std::to_string(shot);
                if (stereo) for (int i = 0; i < vr::viewCount(); ++i) writePng((to + (i ? ".right.png" : ".left.png")).c_str(), vr::view(i)->framebuffer, vr::view(i)->width, vr::view(i)->height);
                else writePng((to + ".png").c_str(), 0, w, h);
                world.log();
                taken = true;
            }
            while (taken && shot < shots.size()) {
                const char* c = shots[shot].c_str();
                float v[5] = {};
                wait = 20;
                if (std::sscanf(c, "walk %f,%f,%f", v, v + 1, v + 2) == 3) world.place(static_cast<double>(v[0]), static_cast<double>(v[1]), v[2]);
                else if (std::sscanf(c, "fly %f,%f,%f,%f,%f", v, v + 1, v + 2, v + 3, v + 4) == 5) world.put(static_cast<double>(v[0]), static_cast<double>(v[2]), static_cast<double>(v[1]), v[3], v[4]);
                else if (std::sscanf(c, "camera %f", v) == 1) world.choose(static_cast<int>(v[0])), wait = 200;
                else if (!std::strcmp(c, "film")) world.toFilm(), wait = 200;
                else if (!std::strcmp(c, "onward")) told(world.onward()), wait = 200;
                else if (!std::strcmp(c, "call")) told(world.call()), wait = 1;
                else if (!std::strcmp(c, "use")) told(world.use()), wait = 1;
                else if (std::sscanf(c, "hour %f", v) == 1) world.setHour(v[0]), wait = 130;
                else if (std::sscanf(c, "rain %f,%f", v, v + 1) == 2) world.weather(v[0], v[1]), wait = 130;
                else if (!std::strcmp(c, "on")) world.nextHour();
                else if (std::sscanf(c, "plug %f", v) == 1) {   // 1 a flight stick, 2 a game pad
                    SDL_VirtualJoystickDesc d;
                    SDL_INIT_INTERFACE(&d);
                    d.type = static_cast<Uint16>(v[0] > 1.5f ? SDL_JOYSTICK_TYPE_GAMEPAD : SDL_JOYSTICK_TYPE_FLIGHT_STICK), d.naxes = v[0] > 1.5f ? 6 : 4, d.nbuttons = v[0] > 1.5f ? 15 : 12, d.nhats = v[0] > 1.5f ? 0 : 1, d.name = v[0] > 1.5f ? "Pretended pad" : "Pretended stick";
                    if (made) SDL_DetachVirtualJoystick(SDL_GetJoystickID(made)), SDL_CloseJoystick(made);
                    made = SDL_OpenJoystick(SDL_AttachVirtualJoystick(&d));
                    if (!made) logMessage("lany: no pretended stick: %s", SDL_GetError());
                }
                else if (std::sscanf(c, "axis %f,%f", v, v + 1) == 2) SDL_SetJoystickVirtualAxis(made, static_cast<int>(v[0]), static_cast<Sint16>(v[1] * 32767.0f)), wait = 2;
                else if (std::sscanf(c, "press %f,%f", v, v + 1) == 2) SDL_SetJoystickVirtualButton(made, static_cast<int>(v[0]), v[1] > 0.5f), wait = 2;
                else if (std::sscanf(c, "hat %f", v) == 1) SDL_SetJoystickVirtualHat(made, 0, static_cast<Uint8>(v[0])), wait = 2;
                else if (!std::strncmp(c, "down ", 5) || !std::strncmp(c, "up ", 3)) {   // a key by its name: down and up
                    SDL_Event k{};
                    k.type = c[0] == 'd' ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP, k.key.scancode = SDL_GetScancodeFromName(std::strchr(c, ' ') + 1);
                    SDL_PushEvent(&k), wait = 1;
                }
                else if (std::sscanf(c, "wait %f", v) == 1) wait = static_cast<int>(v[0]);
                ++shot, taken = false;
            }
            if (taken) running = false;
        }
        const bool last = frames > 0 && frame >= frames;
        if (last && dump && !stereo) writePng(dump, 0, w, h);
        if (last && dump && stereo)
            for (int i = 0; i < vr::viewCount(); ++i) writePng((std::string(dump) + (i ? ".right.png" : ".left.png")).c_str(), vr::view(i)->framebuffer, vr::view(i)->width, vr::view(i)->height);
#ifdef _WIN32
        if (wantedPicture || (grab && last)) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            if (!clip(w, h, grab)) logMessage("lany: the clipboard would not take the picture");
        }
#endif
        if (wantedPicture) {
            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            if (saving.joinable()) saving.join();
            saving = savePicture(w, h);
            wantedPicture = false;
        }
        if (worn) vr::endFrame();
        if (std::getenv("MC_NOVSYNC")) glFinish();
        if (!worn) blanked = false, SDL_GL_SwapWindow(win);
        if (last) running = false;
    }
    if (frames > 0) {
        logMessage("lany: %d frames, %.1f a second, %d late", frame, static_cast<double>(frame) * 1e9 / static_cast<double>(std::max<Uint64>(SDL_GetTicksNS() - began, 1)), slow);
        world.log();
        if (!times.empty()) {
            std::sort(times.begin(), times.end());
            const auto at = [&](double q) { return static_cast<double>(times[std::min(times.size() - 1, static_cast<std::size_t>(q * static_cast<double>(times.size())))]) * 1000.0; };
            logMessage("lany: frame ms median %.2f, 95%% %.2f, 99%% %.2f, worst %.2f", at(0.5), at(0.95), at(0.99), static_cast<double>(times.back()) * 1000.0);
        }
    }
    if (heard) sound.stop();
    if (made) SDL_CloseJoystick(made);
    sticks.stop();
    if (saving.joinable()) saving.join();
    if (vr::running()) vr::shutdown();
    world.stop();
    SDL_GL_DestroyContext(ctx);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
