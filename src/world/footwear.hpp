// The women's footwear, after the design atlas: postoly and lychaky bound over foot-cloths, laced and buttoned ankle boots, tooled low shoes,
// red festive and brown everyday high boots. Included inside Maker. A shoe is described about its own foot: x toward the outer side, y up
// from the ground, the toe toward -z (the toe's end near -0.18, the back of the heel near 0.07).
    static constexpr float kFootTurn = 0.13f, kLegZ = 0.001f;      // (the leg's middle, as the foot measures it)
    float shoeWide(float z) const {
        static const float k[][2] = {{-0.184f, 0.000f}, {-0.178f, 0.017f}, {-0.162f, 0.029f}, {-0.135f, 0.039f}, {-0.105f, 0.043f}, {-0.065f, 0.039f}, {-0.025f, 0.031f}, {0.025f, 0.034f}, {0.055f, 0.031f}, {0.070f, 0.019f}, {0.076f, 0.000f}};
        return curve(k, z);
    }
    bool soft() const { return w.shoe == Postoly || w.shoe == Lychaky; }
    bool high() const { return w.shoe == RedBoots || w.shoe == BrownBoots; }
    float shoeTop(float z) const {      // the height of the upper along the foot
        static const float shoe[][2] = {{-0.184f, 0.018f}, {-0.165f, 0.036f}, {-0.130f, 0.045f}, {-0.085f, 0.055f}, {-0.045f, 0.075f}, {-0.010f, 0.088f}, {0.030f, 0.085f}, {0.060f, 0.074f}, {0.076f, 0.045f}};
        static const float skin[][2] = {{-0.184f, 0.018f}, {-0.165f, 0.033f}, {-0.130f, 0.040f}, {-0.085f, 0.045f}, {-0.045f, 0.046f}, {-0.010f, 0.050f}, {0.030f, 0.056f}, {0.060f, 0.056f}, {0.076f, 0.040f}};
        return soft() ? curve(skin, z) : curve(shoe, z);
    }
    float shoeFloor(float z) const { return soft() ? 0.006f : lerp(0.009f, w.shoe == ButtonBoots ? 0.030f : 0.022f, smoothstep(-0.030f, 0.012f, z)); }
    float shoeOpening() const { return w.shoe == Tooled ? 0.074f : high() ? 0.372f : 0.168f; }
    float shaftRadius(float y) const { return y < 0.16f ? lerp(0.049f, 0.048f, saturate((y - 0.09f) / 0.07f)) : lerp(0.048f, 0.061f, saturate((y - 0.16f) / 0.18f)); }
    // a place on the upper: z along the foot, a from the top (0) down to the welt (a quarter turn either way)
    Vec3 onShoe(float z, float a, float lift) const {
        const float wd = shoeWide(z) + lift, fl = shoeFloor(z), t = shoeTop(z) + lift;
        return {wd * std::sin(a), fl + (t - fl) * std::max(std::cos(a), 0.0f), z};
    }
    Vec3 onAnkle(float y, float a, float lift) const {      // round the leg of a boot: a from the front toward the outer side
        const float r = shaftRadius(y) + lift;
        return {r * std::sin(a), y, kLegZ - r * std::cos(a)};
    }
    float shoeShape(Vec3 q) const {
        const float z = q.z, zc = std::clamp(z, -0.183f, 0.075f), wd = std::max(shoeWide(zc), 0.004f), fl = shoeFloor(zc), tall = std::max(shoeTop(zc) - fl, 0.006f);
        const float ex = q.x / wd, ey = std::max(q.y - fl, 0.0f) / tall;
        float upper = std::max({(std::sqrt(ex * ex + ey * ey) - 1.0f) * std::min(wd, tall), fl - 0.001f - q.y, -0.183f - z, z - 0.075f});
        if (!soft()) {
            const float crease = 0.0028f * smoothstep(0.075f, 0.11f, q.y) * smoothstep(0.20f, 0.13f, q.y) * std::sin(q.y * 150.0f + q.z * 40.0f);
            const float r = high() ? shaftRadius(q.y) : 0.048f;
            const float leg = std::max({std::hypot(q.x, z - kLegZ) - r + (high() ? crease : 0.0f), 0.055f - q.y, q.y - shoeOpening()});
            if (w.shoe != Tooled) upper = join(upper, leg, 0.022f);
            upper = std::max(upper, q.y - shoeOpening());
        } else {      // soft hide drawn up in pleats about the foot, open over the instep
            const float rim = smoothstep(0.018f, 0.034f, q.y);
            upper += 0.0022f * rim * std::sin(std::atan2(q.x, z + 0.055f) * 34.0f);
            if (w.shoe == Lychaky) upper -= 0.0016f * std::sin((z + q.x + q.y) * 520.0f) * std::sin((z - q.x - q.y) * 520.0f);
            const float open_ = ell(q - Vec3{0, 0.062f, -0.030f}, Vec3{0.026f, 0.030f, 0.078f});
            upper = std::max(upper, -open_);
        }
        // the sole, a little proud of the upper; under the arch it leaves the ground, and behind it the heel stands as a block
        const float ground = !soft() && z > -0.060f && z < -0.004f ? 0.008f : 0.0005f;
        const float sole = std::max({std::abs(q.x) - shoeWide(zc) - (soft() ? 0.000f : 0.0042f), q.y - fl, ground - q.y, -0.186f - z, z - 0.079f});
        return std::min(upper, sole);
    }
    float womanFoot(Vec3 p) const {
        const float s = p.x < 0.0f ? -1.0f : 1.0f, x0 = p.x * s - f.hipWide, zr = p.z - 0.01f;
        const Vec3 q{x0 * std::cos(kFootTurn) + zr * std::sin(kFootTurn), p.y, zr * std::cos(kFootTurn) - x0 * std::sin(kFootTurn)};
        return shoeShape(q);
    }
    Vec3 fromShoe(float s, Vec3 q) const { return {s * (q.x * std::cos(kFootTurn) - q.z * std::sin(kFootTurn) + f.hipWide), q.y, q.x * std::sin(kFootTurn) + q.z * std::cos(kFootTurn) + 0.01f}; }
    Vec3 shoeColour() const {
        switch (w.shoe) {
            case Postoly: return {0.235f, 0.135f, 0.062f};
            case Lychaky: return {0.360f, 0.262f, 0.112f};
            case LacedBoots: return {0.066f, 0.022f, 0.015f};
            case ButtonBoots: return {0.013f, 0.012f, 0.013f};
            case Tooled: return {0.135f, 0.046f, 0.020f};
            case RedBoots: return {0.235f, 0.015f, 0.010f};
            default: return {0.052f, 0.028f, 0.015f};
        }
    }
    Vec3 shoePaint(Vec3 p) const {
        const float s = p.x < 0.0f ? -1.0f : 1.0f, x0 = p.x * s - f.hipWide, zr = p.z - 0.01f;
        const Vec3 q{x0 * std::cos(kFootTurn) + zr * std::sin(kFootTurn), p.y, zr * std::cos(kFootTurn) - x0 * std::sin(kFootTurn)};
        Vec3 c = shoeColour() * (0.82f + 0.40f * noise(p.x * 40.0f, p.y * 40.0f, p.z * 40.0f));
        if (w.shoe == Lychaky) c = c * ((static_cast<int>(std::floor((q.z + q.x + q.y) / 0.012f) + std::floor((q.z - q.x - q.y) / 0.012f)) & 1) ? 0.66f : 1.12f);
        if (!soft() && q.y < shoeFloor(q.z) + 0.001f) c = Vec3{0.040f, 0.024f, 0.013f} * (q.y < 0.004f ? 0.6f : 1.0f);      // (sole and heel: oiled leather)
        return c;
    }
    // what is laid on the shoe: seams, laces, buttons, a strap, the binding cords, the plates of the heels
    void shoeFittings(Mesh& m, int form) const {
        if (form > 1) return;
        const std::size_t from = m.v.size();
        const Vec3 base = shoeColour(), thread = base * 1.9f + Vec3{0.02f, 0.016f, 0.010f}, cord{0.30f, 0.215f, 0.105f}, linen{0.46f, 0.41f, 0.31f};
        for (const float s : {-1.0f, 1.0f}) {
            const auto run = [&](Vec3 colour, int stuff, const std::vector<Vec3>& way, float r) {
                std::vector<Vec3> at; for (const Vec3& q : way) at.push_back(fromShoe(s, q));
                m.of(Dress, colour), m.layer = stuff, m.tube(at, std::vector<float>(at.size(), r), form ? 4 : 6), m.layer = 0;
            };
            const auto round = [&](float y, float rad, float r, Vec3 colour, int stuff) {      // a ring about the leg
                std::vector<Vec3> way; for (int k = 0; k <= 20; ++k) { const float a = 6.2831853f * static_cast<float>(k) / 20.0f; way.push_back({rad * std::sin(a), y, kLegZ - rad * std::cos(a)}); }
                run(colour, stuff, way, r);
            };
            std::vector<Vec3> welt;
            if (!soft()) {
                for (int k = 0; k <= 22; ++k) { const float z = lerp(-0.180f, 0.072f, static_cast<float>(k) / 22.0f); welt.push_back({shoeWide(z) + 0.0030f, shoeFloor(z), z}); }
                for (int k = 22; k >= 0; --k) { const float z = lerp(-0.180f, 0.072f, static_cast<float>(k) / 22.0f); welt.push_back({-shoeWide(z) - 0.0030f, shoeFloor(z), z}); }
                run(base * 0.55f, SLeather, welt, 0.0017f);
            }
            if (w.shoe == LacedBoots || w.shoe == Tooled || w.shoe == ButtonBoots) {      // the toe cap's seam
                std::vector<Vec3> seam; for (int k = 0; k <= 10; ++k) { const float a = lerp(-1.45f, 1.45f, static_cast<float>(k) / 10.0f); seam.push_back(onShoe(-0.135f + 0.018f * std::cos(a), a, 0.0004f)); }
                run(thread, SLeather, seam, 0.0011f);
            }
            if (w.shoe == LacedBoots) {
                const auto front = [&](int k, float side) {      // up the instep and then up the shin
                    if (k < 4) return onShoe(-0.082f + 0.020f * static_cast<float>(k), side * 0.40f, 0.0014f);
                    return onAnkle(0.098f + 0.017f * static_cast<float>(k - 4), side * 0.30f, 0.0016f);
                };
                for (int k = 0; k < 8; ++k) {
                    run(cord * 0.45f, SLeather, {front(k, -1.0f), front(k + 1, 1.0f)}, 0.0017f), run(cord * 0.45f, SLeather, {front(k, 1.0f), front(k + 1, -1.0f)}, 0.0017f);
                    for (const float side : {-1.0f, 1.0f}) { m.of(Metal, kBrass); bead(m, fromShoe(s, front(k, side)), {0.0030f, 0.0030f, 0.0030f}); }
                }
                for (const float side : {-1.0f, 1.0f}) run(cord * 0.45f, SLeather, {front(8, side), onAnkle(0.150f, side * 0.62f, 0.006f), onAnkle(0.118f, side * 0.72f, 0.005f)}, 0.0016f);
                round(shoeOpening(), 0.049f, 0.0030f, base * 0.8f, SLeather);
            }
            if (w.shoe == ButtonBoots) {
                std::vector<Vec3> placket;
                for (int k = 0; k <= 24; ++k) { const float y = lerp(0.072f, 0.160f, static_cast<float>(k) / 24.0f); placket.push_back(onAnkle(y, 0.62f + 0.09f * std::abs(std::sin(static_cast<float>(k) * 0.7854f)), 0.0012f)); }
                run(thread, SLeather, placket, 0.0012f);
                for (int k = 0; k < 7; ++k) { m.of(Dress, {0.030f, 0.028f, 0.028f}), m.layer = SLeather; bead(m, fromShoe(s, onAnkle(0.078f + 0.0135f * static_cast<float>(k), 0.82f, 0.0030f)), {0.0050f, 0.0050f, 0.0050f}); m.layer = 0; }
                round(shoeOpening(), 0.049f, 0.0026f, base, SLeather);
            }
            if (w.shoe == Tooled) {
                std::vector<Vec3> strap; for (int k = 0; k <= 10; ++k) strap.push_back(onShoe(-0.050f, lerp(-1.35f, 1.35f, static_cast<float>(k) / 10.0f), 0.0020f));
                run(base * 0.7f, SLeather, strap, 0.0040f);
                m.of(Metal, kBrass); bead(m, fromShoe(s, onShoe(-0.050f, 0.62f, 0.0058f)), {0.0062f, 0.0050f, 0.0062f});
                for (int k = 0; k < 9; ++k) { m.of(Dress, thread), m.layer = SLeather; bead(m, fromShoe(s, onShoe(-0.150f, lerp(-0.9f, 0.9f, static_cast<float>(k) / 8.0f), 0.0006f)), {0.0022f, 0.0022f, 0.0022f}); m.layer = 0; }
                std::vector<Vec3> mouth; for (int k = 0; k <= 20; ++k) { const float a = 6.2831853f * static_cast<float>(k) / 20.0f; mouth.push_back({0.045f * std::sin(a), 0.074f, kLegZ - 0.048f * std::cos(a)}); }
                run(base * 0.75f, SLeather, mouth, 0.0028f);
            }
            if (high()) {
                round(shoeOpening(), shaftRadius(0.37f), 0.0036f, base * 0.72f, SLeather);
                for (const float a : {-1.5707963f, 1.5707963f, 3.1415927f}) { std::vector<Vec3> seam; for (int k = 0; k <= 12; ++k) seam.push_back(onAnkle(lerp(0.085f, 0.365f, static_cast<float>(k) / 12.0f), a, 0.0006f)); run(w.shoe == RedBoots ? base * 0.55f : thread, SLeather, seam, 0.0012f); }
                if (w.shoe == RedBoots) {
                    std::vector<Vec3> flourish; for (int k = 0; k <= 16; ++k) { const float u = lerp(-1.0f, 1.0f, static_cast<float>(k) / 16.0f); flourish.push_back(onAnkle(0.335f - 0.030f * (1.0f - u * u) + 0.006f * std::sin(u * 9.4f), u * 1.1f, 0.0008f)); }
                    run({0.42f, 0.30f, 0.14f}, SLeather, flourish, 0.0012f);
                    std::vector<Vec3> plate; for (int k = 0; k <= 10; ++k) { const float a = lerp(-1.6f, 1.6f, static_cast<float>(k) / 10.0f); plate.push_back({0.031f * std::sin(a), 0.0035f, 0.050f + 0.028f * std::cos(a)}); }
                    m.of(Metal, kBrass); { std::vector<Vec3> at; for (const Vec3& q : plate) at.push_back(fromShoe(s, q)); m.tube(at, std::vector<float>(at.size(), 0.0034f), 6); }
                }
            }
            if (soft()) {
                std::vector<Vec3> draw; for (int k = 0; k <= 24; ++k) { const float a = 6.2831853f * static_cast<float>(k) / 24.0f, z = -0.030f - 0.076f * std::cos(a); draw.push_back(onShoe(z, std::copysign(std::min(std::abs(std::sin(a)) * 24.0f / std::max(shoeWide(z) * 1000.0f, 1.0f), 1.35f), std::sin(a)), 0.0030f)); }
                run(w.shoe == Lychaky ? cord : base * 0.6f, SLeather, draw, 0.0024f);
                for (int k = 0; k < 4; ++k) {      // laced across the instep
                    const float z = -0.098f + 0.026f * static_cast<float>(k);
                    run(cord, SLeather, {onShoe(z, -0.85f, 0.004f), {0.0f, 0.064f + 0.006f * static_cast<float>(k), z - 0.010f}, onShoe(z + 0.024f, 0.85f, 0.004f)}, 0.0018f);
                    run(cord, SLeather, {onShoe(z, 0.85f, 0.004f), {0.0f, 0.066f + 0.006f * static_cast<float>(k), z - 0.010f}, onShoe(z + 0.024f, -0.85f, 0.004f)}, 0.0018f);
                }
                {      // the foot-cloth: a close sleeve, and the edges of its turns running slantwise round it
                    std::vector<Vec3> leg; std::vector<float> wide;
                    for (int k = 0; k <= 10; ++k) { const float u = static_cast<float>(k) / 10.0f; leg.push_back(fromShoe(s, {0.0f, 0.062f + 0.180f * u, kLegZ})); wide.push_back(0.0452f + 0.0085f * u + 0.0006f * static_cast<float>(k & 1)); }
                    m.of(Dress, linen), m.layer = SLinen, m.tube(leg, wide, form ? 10 : 18, false), m.layer = 0;
                }
                for (int k = 0; k < 7; ++k) {
                    const float y = 0.078f + 0.024f * static_cast<float>(k), tilt = (k & 1) ? 0.008f : -0.006f;
                    std::vector<Vec3> edge_; for (int j = 0; j <= 18; ++j) { const float a = 6.2831853f * static_cast<float>(j) / 18.0f; const float r = 0.0455f + 0.0085f * (y - 0.062f) / 0.180f; edge_.push_back({r * std::sin(a), y + tilt * std::sin(a), kLegZ - r * std::cos(a)}); }
                    run(linen * 0.86f, SLinen, edge_, 0.0017f);
                }
                for (const float way : {-1.0f, 1.0f}) {      // and the cords that bind it, crossing
                    std::vector<Vec3> spiral; for (int j = 0; j <= 56; ++j) { const float u = static_cast<float>(j) / 56.0f, a = way * u * 6.2831853f * 2.6f + (way > 0 ? 0.0f : 3.1415927f); const float r = 0.0475f + 0.0090f * u; spiral.push_back({r * std::sin(a), 0.066f + 0.170f * u, kLegZ - r * std::cos(a)}); }
                    run(cord, SLeather, spiral, 0.0022f);
                }
            }
        }
        hang(m, from);
    }
