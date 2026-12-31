// The embroidery laboratory: part of the laboratory's one screen (included inside struct Lab, lab.cpp). A design is changed here, painted at once by world/ornament and worn by the
// village's own figures, or laid flat with its maps. docs/EMBROIDERY.md.

    bool cloth = false, comparing = false, dirty = true, pictureOld = true;
    Design shirt = designOf(1, kForWoman, 11), kept;          // the one being worked, and the one held for comparing
    std::vector<std::uint8_t> sheet, keptSheet;
    std::vector<std::string> troubles;
    int clothScreen = 0, garmentView = 0, map = 0;           // screens: worn, flat, sheet
    float clothScroll = 0.0f;
    GLuint pictures[2] = {0, 0};
    int pictureW = 0, pictureH = 0;
    std::uint64_t dice_ = 1;

    void setCloth(bool on) {
        if (on == cloth) return;
        cloth = on, turn = tilt = 0, zoom = 1, pan = {0, 0, 0}, view = 0, scroll = 0, dirty = true;
    }
    void redraw() { dirty = true; }
    std::uint64_t roll() { dice_ = dice_ * 6364136223846793005ull + 1442695040888963407ull; return (dice_ >> 20) % 1000000000ull + 1u; }
    void repaint() {
        if (!dirty) return;
        dirty = false, pictureOld = true;
        constexpr std::size_t kBytes = static_cast<std::size_t>(kOrnW) * kOrnH * 4;
        sheet.resize(kBytes), paintDesign(shirt, sheet.data()), troubles = checkDesign(shirt, sheet.data());
        world.shirt(0, sheet.data());
        if (comparing) { keptSheet.resize(kBytes), paintDesign(kept, keptSheet.data()), world.shirt(1, keptSheet.data()); }
    }
    // a new design altogether, or only a part of it
    void generate(int what) {
        const std::uint64_t seed = roll();
        const Design n = designOf(seed, shirt.wearer, shirt.region);
        if (what == 0) { const int parts = shirt.parts; shirt = n, shirt.parts = parts; }
        if (what == 1) shirt.chest = n.chest, shirt.sleeve = n.sleeve, shirt.density = n.density;
        if (what == 2) shirt.palette = n.palette, paletteThreads(shirt);
        if (what == 3) shirt.main = n.main, shirt.second = n.second, shirt.edge = n.edge, shirt.small = n.small;
        redraw();
    }
    static std::string shirtPath(const Design& d) { return "facelab/shirt_" + std::to_string(d.seed) + "_" + std::to_string(d.wearer) + std::to_string(d.region); }
    // never over another design: a name that is taken gets a number
    std::string saveShirt() {
        const std::string text = written(shirt), base = shirtPath(shirt);
        std::string path = base + ".vysh";
        SDL_PathInfo info;
        for (int k = 2; SDL_GetPathInfo(path.c_str(), &info) && slurp(path) != text; ++k) path = base + "_" + std::to_string(k) + ".vysh";
        const bool ok = put(path, text);
        say(ok ? "saved " + path : "could not save " + path);
        mc::logMessage("lany: shirt %s %s", ok ? "saved" : "NOT saved", path.c_str());
        return path;
    }
    void takeShirt(const std::string& path, const std::string& text) {
        Design d;
        if (!readDesign(text, d)) { say("no design in " + path); mc::logMessage("lany: no design in %s", path.c_str()); return; }
        shirt = d, redraw(), say("loaded " + path);
        mc::logMessage("lany: shirt loaded %s", path.c_str());
    }
    void exportMaps() {
        repaint();
        const std::string base = shirtPath(shirt);
        put(base + ".vysh", written(shirt));
        int done = 0;
        for (int m = 0; m < kMaps; ++m) {
            const std::vector<std::uint8_t> px = mapOf(sheet.data(), kOrnW, kOrnH - 1, m, 4);
            done += stbi_write_png((base + "_" + kMapName[m] + ".png").c_str(), kOrnW * 4, (kOrnH - 1) * 4, 3, px.data(), kOrnW * 12) != 0;
        }
        say("exported " + std::to_string(done) + " maps to " + base + "_*.png");
        mc::logMessage("lany: %d maps exported to %s", done, base.c_str());
    }
    void compare() {
        comparing = !comparing;
        if (comparing) kept = shirt, say("held as A; now change the other, B"), redraw();
    }
    // a choice stepped through: < name >
    bool stepper(const std::string& label, int& v, int n, const std::string& name, int first = 0) {
        const float x = panelX + 6, yy = y;
        y += row - 1;
        ui.text(label, x, yy);
        const float a = x + panelW * 0.26f, b = panelX + panelW - 6 - 34;
        const int was = v;
        if (button("<", a, yy, 34)) v = first + (v - first + n - 1) % n;
        if (button(">", b, yy, 34)) v = first + (v - first + 1) % n;
        ui.text(name, (a + 34 + b) * 0.5f, yy + 1, {0.92f, 0.93f, 0.95f, 1.0f}, 1);
        return v != was;
    }

    void clothPanel() {
        static const char* const kScreens[] = {"Worn", "Flat pieces", "Sheet (UV)"};
        const int sc = strip(kScreens, 3, 3, clothScreen);
        if (sc >= 0) clothScreen = sc, zoom = 1, pan = {0, 0, 0}, pictureOld = true;
        if (clothScreen == 0) {
            static const char* const kParts[] = {"front", "back", "sleeve", "collar", "cuff"};
            const int g = strip(kParts, 5, 5, garmentView);
            if (g >= 0) garmentView = g, turn = g == 1 ? 3.14159f : g == 2 || g == 4 ? -0.9f : 0.0f, tilt = 0, zoom = 1, pan = {0, 0, 0};
            static const char* const kWays[] = {"shaded", "wireframe", "normals", "UV"};
            static const int kWay[] = {0, 1, 3, 4};
            const int v = strip(kWays, 4, 4, view == 0 ? 0 : view == 1 ? 1 : view == 3 ? 2 : view == 4 ? 3 : -1);
            if (v >= 0) view = kWay[v];
            const char* lights[kLightCount];
            for (int k = 0; k < kLightCount; ++k) lights[k] = kLights[k].name;
            stepper("light", light, kLightCount, lights[light]);
        } else {
            const int m = strip(kMapName, kMaps, 3, map);
            if (m >= 0) map = m, pictureOld = true;
        }
        y += 4;
        static const char* const kWear[] = {"man", "woman", "child"};
        const int w = strip(kWear, 3, 3, shirt.wearer);
        if (w >= 0 && w != shirt.wearer) shirt.wearer = w, redraw();
        static const char* const kNew[] = {"generate", "composition", "colours", "motifs"};
        const int g = strip(kNew, 4, 4, -1);
        if (g >= 0) generate(g);
        bool c = false;
        if (stepper("region", shirt.region, kOrnRegions, kRegionName[shirt.region])) { const int parts = shirt.parts; shirt = designOf(shirt.seed, shirt.wearer, shirt.region), shirt.parts = parts, c = true; }
        if (stepper("colours", shirt.palette, kPalettesCount, paletteName(shirt.palette))) paletteThreads(shirt), c = true;
        static const char* const kDense[] = {"restrained", "everyday", "festive"};
        c |= stepper("density", shirt.density, 3, kDense[shirt.density]);
        c |= stepper("stitch", shirt.stitch, 3, stitchName(shirt.stitch), 1);
        float mm = shirt.cell * 1000.0f;
        if (slider("stitch mm", mm, 1.4f, 2.5f)) shirt.cell = mm * 0.001f, c = true;
        c |= stepper("breast", shirt.chest, 4, chestName(shirt.chest));
        c |= stepper("sleeve", shirt.sleeve, 4, sleeveName(shirt.sleeve));
        c |= stepper("figure", shirt.main, motifCount(0) + motifCount(2), motifName(shirt.main));
        c |= stepper("second", shirt.second, motifCount(0), motifName(shirt.second));
        c |= stepper("border", shirt.edge, motifCount(1) + motifCount(3), edgeName(shirt.edge));
        c |= stepper("small", shirt.small, motifCount(5), "small " + std::to_string(shirt.small + 1));
        {
            static const char* const kOn[] = {"collar", "breast", "sleeve band", "sleeve field", "cuff"};
            const float bw = (panelW - 12) / 5;
            for (int k = 0; k < 5; ++k) if (button(kOn[k], panelX + 6 + bw * static_cast<float>(k), y, bw - 3, (shirt.parts >> k) & 1)) shirt.parts ^= 1 << k, c = true;
            y += row;
        }
        float low = static_cast<float>(shirt.chestDown), band = static_cast<float>(shirt.bandDown);
        if (slider("breast lower, mm", low, 0, 80)) shirt.chestDown = static_cast<int>(std::lround(low)), c = true;
        if (slider("sleeve lower, mm", band, -40, 80)) shirt.bandDown = static_cast<int>(std::lround(band)), c = true;
        {
            static const char* const kThread[] = {"first", "second", "third"};
            static const char* const kHue[] = {"red", "green", "blue"};
            for (int t = 0; t < 3; ++t) {
                float* v[3] = {&shirt.thread[t].x, &shirt.thread[t].y, &shirt.thread[t].z};
                for (int h = 0; h < 3; ++h) c |= slider(std::string(kThread[t]) + " " + kHue[h], *v[h], 0, 0.8f);
            }
        }
        if (c) redraw();
        static const char* const kKeep[] = {"save", "load", "export maps", "compare", "approve", "quit"};
        switch (strip(kKeep, 4, 4, comparing ? 3 : -1)) {
            case 0: saveShirt(); break;
            case 1: ask(false); break;
            case 2: exportMaps(); break;
            case 3: compare(); break;
            default: break;
        }
        if (button("quit", panelX + 6, y, panelW * 0.25f)) running = false;
        y += row;
    }

    void show(int k, const std::vector<std::uint8_t>& px, int w, int h) {
        if (!pictures[k]) glGenTextures(1, &pictures[k]);
        glActiveTexture(GL_TEXTURE0), glBindTexture(GL_TEXTURE_2D, pictures[k]), glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, px.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR), glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        pictureW = w, pictureH = h;
    }
    void clothFrame() {
        repaint();
        const float free = static_cast<float>(ui.w) - panelW;
        if (clothScreen == 0) {
            LabScene s;
            // how much of the world, top to bottom, each view takes in
            const float high = garmentView == 2 ? 0.46f : garmentView == 3 ? 0.30f : garmentView == 4 ? 0.26f : 0.86f;
            const float dist = high * 0.5f / kHalfTan / zoom + 0.12f;
            const mc::Basis b = mc::basisFromYawPitch(0.0f, tilt);
            s.eye = pan + b.z * dist;
            const Lamp& lamp = kLights[light];
            s.light.sun = mc::normalize(lamp.sun), s.light.colour = lamp.colour, s.light.high = lamp.high, s.light.low = lamp.low;
            s.light.mist = 0, s.light.cover = 0, s.light.wind = 0, s.light.rain = 0, s.light.wet = 0, s.light.night = 0, s.light.sunIs = 0, s.light.hour = 12;
            s.backdrop = lamp.wall, s.dress = true, s.time = time;
            s.wire = view == 1, s.view = view >= 3 ? view - 2 : 0;
            const float apart = high * (garmentView < 2 ? 0.38f : 0.30f);
            if (comparing) s.bodies.push_back({kept.wearer, 1, garmentView == 1 ? 0 : garmentView == 4 ? 3 : garmentView == 3 ? 2 : garmentView == 2 ? 1 : 0, {-apart, 0, 0}, turn});
            s.bodies.push_back({shirt.wearer, 0, garmentView == 2 ? 1 : garmentView == 3 ? 2 : garmentView == 4 ? 3 : 0, {comparing ? apart : 0.0f, 0, 0}, turn});
            Looks look;
            look.basis = b, look.head = {0, 0, 0};
            const float t = kHalfTan, a = t * static_cast<float>(ui.w) / static_cast<float>(ui.h), shift = panelW / static_cast<float>(ui.w);
            look.up = t, look.down = -t, look.left = -a + a * shift, look.right = a + a * shift;
            world.lab(s, look, ui.w, ui.h);
        } else {
            glBindFramebuffer(GL_FRAMEBUFFER, 0), glViewport(0, 0, ui.w, ui.h), glClearColor(0.16f, 0.17f, 0.18f, 1.0f), glClear(GL_COLOR_BUFFER_BIT);
            const bool flat = clothScreen == 1;
            if (pictureOld) {
                for (int k = 0; k < (comparing ? 2 : 1); ++k) {
                    const std::vector<std::uint8_t>& from = k == 0 && comparing ? keptSheet : sheet;
                    if (flat) { const auto squares = flatPieces(from.data()); show(k, mapOf(squares.data(), kFlatW, kFlatH, map, 6), kFlatW * 6, kFlatH * 6); }
                    else show(k, mapOf(from.data(), kOrnW, kOrnH - 1, map, 4), kOrnW * 4, (kOrnH - 1) * 4);
                }
                pictureOld = false;
            }
            const int n = comparing ? 2 : 1;
            const float each = free / static_cast<float>(n), fit = std::min((each - 24) / static_cast<float>(pictureW), (static_cast<float>(ui.h) - 3 * row) / static_cast<float>(pictureH)) * zoom;
            for (int k = 0; k < n; ++k) {
                const float w = static_cast<float>(pictureW) * fit, h = static_cast<float>(pictureH) * fit;
                const float x = each * (static_cast<float>(k) + 0.5f) - w * 0.5f - pan.x * 2000.0f * zoom, top = (static_cast<float>(ui.h) - h) * 0.5f + pan.y * 2000.0f * zoom;
                ui.picture(std::floor(x), std::floor(top), w, h, pictures[k]);
                const auto label = [&](const char* what, float u, float v) { ui.text(what, x + w * u, top + h * v, {0.45f, 0.85f, 1.0f, 1.0f}, 1); };
                if (flat) label("collar", 0.5f, 0.085f), label("breast", 0.25f, 0.95f), label("sleeve", 0.74f, 0.73f), label("cuff", 0.74f, 0.90f);
                else {      // where on the sheet each part of the shirt lies
                    static const char* const kPart[] = {"breast", "sleeve band", "sleeve field", "cuff", "collar"};
                    static const int kAt[] = {kChestAt, kBandAt, kFieldAt, kCuffAt, kCollarAt};
                    for (int j = 0; j < 5; ++j) {
                        const float yy = top + h * static_cast<float>(kAt[j]) / static_cast<float>(kOrnH - 1);
                        ui.box(x, yy, w, 1, {0.45f, 0.85f, 1.0f, 0.8f}), ui.text(kPart[j], x + w - 50, yy + 2, {0.45f, 0.85f, 1.0f, 1.0f}, 1);
                    }
                }
            }
        }
        if (comparing) ui.text("A (held)", free * 0.25f, row + 8, {0.95f, 0.85f, 0.45f, 1.0f}, 1), ui.text("B", free * 0.75f, row + 8, {0.95f, 0.85f, 0.45f, 1.0f}, 1);
        {
            std::string bf = "embroidery    seed " + std::to_string(shirt.seed) + "    " + kRegionName[shirt.region] + " (inspired, not a documented pattern)    ";
            bf += troubles.empty() ? "checks passed" : "CHECK: " + troubles[0];
            ui.box(0, 0, free, row + 2, {0.0f, 0.0f, 0.0f, 0.55f}), ui.text(bf, 8, 3, troubles.empty() ? Vec4{0.88f, 0.90f, 0.93f, 1.0f} : Vec4{1.0f, 0.5f, 0.4f, 1.0f});
            if (time - noteAt < 6.0) ui.box(0, static_cast<float>(ui.h) - row - 4, free, row + 4, {0.0f, 0.0f, 0.0f, 0.6f}), ui.text(note, 8, static_cast<float>(ui.h) - row - 2);
        }
        ui.draw();
    }

    // "cloth", "screen 0..2", "part 0..4", "map 0..5", "wear 0..2", "gen 0..3", "d <field> <value>", "compare", "saveshirt", "take <file>", "exportmaps", "roundtrip"
    bool clothCommand(const std::string& k, std::istringstream& in) {
        const auto whole = [&](int lo, int hi) { int v = 0; in >> v; return std::clamp(v, lo, hi); };
        if (k == "cloth") setCloth(true);
        else if (k == "faces") setCloth(false);
        else if (!cloth) return false;
        else if (k == "screen") clothScreen = whole(0, 2), pictureOld = true;
        else if (k == "turn") in >> turn;      // (development: look round it)
        else if (k == "part") { garmentView = whole(0, 4), turn = garmentView == 1 ? 3.14159f : garmentView == 2 || garmentView == 4 ? -0.9f : 0.0f; }
        else if (k == "map") map = whole(0, kMaps - 1), pictureOld = true;
        else if (k == "wear") shirt.wearer = whole(0, 2), redraw();
        else if (k == "gen") generate(whole(0, 3));
        else if (k == "d") {
            std::string key;
            std::string value;
            in >> key;
            std::getline(in, value);
            std::istringstream all_(written(shirt));
            std::string line, text;
            while (std::getline(all_, line)) text += (line.rfind(key + " ", 0) == 0 ? key + value : line) + "\n";
            if (!readDesign(text, shirt)) mc::logMessage("lany: cannot set %s", key.c_str());
            if (key == "palette") paletteThreads(shirt);
            redraw();
        } else if (k == "compare") repaint(), compare();
        else if (k == "saveshirt") saveShirt();
        else if (k == "exportmaps") exportMaps();
        else if (k == "roundtrip") {      // saved, read back and painted again: the same sheet?
            repaint();
            const std::vector<std::uint8_t> before = sheet;
            const std::string path = saveShirt();
            shirt = designOf(roll(), kForMan, 0), redraw(), repaint();
            const bool other = sheet != before;
            takeShirt(path, slurp(path)), repaint();
            mc::logMessage("lany: roundtrip %s (changed in between: %s)", sheet == before ? "identical" : "DIFFERS", other ? "yes" : "no");
        } else return false;
        return true;
    }
