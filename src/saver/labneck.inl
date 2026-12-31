// The neck laboratory: part of the laboratory's one screen (included inside struct Lab, lab.cpp). The village's own figures and head, so that what is
// set here is what the game would draw. docs/NECK.md.

    bool necking = false;
    NeckProfile neck = neckOf(7, 30.0f, 0.0f, 0.0f);
    int neckCompare = 0, neckView = 0;      // compare: one, ages, anatomy
    float headTurn = 0.0f, headNod = 0.0f;  // the head on its neck, radians
    bool neckDressed = false;               // bare: the whole neck to the top of the shoulders; dressed: as the village sees it

    void setNeck(bool on) {
        if (on == necking) return;
        necking = on, turn = neckTurn(), tilt = 0, zoom = 1, pan = {0, 0, 0}, view = 0, scroll = 0;
    }
    float neckTurn() const { static const float kBy[7] = {0.0f, 1.5708f, 0.75f, 3.14159f, 0.0f, -0.80f, 0.0f}; return kBy[neckView]; }

    struct NeckSubject { std::string name; NeckProfile neck; };
    std::vector<NeckSubject> neckSubjects() const {
        std::vector<NeckSubject> out;
        if (neckCompare == 0) out.push_back({"", neck});
        if (neckCompare == 1) {
            static const float kAge[6] = {4, 8, 14, 22, 48, 78};
            static const char* const kName[6] = {"child 4", "child 8", "adolescent 14", "young 22", "middle 48", "elderly 78"};
            for (int k = 0; k < 6; ++k) out.push_back({kName[k], neckOf(neck.seed, kAge[k], neck.woman, neck.build)});
        }
        if (neckCompare == 2) {
            static const char* const kName[6] = {"man", "woman", "athletic man", "athletic woman", "slim man", "slim woman"};
            for (int k = 0; k < 6; ++k) {
                NeckProfile n = neckOf(neck.seed, 30.0f, static_cast<float>(k % 2), k < 4 ? 0.0f : -0.8f);
                if (k == 2 || k == 3) n.muscle = 0.95f, n.scm = 0.8f, n.trapezius = 0.8f, n.around = 0.4f, n.soft = -0.3f;
                if (k > 3) n.soft = -0.8f, n.width = -0.5f;
                out.push_back({kName[k], n});
            }
        }
        return out;
    }
    static std::string neckPath(const NeckProfile& n) { return "facelab/neck_" + std::to_string(n.seed); }
    std::string saveNeck() {      // never over another one
        const std::string text = written(neck), base = neckPath(neck);
        std::string path = base + ".neck";
        SDL_PathInfo info;
        for (int k = 2; SDL_GetPathInfo(path.c_str(), &info) && slurp(path) != text; ++k) path = base + "_" + std::to_string(k) + ".neck";
        const bool ok = put(path, text);
        say(ok ? "saved " + path : "could not save " + path);
        mc::logMessage("lany: neck %s %s", ok ? "saved" : "NOT saved", path.c_str());
        return path;
    }
    void takeNeck(const std::string& path, const std::string& text) {
        NeckProfile n;
        if (!readNeck(text, n)) { say("no neck in " + path); return; }
        neck = n, say("loaded " + path);
        mc::logMessage("lany: neck loaded %s", path.c_str());
    }

    void neckPanel() {
        static const char* const kViews[] = {"front", "side", "3/4", "rear", "close", "hand", "body"};
        const int v = strip(kViews, 7, 7, neckView);
        if (v >= 0) neckView = v, turn = neckTurn(), tilt = 0, zoom = 1, pan = {0, 0, 0};
        static const char* const kCompare[] = {"one", "ages", "anatomy"};
        const int c = strip(kCompare, 3, 3, neckCompare);
        if (c >= 0) neckCompare = c, zoom = 1, pan = {0, 0, 0};
        static const char* const kWorn[] = {"bare", "dressed"};
        const int d = strip(kWorn, 2, 2, neckDressed ? 1 : 0);
        if (d >= 0) neckDressed = d == 1;
        static const char* const kWays[] = {"shaded", "wireframe", "normals", "UV"};
        static const int kWay[] = {0, 1, 3, 4};
        const int w = strip(kWays, 4, 4, view == 0 ? 0 : view == 1 ? 1 : view == 3 ? 2 : view == 4 ? 3 : -1);
        if (w >= 0) view = kWay[w];
        const char* lights[kLightCount];
        for (int k = 0; k < kLightCount; ++k) lights[k] = kLights[k].name;
        stepper("light", light, kLightCount, lights[light]);
        static const char* const kNew[] = {"randomise", "from its number", "save", "load"};
        switch (strip(kNew, 4, 4, -1)) {
            case 0: neck = neckOf(roll(), neck.years, neck.woman, neck.build); break;
            case 1: neck = neckOf(neck.seed, neck.years, neck.woman, neck.build); break;
            case 2: saveNeck(); break;
            case 3: ask(false); break;
            default: break;
        }
        slider("turn the head", headTurn, -1.2f, 1.2f), slider("nod the head", headNod, -0.8f, 0.6f);
        ui.text("neck " + std::to_string(neck.seed), panelX + 6, y);
        y += row;
        for (const NeckKnob& k : kNeckKnob) slider(k.name, neck.*k.at, k.low, k.high);
        if (button("quit", panelX + 6, y, panelW * 0.25f)) running = false;
        y += row;
    }

    void neckFrame() {
        const float free = static_cast<float>(ui.w) - panelW;
        const std::vector<NeckSubject> who = neckSubjects();
        const int n = static_cast<int>(who.size());
        const float apart = neckDressed ? 0.42f : 0.40f, high = n > 1 ? std::max(0.5f, apart * static_cast<float>(n) * static_cast<float>(ui.h) / free) : neckView == 4 ? 0.30f : neckDressed ? 0.52f : 0.56f;
        const bool worn = neckDressed || neckView > 4;     // the hand and the whole body are seen dressed
        LabScene s;
        const float tall = neckView == 6 ? 2.0f : neckView == 5 ? 0.36f : high;
        const float dist = (n > 1 ? high : tall) * 0.5f / kHalfTan / zoom + 0.12f;
        const mc::Basis b = mc::basisFromYawPitch(0.0f, tilt);
        s.eye = pan + b.z * dist;
        const Lamp& lamp = kLights[light];
        s.light.sun = mc::normalize(lamp.sun), s.light.colour = lamp.colour, s.light.high = lamp.high, s.light.low = lamp.low;
        s.light.mist = 0, s.light.cover = 0, s.light.wind = 0, s.light.rain = 0, s.light.wet = 0, s.light.night = 0, s.light.sunIs = 0, s.light.hour = 12;
        s.backdrop = lamp.wall, s.dress = worn, s.time = time;
        s.wire = view == 1, s.view = view >= 3 ? view - 2 : 0;
        for (int k = 0; k < n; ++k) {
            const NeckProfile& p = who[static_cast<std::size_t>(k)].neck;
            const bool child = p.years < 15.0f, she = p.woman > 0.5f;
            LabBody q;
            const float childish = 1.0f - mc::smoothstep(8.0f, 19.0f, p.years);
            const Face face = faceOfSeed(p.seed % 100000, she, std::clamp((p.years - 18.0f) / 62.0f, 0.0f, 1.0f), childish);
            if (!worn) {
                LabHead h;
                h.face = face, h.turn = turn, h.at = {apart * (static_cast<float>(k) - 0.5f * static_cast<float>(n - 1)), 0.035f, 0}, h.own = true, h.neck = p, h.headTurn = headTurn, h.headNod = headNod;
                s.heads.push_back(h);
                continue;
            }
            q.wearer = child ? 2 : she ? 1 : 0, q.look = neckView == 5 ? 6 : neckView == 6 ? 5 : 4, q.turn = turn, q.at = {apart * (static_cast<float>(k) - 0.5f * static_cast<float>(n - 1)), 0, 0};
            q.face = face;
            q.neck = p, q.own = true, q.headTurn = headTurn, q.headNod = headNod;
            s.bodies.push_back(q);
        }
        Looks look;
        look.basis = b, look.head = {0, 0, 0};
        const float t = kHalfTan, a = t * static_cast<float>(ui.w) / static_cast<float>(ui.h), shift = panelW / static_cast<float>(ui.w);
        look.up = t, look.down = -t, look.left = -a + a * shift, look.right = a + a * shift;
        world.lab(s, look, ui.w, ui.h);
        for (int k = 0; k < n && n > 1; ++k) ui.text(who[static_cast<std::size_t>(k)].name, free * 0.5f + apart * (static_cast<float>(k) - 0.5f * static_cast<float>(n - 1)) * static_cast<float>(ui.h) / high, static_cast<float>(ui.h) * 0.16f, {0.95f, 0.85f, 0.45f, 1.0f}, 1);
        ui.box(0, 0, free, row + 2, {0.0f, 0.0f, 0.0f, 0.55f});
        ui.text("neck    seed " + std::to_string(neck.seed) + "    drop " + std::to_string(static_cast<int>(std::lround(neckDrop(neck) * 1000.0f))) + " mm    creases " + std::to_string(static_cast<int>(std::lround(neck.wrinkle * 100.0f))) + "%", 8, 3);
        if (time - noteAt < 6.0) ui.box(0, static_cast<float>(ui.h) - row - 4, free, row + 4, {0.0f, 0.0f, 0.0f, 0.6f}), ui.text(note, 8, static_cast<float>(ui.h) - row - 2);
        ui.draw();
    }

    // "neck", "nworn 0..1", "ncompare 0..2", "nview 0..6", "npose <turn> <nod>", "nset <value> <knob's name>", "nseed <n>", "nsave", "nroundtrip"
    bool neckCommand(const std::string& k, std::istringstream& in) {
        const auto whole = [&](int lo, int hi) { int v = 0; in >> v; return std::clamp(v, lo, hi); };
        if (k == "neck") setCloth(false), setNeck(true);
        else if (k == "faces" || k == "cloth") { setNeck(false); return false; }
        else if (!necking) return false;
        else if (k == "nworn") neckDressed = whole(0, 1) == 1;
        else if (k == "ncompare") neckCompare = whole(0, 2);
        else if (k == "npose") in >> headTurn >> headNod;
        else if (k == "nview") neckView = whole(0, 6), turn = neckTurn();
        else if (k == "nseed") { std::uint64_t seed = 1; in >> seed; neck = neckOf(seed, neck.years, neck.woman, neck.build); }
        else if (k == "nset") {
            float v = 0;
            std::string name;
            in >> v;
            std::getline(in >> std::ws, name);
            bool found = false;
            for (const NeckKnob& knob : kNeckKnob) if (name == knob.name) neck.*knob.at = std::clamp(v, knob.low, knob.high), found = true;
            if (!found) mc::logMessage("lany: no neck measure %s", name.c_str());
            else if (name == "age, years" || name == "womanliness" || name == "body build") neck = neckOf(neck.seed, neck.years, neck.woman, neck.build);
        } else if (k == "nsave") saveNeck();
        else if (k == "nroundtrip") {      // saved, something else, read back: the same record and the same shapes?
            const NeckProfile before = neck;
            const std::string path = saveNeck();
            neck = neckOf(roll(), 70.0f, 1.0f, 0.5f);
            const bool other = neckShapes(neck) != neckShapes(before);
            takeNeck(path, slurp(path));
            float off = 0.0f;
            const auto a = neckShapes(neck), bb = neckShapes(before);
            for (std::size_t j = 0; j < a.size(); ++j) off = std::max(off, std::abs(a[j] - bb[j]));
            mc::logMessage("lany: neck roundtrip %s, worst shape off %.5f (changed in between: %s)", off < 0.001f ? "same" : "DIFFERS", static_cast<double>(off), other ? "yes" : "no");
        } else return false;
        return true;
    }
