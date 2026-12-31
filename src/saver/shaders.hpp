// What Novy Lany looks like (GLSL 3.30). Everything is measured from the camera: a float has no centimetres left far from the middle of the world; what is painted
// on things by their place in the world goes by uOrg, the camera's place within a square of 4096 metres, and every scale of it fits that square a whole number of times.
#pragma once

namespace lany::glsl {

inline constexpr const char* kCommon = R"(
uniform mat4 uProj;             // from the camera's place, turned as the world is, to the picture
uniform vec3 uHead, uOrg;       // the eye's few metres from the camera; the camera in its square (y as it is)
uniform vec3 uSun, uSunColour, uHigh, uLow;
uniform float uTime, uNight, uMist, uWet, uCover;
uniform sampler3D uNoise;
uniform vec2 uDrift;            // where the clouds are
#define W(f) (floor((f) * 4096.0 + 0.5) / 4096.0)
float n3(vec3 p) { return texture(uNoise, p / 64.0).r; }
float n3l(vec3 p) { return textureLod(uNoise, p / 64.0, 0.0).r; }
float n2(vec2 p) { return n3(vec3(p, 0.37)); }
float hash1(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
vec3 skyAt(vec3 d) {
    float h = max(d.y, 0.0), s = max(dot(d, uSun), 0.0);
    vec3 c = mix(uLow, uHigh, 1.0 - exp(-h * 3.4));
    float veil = smoothstep(0.45, 0.80, n3l(vec3(d.xz / (h + 0.22) * 2.2 + uDrift * 9.0, 9.0)) * 0.6 + n3l(vec3(d.xz / (h + 0.22) * vec2(5.0, 9.0), 21.0)) * 0.4) * smoothstep(0.05, 0.35, h);
    c = mix(c, uLow * 0.55 + uSunColour * 0.10 + uHigh * 0.3, 0.45 * veil);
    return c + uSunColour * (pow(s, 5.0) * 0.050 + pow(s, 40.0) * 0.10 + pow(s, 400.0) * 0.25) * (1.0 - 0.75 * uCover);
}
uniform sampler2D uSkyA, uSkyB;
uniform float uSkyMix;
vec4 cloudsAt(vec3 d) {
    float e = asin(clamp(d.y, 0.0, 1.0)) / 1.5707963;
    vec2 q = vec2(atan(d.z, d.x) / 6.2831853, clamp(pow(e, 0.6666), 0.001, 0.998));
    return mix(textureLod(uSkyA, q, 0.0), textureLod(uSkyB, q, 0.0), uSkyMix);
}
vec3 overSky(vec3 d) { vec4 m = cloudsAt(d); return skyAt(d) * m.a + m.rgb; }
// What things are made of: a square of it, its relief as a slope across it, how rough, how worn.
uniform sampler2DArray uStuff, uRelief;
// The air between: thin haze over all, and a mist that lies low, over the sea above all.
vec3 fogged(vec3 c, vec3 p) {
    vec3 v = p - uHead;
    float l = length(v), y0 = uOrg.y + uHead.y, y1 = y0 + v.y;
    vec3 d = v / max(l, 1e-3);
    float dy = v.y, a0 = exp(-max(y0, 0.0) / 420.0), a1 = exp(-max(y1, 0.0) / 420.0), low = abs(dy) < 4.0 ? 0.5 * (a0 + a1) : 420.0 * abs(a0 - a1) / abs(dy);
    float m0 = exp(-max(y0, 0.0) / 60.0), m1 = exp(-max(y1, 0.0) / 60.0), mist = abs(dy) < 4.0 ? 0.5 * (m0 + m1) : 60.0 * abs(m0 - m1) / abs(dy);
    float t = l * (0.000022 + 0.000068 * low + (0.00004 + 0.0011 * uMist) * mist);
    float a = 1.0 - exp(-t), s = max(dot(d, uSun), 0.0);
    vec3 air = mix(uLow, uHigh, 0.10 + 0.30 * clamp(d.y * 4.0, 0.0, 1.0)) * 0.97 + uSunColour * (pow(s, 5.0) * 0.050 + pow(s, 40.0) * 0.05) * (1.0 - 0.75 * uCover);
    return mix(c, air, a);
}
uniform sampler2DArrayShadow uShadow;
uniform mat4 uFromSun[3];
uniform vec4 uTexel;            // metres a take of each look is wide
uniform vec3 uReach;            // how far each look goes
float cloudShade(vec3 p) {
    vec2 q = (p.xz + uOrg.xz) * W(0.0016) - uSun.xz * 0.5 + uDrift * 40.0;
    float c = n3l(vec3(q, 4.5)) * 0.65 + n3l(vec3(q * 3.0, 11.5)) * 0.35;
    return mix(1.0, 0.30, smoothstep(0.62 - 0.35 * uCover, 0.80 - 0.30 * uCover, c));
}
float sunAt(vec3 p, vec3 n) {
    float l = length(p), light = 0.0, left_ = 1.0;
    for (int k = 0; k < 3; ++k) {
        float here = 1.0 - smoothstep(uReach[k] * 0.80, uReach[k], l);
        if (here <= 0.0) continue;
        vec3 s = (uFromSun[k] * vec4(p + n * uTexel[k] * 1.6, 1.0)).xyz * 0.5 + 0.5;
        s.z -= 0.00025;
        float r = 0.0, o = 0.75 / float(textureSize(uShadow, 0).x);
        r += texture(uShadow, vec4(s.xy + vec2(-o, -o), float(k), s.z)) + texture(uShadow, vec4(s.xy + vec2(o, -o), float(k), s.z));
        r += texture(uShadow, vec4(s.xy + vec2(-o, o), float(k), s.z)) + texture(uShadow, vec4(s.xy + vec2(o, o), float(k), s.z));
        light += left_ * here * r * 0.25, left_ *= 1.0 - here;
        if (left_ < 0.01) break;
    }
    return (light + left_) * cloudShade(p);
}
uniform vec4 uLamp[24];         // where, and how strong
uniform int uLamps;
vec3 lampsAt(vec3 p, vec3 n) {
    vec3 c = vec3(0.0);
    for (int k = 0; k < uLamps; ++k) {
        vec3 v = uLamp[k].xyz - p;
        float d2 = dot(v, v);
        if (d2 > 400.0) continue;
        float edge = 1.0 - d2 / 400.0;
        c += vec3(1.0, 0.50, 0.17) * (uLamp[k].w * edge * edge * (0.25 + 0.75 * max(dot(n, v) / sqrt(d2 + 0.01), 0.0)) / (1.2 + d2));
    }
    return c;
}
vec3 skyLight(vec3 n, float open_) {
    vec3 up = mix(uLow, uHigh, 0.45) * 0.95, side = uLow * vec3(0.72, 0.66, 0.58), below = (uLow * 0.30 + uSunColour * max(uSun.y, 0.0) * 0.10) * vec3(0.62, 0.55, 0.38);
    return (n.y > 0.0 ? mix(side, up, n.y) : mix(side, below, -n.y)) * open_ * 0.78;
}
vec3 film(vec3 c) { c = max(c, 0.0) * 1.12; c = c * (2.51 * c + 0.03) / (c * (2.43 * c + 0.59) + 0.14); return pow(clamp(c, 0.0, 1.0), vec3(1.0 / 2.2)); }
vec3 unfilm(vec3 e) {
    vec3 y = min(pow(e, vec3(2.2)), 0.985), a = 2.51 - 2.43 * y, b = 0.03 - 0.59 * y;
    return (-b + sqrt(max(b * b + 0.56 * y * a, 0.0))) / (2.0 * a) / 1.12;
}
float dith(vec2 p) { return fract(52.9829189 * fract(dot(floor(p), vec2(0.06711056, 0.00583715)))); }
)";

// ---- things ----
inline constexpr const char* kThingVert = R"(
layout(location = 0) in vec3 aAt;
layout(location = 1) in vec4 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec4 aTint;
layout(location = 4) in uvec4 aWhat;     // what of, how it sways, which picture, whose colour
layout(location = 5) in vec4 iRow0;
layout(location = 6) in vec4 iRow1;
layout(location = 7) in vec4 iRow2;
layout(location = 8) in vec4 iDye;
layout(location = 9) in vec3 iMore;      // how much of it is there, how its lamps burn, whose bones
layout(location = 10) in uvec4 aBone;
layout(location = 11) in vec4 aMuch;
layout(location = 12) in uvec2 aCorner;
uniform samplerBuffer uMorph;
flat out vec4 vPerson[5];    // of a head: skin and roughness, hair and brows, iris and shaving, lips age freckles blush, eyes and detail
uniform samplerBuffer uBones;
invariant gl_Position;          // (the look at how deep and the look itself must fall on the very same points)
uniform float uWind;
out vec3 vAt, vNormal;
out vec4 vTint;
out vec2 vUv;
out vec3 vOwn;
flat out ivec2 vWhat;
flat out vec3 vMore;
flat out float vSeed;
flat out float vThin;
flat out vec2 vNeck;             // the neck's creases and grain
flat out int vOrn;               // which shirt's embroidery (one more than its number; 0: none)
flat out mat3 vTurn;             // the thing's own ways in the world
out vec3 vOwnN;
// The shared head and what hangs on it: every corner goes its own way for each of the shapes this one has, as far as this one has it (world/head.hpp).
// The rows after a person's bones: 0..3 the colours of its clothes, 4..8 its own colours and measures, 9..24 its shape, 25..37 the unevenness of its sides, 38..46 what passes over it and where it looks.
out float vMoved;      // (how far the shapes have taken this corner: the laboratory colours by it)
void morph(int rows, int corner, float side, inout vec3 d, inout vec3 dn) {
    int n = textureSize(uMorph) / 218;      // (64 shapes of who one is, 33 of expression and 12 of the neck, two texels each; render.cpp holds the numbers to this)
    for (int i = 0; i < 16; ++i) {
        vec4 w = texelFetch(uBones, rows + 9 + i);
        if (i < 13) w += texelFetch(uBones, rows + 25 + i) * side;
        for (int j = 0; j < 4; ++j) if (w[j] != 0.0) { int o = ((i * 4 + j) * n + corner) * 2; d += (texelFetch(uMorph, o).xyz - 0.5) * (0.25 * w[j]); dn += (texelFetch(uMorph, o + 1).xyz - 0.5) * (4.0 * w[j]); }
    }
    for (int i = 0; i < 9; ++i) {
        vec4 w = texelFetch(uBones, rows + 38 + i);
        for (int j = 0; j < 4; ++j) if (i * 4 + j < 33 && w[j] != 0.0) { int o = ((64 + i * 4 + j) * n + corner) * 2; d += (texelFetch(uMorph, o).xyz - 0.5) * (0.25 * w[j]); dn += (texelFetch(uMorph, o + 1).xyz - 0.5) * (4.0 * w[j]); }
    }
    for (int i = 0; i < 3; ++i) {      // the neck's
        vec4 w = texelFetch(uBones, rows + 48 + i);
        for (int j = 0; j < 4; ++j) if (w[j] != 0.0) { int o = ((97 + i * 4 + j) * n + corner) * 2; d += (texelFetch(uMorph, o).xyz - 0.5) * (0.25 * w[j]); dn += (texelFetch(uMorph, o + 1).xyz - 0.5) * (4.0 * w[j]); }
    }
}
void main() {
    vec4 p = vec4(aAt, 1.0);
    vec3 own = aNormal.xyz, tone = vec3(1.0);
    vMoved = 0.0;
    if (iMore.z > 0.5) {
        int from = (int(iMore.z + 0.5) - 1) * 99;
        float show = aWhat.x == 13u ? 7.0 : aWhat.x == 16u ? 8.0 : aWhat.x == 24u ? (aWhat.z == 5u || aWhat.z == 6u || aWhat.z == 9u || aWhat.z == 12u ? 10.0 : aWhat.z == 7u ? 0.0 : 9.0) : 0.0;
        if (show > 0.0) tone = texelFetch(uBones, from + 48 + int(show) - 7).rgb;
        if (aCorner.x > 0u) {
            int rows = from + 48;
            vec3 d = vec3(0.0), dn = vec3(0.0);
            float side = clamp((aAt.x + 0.008) / 0.016, 0.0, 1.0) * 2.0 - 1.0;
            morph(rows, int(aCorner.x) - 1, side, d, dn);
            vMoved = length(d);
            vec4 more = texelFetch(uBones, rows + 8);
            if (aWhat.x == 26u && aWhat.z == 5u) {      // a ball of an eye: about its own middle, turned to where it looks
                vec4 gaze = texelFetch(uBones, rows + 46);
                vec3 centre = vec3(aAt.x < 0.0 ? -0.0308 : 0.0308, 1.6175, -0.0772), e = aAt - centre;      // (the ball and its clear front, about the middle of the ball)
                float turn_ = gaze.z + (aAt.x < 0.0 ? -0.016 : 0.016);      // (the two look at one thing a couple of metres off, not side by side)
                e = vec3(e.x * cos(turn_) + e.z * sin(turn_), e.y, -e.x * sin(turn_) + e.z * cos(turn_));
                e = vec3(e.x, e.y * cos(gaze.w) - e.z * sin(gaze.w), e.y * sin(gaze.w) + e.z * cos(gaze.w));
                p.xyz = centre + e * more.w + d;
                own = vec3(own.x * cos(turn_) + own.z * sin(turn_), own.y, -own.x * sin(turn_) + own.z * cos(turn_));
                own = normalize(vec3(own.x, own.y * cos(gaze.w) - own.z * sin(gaze.w), own.y * sin(gaze.w) + own.z * cos(gaze.w)));
            } else {
                p.xyz += d;
                if (aWhat.x == 26u) own = normalize(own + dn);
            }
            if (aWhat.x == 26u && aWhat.z != 5u && texelFetch(uBones, rows + 47).w > 0.1) {
                // The head comes with the slope of its own shoulders, which a shirt covers: below the collar it is kept within the shirt's neck. The
                // further out a corner lay, the further out it stays (by a tenth), so the surface cannot fold over itself.
                vec3 h = p.xyz - vec3(0.0, 1.608, -0.012);
                float fit = texelFetch(uBones, rows + 47).w, back = smoothstep(0.02, 0.055, h.z);
                float up = 0.014 * back + 0.11 * (1.0 - fit) * smoothstep(-0.055, -0.015, h.z), under = smoothstep(-0.118 + up, -0.146 + up, h.y);      // (the collar stands higher behind, and on a child's larger head; the chin is left alone)
                if (under > 0.0) {
                    float z = h.z - 0.02, q = length(vec2(h.x / 0.069, z / (z < 0.0 ? 0.074 : 0.070))) / fit;
                    if (q > 1.0) { float k = mix(1.0, (1.0 + (q - 1.0) * 0.08) / q, under); p.x = h.x * k; p.z = z * k + 0.02 - 0.012; }
                }
            }
            if (aWhat.x == 26u) p.y += more.x;      // (hair and hats were made on their own neck already)
        }
        vec4 r0 = vec4(0.0), r1 = vec4(0.0), r2 = vec4(0.0);
        for (int k = 0; k < 4; ++k) if (aMuch[k] > 0.0) { int b = from + int(aBone[k]) * 3; r0 += texelFetch(uBones, b) * aMuch[k], r1 += texelFetch(uBones, b + 1) * aMuch[k], r2 += texelFetch(uBones, b + 2) * aMuch[k]; }
        p = vec4(dot(r0, p), dot(r1, p), dot(r2, p), 1.0), own = normalize(vec3(dot(r0.xyz, own), dot(r1.xyz, own), dot(r2.xyz, own)));
    }
    vec3 at = vec3(dot(iRow0, p), dot(iRow1, p), dot(iRow2, p));
    vec3 s2 = vec3(iRow0.x * iRow0.x + iRow1.x * iRow1.x + iRow2.x * iRow2.x, iRow0.y * iRow0.y + iRow1.y * iRow1.y + iRow2.y * iRow2.y, iRow0.z * iRow0.z + iRow1.z * iRow1.z + iRow2.z * iRow2.z);
    vec3 n = own / max(s2, 1e-6);
    vNormal = vec3(dot(iRow0.xyz, n), dot(iRow1.xyz, n), dot(iRow2.xyz, n));
    if (aWhat.y > 0u && aWhat.x != 26u) {
        float k = float(aWhat.y) / 255.0;
        vec2 q = at.xz + uOrg.xz;
        float gust = 0.55 + 0.45 * sin(uTime * 0.7 - q.x * 0.045 + q.y * 0.02), f = sin(uTime * 1.9 + iDye.w * 40.0 + q.x * 0.7) + 0.5 * sin(uTime * 3.7 + aAt.y * 2.0 + q.y * 1.3 + iDye.w * 90.0);
        at.xz += vec2(0.13, 0.05) * uWind * k * gust * (1.0 + 0.8 * f);
        at.y += 0.02 * uWind * k * f;
    }
    vThin = float(aWhat.y) / 255.0;
    vAt = at, vUv = aUv, vOwn = aAt, vWhat = ivec2(aWhat.xz), vMore = iMore, vSeed = iDye.w;
    vTurn = mat3(normalize(vec3(iRow0.x, iRow1.x, iRow2.x)), normalize(vec3(iRow0.y, iRow1.y, iRow2.y)), normalize(vec3(iRow0.z, iRow1.z, iRow2.z))), vOwnN = aNormal.xyz;
    vTint = aWhat.x == 26u ? aTint : vec4(aTint.rgb * aTint.rgb * tone, aTint.a);
    for (int i = 0; i < 5; ++i) vPerson[i] = vec4(0.0);
    vOrn = iMore.z > 0.5 && aWhat.x == 24u ? int(texelFetch(uBones, (int(iMore.z + 0.5) - 1) * 99 + 48 + 47).x + 0.5) : 0;
    vNeck = aWhat.x == 26u && iMore.z > 0.5 ? texelFetch(uBones, (int(iMore.z + 0.5) - 1) * 99 + 48 + 47).yz : vec2(0.0);
    if (aWhat.x == 26u && iMore.z > 0.5) for (int i = 0; i < 5; ++i) vPerson[i] = texelFetch(uBones, (int(iMore.z + 0.5) - 1) * 99 + 52 + i);
    if (aWhat.w > 0u) vTint.rgb = iDye.rgb * iDye.rgb * (0.4 + 1.2 * dot(vTint.rgb, vec3(0.333)));
    gl_Position = uProj * vec4(at - uHead, 1.0);
}
)";
// How deep, and nothing else: which grains of a thing are there at all. The picture itself is then painted only where it is to be seen.
inline constexpr const char* kThingDeepFrag = R"(
in vec3 vAt, vNormal;
in vec2 vUv;
flat in ivec2 vWhat;
flat in vec3 vMore;
uniform float uClose;
uniform sampler2DArray uLeaves;
out vec4 fragColour;
void main() {
    float alpha = 1.0;
    vec3 face = cross(dFdx(vAt), dFdy(vAt));
    vec2 gx = dFdx(vUv), gy = dFdy(vUv);
    float away = length(vAt - uHead);
    if (abs(vMore.x) < 0.999) {      // one of its forms gives over to another, a grain at a time
        float g = dith(gl_FragCoord.xy);
        if (vMore.x >= 0.0 ? g >= vMore.x : g < -vMore.x) discard;
    }
    if (away < uClose && smoothstep(0.4 * uClose, uClose, away) <= dith(gl_FragCoord.xy)) discard;      // whoever the camera walks into
    if (vWhat.x == 6) {
        float a = textureGrad(uLeaves, vec3(vUv, float(vWhat.y)), gx, gy).a;
        alpha = clamp((a - 0.42) / max(abs(dFdx(a)) + abs(dFdy(a)), 0.02) + 0.5, 0.0, 1.0) * smoothstep(0.03, 0.24, abs(dot(normalize(face), normalize(uHead - vAt))));      // (a spray seen on its edge is no line)
        if (alpha < 0.02) discard;
    }
    fragColour = vec4(0.0, 0.0, 0.0, alpha);
}
)";
inline constexpr const char* kThingFrag = R"(
in vec3 vAt, vNormal;
in vec4 vTint;
in vec2 vUv;
in vec3 vOwn;
flat in ivec2 vWhat;
flat in vec3 vMore;
flat in float vSeed;
flat in mat3 vTurn;
in vec3 vOwnN;
flat in vec4 vPerson[5];
flat in float vThin;
uniform float uClose;
uniform vec4 uDrink;             // the drink's surface in the world: its slope east and south, its second swing, how stirred
uniform sampler2DArray uLeaves;
uniform sampler2DArray uOrn, uOrnFar;      // the embroidery: a texel a stitch (world/ornament.hpp), and the same with smaller ones for afar
flat in int vOrn;
flat in vec2 vNeck;
out vec4 fragColour;
// Which square a thing is made of, how many metres it is wide; below nought: laid on from the sides, not by the thing's own measure.
const int kSquare[27] = int[27](-1, 0, 1, 2, 3, 4, -1, 5, 6, 7, -1, -1, 8, 12, 6, 7, -1, -1, 9, 10, 4, -1, 11, -1, 6, -1, -1);
const float kWide[27] = float[27](1.0, -2.0, 1.0, 1.0, 2.0, -3.0, 1.0, 1.0, 0.12, 0.5, 1.0, 1.0, 1.0, 0.12, 0.12, 0.5, 0.25, 1.0, 1.0, 0.7, -26.0, 1.0, 0.25, 1.0, 0.12, 1.0, 1.0);
vec4 worn_ = vec4(0.0);          // (slope x, slope y, rough, worn)
vec3 slopeOf(vec4 t) { vec2 p = t.xy * 2.0 - 1.0 - 1.0 / 255.0; return vec3(p / sqrt(max(1.0 - dot(p, p), 0.04)), 0.0); }
// Worked in cross stitch: 0 nothing, x red, y black; s in stitches.
vec2 stitch(vec2 s) {
    vec2 i = floor(s), a = abs(mod(i, 16.0) - 8.0), b = abs(mod(i + 8.0, 16.0) - 8.0);
    float d = a.x + a.y, e = b.x + b.y;
    float red = max(step(abs(d - 6.5), 0.6), step(d, 3.5) * step(0.5, abs(a.x - a.y))), dark = max(step(abs(d - 4.5), 0.6) * step(0.5, mod(i.x + i.y, 2.0)), max(step(abs(a.x - a.y), 0.5) * step(a.x, 1.5), step(e, 2.5) * step(0.5, e)));
    vec2 f = abs(fract(s) - 0.5);
    return vec2(red * (1.0 - dark), dark) * (0.84 + 0.16 * step(abs(f.x - f.y), 0.26));
}
// A band of it, laid on what is there; u, v in metres, high: how wide the band is.
vec3 band(vec3 c, vec2 q, float high, float fine) {
    float in_ = step(0.0, q.y) * step(q.y, high);
    if (in_ == 0.0) return c;
    vec2 s = q / fine;
    float blur = clamp(1.6 - 2.2 * length(fwidth(s)), 0.0, 1.0), rows = high / fine, edge = step(s.y, 1.5) + step(rows - 1.5, s.y);
    vec2 k = mix(vec2(0.62, 0.26), max(stitch(s + vec2(0.0, 8.0 - rows * 0.5)) * (1.0 - edge), vec2(edge, 0.0)), blur);
    return mix(mix(c, vec3(0.150, 0.016, 0.018), k.x * 0.92), vec3(0.030, 0.018, 0.020), k.y * 0.85);
}
// One square of the sheet: the thread in it, how much of it covers this point (w) and how high it stands.
vec4 threadAt(ivec3 at, vec2 s, float px, out float high) {
    vec4 t = texelFetch(uOrn, at, 0);
    int kind = int(t.a * 255.0 + 0.5);
    high = 0.0;
    if (kind == 0) return vec4(0.0);
    vec2 f = fract(s) - 0.5;
    float m, h, twist, soft = max(px * 0.7, 0.03);
    if (kind == 1) {          // a cross: two threads corner to corner, the second over the first
        vec2 d = vec2(abs(f.x - f.y), abs(f.x + f.y)) * 0.7071;
        vec2 on = 1.0 - smoothstep(vec2(0.17 - soft), vec2(0.17 + soft), d);
        vec2 round_ = max(1.0 - d * d / 0.036, 0.0);
        m = max(on.x, on.y), h = max(on.x * (0.35 + 0.35 * round_.x), on.y * (0.55 + 0.45 * round_.y));
        twist = on.y > 0.5 ? f.x - f.y : f.x + f.y;
        if (on.y < 0.5) m *= 0.86;
    } else {                  // laid stitch: threads side by side, upright, level or on a slant
        float across = kind == 2 ? s.x : kind == 3 ? s.y : kind == 4 ? (s.x + s.y) * 0.7071 : (s.x - s.y) * 0.7071;
        float along = kind == 2 ? s.y : kind == 3 ? s.x : kind == 4 ? (s.x - s.y) * 0.7071 : (s.x + s.y) * 0.7071;
        float a = abs(fract(across * 2.4) - 0.5);
        m = 1.0 - smoothstep(0.40, 0.50 + soft, a), h = max(1.0 - a * a * 4.0, 0.0);
        twist = along + across * 0.6;
    }
    vec3 colour = t.rgb * t.rgb * (0.86 + 0.16 * sin(twist * 17.0) * clamp(1.0 - 3.0 * px, 0.0, 1.0) + 0.22 * h);
    high = h;
    return vec4(colour, m);
}
// The shirt's embroidery laid on the cloth: torso (kind 1) and sleeves (kind 3).
vec3 embroidery(vec3 c, int k, vec2 ux, vec2 uy, out float high, out float thread) {
    high = 0.0, thread = 0.0;
    if (vOrn == 0 || (k != 1 && k != 3)) return c;
    int z = vOrn - 1;
    ivec4 h0 = ivec4(texelFetch(uOrn, ivec3(0, 447, z), 0) * 255.0 + 0.5);
    float cell = float(h0.r) * 1.0e-5;
    vec2 q = vUv, s = vec2(-1.0);
    int row = 0, wrap = 0;
    float along = 1.0;
    if (k == 1) {
        ivec4 col = ivec4(texelFetch(uOrn, ivec3(4, 447, z), 0) * 255.0 + 0.5);
        vec2 chest = vec2(q.x / cell + 48.0, (q.y - 0.082 - float(h0.b) * 0.001) / cell);
        float cy = (q.y - 0.056) / cell;
        if (vOwn.z < 0.0 && chest.x >= 0.0 && chest.x < 96.0 && chest.y >= 0.0 && chest.y < float(h0.g)) s = chest;
        else if (cy >= 0.0 && cy < float(col.b) && abs(q.x) < 0.17) s = vec2(q.x / cell, cy), row = 416, wrap = 160;
    } else {
        ivec4 bandH = ivec4(texelFetch(uOrn, ivec3(1, 447, z), 0) * 255.0 + 0.5), field = ivec4(texelFetch(uOrn, ivec3(2, 447, z), 0) * 255.0 + 0.5), cuff = ivec4(texelFetch(uOrn, ivec3(3, 447, z), 0) * 255.0 + 0.5);
        float cy = (q.y - 0.004) / cell, by = (0.452 - float(h0.a - 128) * 0.001 - q.y) / cell;
        ivec4 part = ivec4(0);
        float y = -1.0;
        if (cy >= 0.0 && cy < float(cuff.b)) part = cuff, y = cy, row = 384;
        else if (by >= 0.0 && by < float(bandH.b)) part = bandH, y = by, row = 160;
        else if (q.y > 0.075 && by >= float(bandH.b) + 4.0 && by - float(bandH.b) - 4.0 < float(field.b)) part = field, y = by - float(bandH.b) - 4.0, row = 232;
        wrap = part.r + 256 * part.g;
        if (wrap > 0 && y >= 0.0) {      // a whole number of repeats about the arm
            float n = max(floor(0.3456 / (float(wrap) * cell) + 0.5), 1.0);
            along = n * float(wrap) * cell / 0.3456;
            s = vec2(q.x * along / cell, y);
        }
    }
    if (s.y < 0.0) return c;
    vec2 gx = ux / cell, gy = uy / cell;
    float px = max(length(gx), length(gy));                     // stitches to a pixel
    ivec2 at = ivec2(floor(s));
    if (wrap > 0) at.x = int(mod(float(at.x), float(wrap)));
    float near_ = 1.0 - smoothstep(0.30, 0.65, px);
    vec3 out_ = c;
    if (near_ < 1.0) {
        vec2 size = vec2(256.0, 448.0), p = (vec2(at) + vec2(0.0, float(row)) + fract(s)) / size;
        vec4 far_ = textureGrad(uOrnFar, vec3(p, float(z)), gx / size, gy / size);
        out_ = mix(c, far_.rgb * far_.rgb / max(far_.a * far_.a, 1e-4), far_.a * 0.82);
        thread = far_.a * 0.8;
    }
    if (near_ > 0.0) {
        float h;
        vec4 t = threadAt(ivec3(at + ivec2(0, row), z), s, px, h);
        out_ = mix(out_, mix(c * (1.0 - 0.18 * step(0.004, t.r + t.g + t.b)), t.rgb, t.a), near_);
        thread = mix(thread, t.a, near_), high = h * 0.00040 * near_;
    }
    return out_;
}
vec3 dress(vec3 c, int k) {      // what each stuff is worked with (world/people.cpp, Stuff)
    vec2 q = vUv;
    if (k == 4) { c = band(c, q - vec2(0.0, 0.060), 0.040, 0.0042); c = band(c, q - vec2(0.0, 0.112), 0.010, 0.0034); }
    if (k == 5) {      // a checked skirt with a border
        vec2 z = abs(fract(q / 0.074) - 0.5), y = abs(fract(q / 0.074 + 0.27) - 0.5);
        c *= 0.75 + 0.5 * step(z.x, 0.16) + 0.42 * step(z.y, 0.16);
        c = mix(c, vec3(0.120, 0.062, 0.030), 0.55 * max(step(y.x, 0.022), step(y.y, 0.022)));
        float b = q.y - 0.035; if (b > 0.0 && b < 0.085) { c = band(c * 0.8, vec2(q.x, b - 0.022), 0.040, 0.0042); c = mix(c, vec3(0.150, 0.085, 0.035), 0.65 * max(step(abs(b - 0.010), 0.004), step(abs(b - 0.075), 0.004))); }
    }
    if (k == 6) { float t = n3(vec3(q * vec2(520.0, 520.0), 1.0)), l = 0.5 + 0.5 * sin((q.x + q.y) * 1150.0); c *= 0.80 + 0.30 * t + 0.10 * l * clamp(1.5 - 400.0 * fwidth(q.x), 0.0, 1.0); }
    if (k == 8) {      // little flowers
        vec2 z = q / 0.034, i = floor(z), f = fract(z) - 0.5; float h = hash1(i); f += (vec2(h, fract(h * 7.3)) - 0.5) * 0.35;
        float r = length(f), a = atan(f.y, f.x), p = smoothstep(0.03, -0.03, r - 0.17 - 0.035 * cos(a * 5.0));
        c = mix(c, h > 0.5 ? vec3(0.115, 0.032, 0.024) : vec3(0.170, 0.115, 0.052), p * 0.65), c = mix(c, vec3(0.08, 0.075, 0.035), 0.6 * smoothstep(0.02, 0.0, abs(length(f - vec2(0.24, -0.2)) - 0.10)));
    }
    if (k == 9) {      // the shawl's check
        vec2 z = abs(fract(q / 0.090) - 0.5), y = abs(fract(q / 0.090 + 0.24) - 0.5);
        c *= 0.72 + 0.5 * step(z.x, 0.15) + 0.4 * step(z.y, 0.15), c = mix(c, vec3(0.26, 0.105, 0.040), 0.6 * max(step(y.x, 0.020), step(y.y, 0.020)));
    }
    if (k == 12) { vec2 z = q / 0.013, f = fract(z + vec2(0.5 * mod(floor(z.y), 2.0), 0.0)) - 0.5; c = mix(c, c * 2.6 + 0.02, 0.7 * smoothstep(0.24, 0.14, abs(f.x) + abs(f.y))); }
    return c;
}
// The stuff's colour; n is bent to its relief.
vec3 stuff(int m, inout vec3 n, vec3 du, vec3 dv, vec2 ux, vec2 uy, vec3 ox, vec3 oy) {
    float layer = float(kSquare[m]), w = kWide[m];
    if (m == 24 && (vWhat.y == 7 || vWhat.y == 11)) layer = 12.0, w = 0.09;      // leather, hide
    if (w > 0.0) {
        vec2 s = vUv / w + vSeed * vec2(17.3, 5.1), sx = ux / w, sy = uy / w;
        worn_ = textureGrad(uRelief, vec3(s, layer), sx, sy);
        vec3 a = cross(dv, n), b = cross(n, du), t = a * ux.x + b * uy.x, q = a * ux.y + b * uy.y, p = slopeOf(worn_), hang = vec3(1.0);
        if (m == 8 || m == 14 || (m == 24 && vWhat.y != 7 && vWhat.y != 11)) { vec3 z = vec3(vUv / 0.6 + vSeed * vec2(3.7, 11.9), 16.0); p += slopeOf(textureGrad(uRelief, z, ux / 0.6, uy / 0.6)), hang = textureGrad(uStuff, z, ux / 0.6, uy / 0.6).rgb * 2.0; }
        if (m == 24 && layer < 7.0) { p -= slopeOf(worn_) * 0.6; hang = mix(vec3(1.0), hang, 0.35) / mix(1.0, max(textureGrad(uStuff, vec3(s, layer), sx, sy).g * 2.0, 0.2), 0.55); }
        float i = inversesqrt(max(max(dot(t, t), dot(q, q)), 1e-24));
        n = normalize(n + (t * p.x + q * p.y) * i);
        return textureGrad(uStuff, vec3(s, layer), sx, sy).rgb * 2.0 * hang;
    }
    vec3 k = abs(vOwnN); k = k * k; k = k * k; k /= k.x + k.y + k.z;
    vec3 o = vOwn / -w + vSeed * 7.0, gx = ox / -w, gy = oy / -w, c = vec3(0.0), lean = vec3(0.0), turn = vTurn * vec3(0.0, 1.0, 0.0);
    worn_ = vec4(0.0);
    if (k.x > 0.02) { vec4 r = textureGrad(uRelief, vec3(o.zy, layer), gx.zy, gy.zy); lean += slopeOf(r).zyx * k.x, worn_ += r * k.x, c += textureGrad(uStuff, vec3(o.zy, layer), gx.zy, gy.zy).rgb * k.x; }
    if (k.y > 0.02) { vec4 r = textureGrad(uRelief, vec3(o.xz, layer), gx.xz, gy.xz); lean += slopeOf(r).xzy * k.y, worn_ += r * k.y, c += textureGrad(uStuff, vec3(o.xz, layer), gx.xz, gy.xz).rgb * k.y; }
    if (k.z > 0.02) { vec4 r = textureGrad(uRelief, vec3(o.xy, layer), gx.xy, gy.xy); lean += slopeOf(r).xyz * k.z, worn_ += r * k.z, c += textureGrad(uStuff, vec3(o.xy, layer), gx.xy, gy.xy).rgb * k.z; }
    n = normalize(n + vTurn * lean);
    return c * 2.0;
}
// ---- a drum of glass and steel, more than half full: the look through its glass is followed inside, to the drink's own surface and on to the far wall
const vec3 kTank = vec3(0.0, 0.11, 0.0), kTankHalf = vec3(0.335, 0.245, 0.285);
float drinkTop(vec2 p) { return 0.028 + dot(uDrink.xy, p) + uDrink.z * (p.x * p.x - p.y * p.y) * 9.0 + uDrink.w * 0.0035 * (sin(p.x * 46.0 + uTime * 11.0) + sin(p.y * 39.0 - uTime * 9.3 + p.x * 17.0)); }
float tankEnd(vec3 p, vec3 d) {      // how far to the far wall
    vec3 a = (p * vTurn) / kTankHalf, b = (d * vTurn) / kTankHalf;
    float A = dot(b, b), B = dot(a, b), C = dot(a, a) - 1.0;
    return max((-B + sqrt(max(B * B - A * C, 0.0))) / A, 0.0);
}
vec3 tankWall(vec3 p, vec3 d, vec3 day) {      // the far wall: steel, but where there is glass again one sees out
    vec3 e = p * vTurn;
    float side = smoothstep(0.160, 0.152, length(e.yz)) * step(0.16, abs(e.x)), end = smoothstep(0.152, 0.144, length(e.xy)) * step(0.15, abs(e.z));
    vec3 out_ = mix(vec3(0.075, 0.095, 0.035) * day, overSky(normalize(vec3(d.x, abs(d.y) + 0.02, d.z))), smoothstep(-0.06, 0.06, d.y));
    return mix(vec3(0.085, 0.080, 0.074) * day * (0.55 + 0.45 * clamp(e.y * 4.0 + 0.5, 0.0, 1.0)), out_, max(side, end) * 0.92);
}
vec3 drink(vec3 v, vec3 n, float sun, vec3 day) {
    vec3 p = vTurn * (vOwn - kTank), d = -v;
    float top = drinkTop(p.xz) - p.y, px = max(fwidth(top), 1e-4);
    vec3 amber = vec3(1.1, 3.9, 13.0);                                       // what it takes from the light, a metre
    vec3 glowIn = vec3(0.62, 0.26, 0.045) * (day * 0.22 + uSunColour * sun * 0.16);
    vec3 c;
    vec3 wet;
    {   // the look that begins under the surface
        vec3 q = refract(d, n, 0.75);
        float l = tankEnd(p, q), t = l;
        if (q.y > 0.01) { t = max(top, 0.0) / max(q.y - dot(uDrink.xy, q.xz), 0.02); t = clamp(t + (drinkTop((p + q * t).xz) - (p + q * t).y) / max(q.y, 0.05) * 0.8, 0.0, l); }
        vec3 far_;
        if (t < l - 1e-4) {                                                  // up to it from below: a mirror, but where one looks straight up
            vec3 e = p + q * t, m = normalize(vec3(-uDrink.x, 1.0, -uDrink.y));
            float r = smoothstep(0.80, 0.60, dot(q, m));
            vec3 b = reflect(q, m); float l2 = tankEnd(e, b);
            vec3 s = exp(-amber * l2);
            far_ = mix(tankWall(e + q * tankEnd(e, q), q, day), tankWall(e + b * l2, b, day) * s + glowIn * (1.0 - s), r);
        } else far_ = tankWall(p + q * l, q, day);
        vec3 s = exp(-amber * t);
        wet = far_ * s + glowIn * (1.0 - s) * (1.0 + 0.8 * clamp(1.0 - top * 9.0, 0.0, 1.0));
    }
    vec3 dry;
    {   // and the one that begins in the air above it
        float l = tankEnd(p, d), t = l;
        if (d.y < -0.01) { t = max(-top, 0.0) / max(-d.y + dot(uDrink.xy, d.xz), 0.02); for (int k = 0; k < 3; ++k) { vec3 e = p + d * t; t = clamp(t + (e.y - drinkTop(e.xz)) / max(-d.y, 0.08) * 0.8, 0.0, l); } }
        if (t < l - 1e-4) {
            vec3 e = p + d * t; vec2 h = vec2(0.004, 0.0);
            vec3 m = normalize(vec3(drinkTop(e.xz - h.xy) - drinkTop(e.xz + h.xy), 2.0 * h.x, drinkTop(e.xz - h.yx) - drinkTop(e.xz + h.yx)));
            float f = 0.02 + 0.98 * pow(1.0 - clamp(dot(m, -d), 0.0, 1.0), 5.0);
            vec3 b = reflect(d, m), q = refract(d, m, 0.735); b.y = abs(b.y);
            float l2 = tankEnd(e, q); vec3 s = exp(-amber * l2);
            dry = mix(tankWall(e + q * l2, q, day) * s + glowIn * 1.5 * (1.0 - s), tankWall(e + b * tankEnd(e, b), b, day), clamp(f, 0.0, 1.0));
        } else dry = tankWall(p + d * l, d, day);
    }
    c = mix(dry, wet, smoothstep(-px, px, top));
    float line = smoothstep(0.0045 + px, 0.0, abs(top - 0.001));                 // where it climbs the glass
    float foam = smoothstep(0.016 * uDrink.w + px, 0.0, abs(top - 0.006 * uDrink.w)) * clamp(uDrink.w * 1.4, 0.0, 0.75) * (0.55 + 0.45 * n3(vec3(p.xz * 260.0, p.y * 260.0)));
    c = mix(c, vec3(0.80, 0.55, 0.24) * day * 0.8, 0.45 * line);
    c = mix(c, vec3(0.80, 0.70, 0.50) * (day * 0.9 + uSunColour * sun * 0.25), foam);
    float film_ = smoothstep(0.0, -0.03, top) * smoothstep(-0.075, -0.03, top) * uDrink.w;      // and runs down it again
    return mix(c, c * vec3(0.95, 0.72, 0.42), 0.5 * film_ * smoothstep(0.4, 0.7, n3(vec3(p.x * 90.0, p.z * 90.0, p.y * 9.0))));
}
in float vMoved;
uniform int uView;      // 0 as it is; else one of the laboratory's ways of looking
uniform float uStudio;
// ---- skin: layers laid by the place on the head before any shaping, so they stay with the skin and have no seams ----
vec3 h33(vec3 p) { p = fract(p * vec3(0.1031, 0.1030, 0.0973)); p += dot(p, p.yxz + 33.33); return fract((p.xxy + p.yxx) * p.zyx); }
// how far (in cells) to the nearest of the points thrown one to a cell; id is that point's own dice
float cells(vec3 p, out vec3 id) {
    vec3 b = floor(p - 0.5); float best = 9.0; id = vec3(0.0);
    for (int i = 0; i < 8; ++i) { vec3 c = b + vec3(float(i & 1), float((i >> 1) & 1), float(i >> 2)); vec3 r = h33(c + 41.0); vec3 d = c + 0.25 + 0.5 * r - p; float q = dot(d, d); if (q < best) best = q, id = h33(c + 7.0); }
    return sqrt(best);
}
float spot(vec2 p, vec2 at_, vec2 r) { vec2 q = (p - at_) / r; return exp(-dot(q, q)); }
float groove(float d, float wide) { return exp(-d * d / (wide * wide)); }
void main() {
    vec3 dax = dFdx(vAt), day_ = dFdy(vAt), dox = dFdx(vOwn), doy = dFdy(vOwn); vec2 dux = dFdx(vUv), duy = dFdy(vUv);
    int m = vWhat.x;
    vec3 n = normalize(vNormal), v = normalize(uHead - vAt), c = vTint.rgb;
    vec3 face = cross(dFdx(vAt), dFdy(vAt));
    if (dot(face, v) < 0.0) face = -face;
    float away = length(vAt - uHead), alpha = 1.0, through = 0.0, gloss = 0.0, shine = 0.04, open_ = vTint.a;
    vec3 glow = vec3(0.0);
    vec3 q = vOwn + vSeed * 37.0, flatN = n;
    if (m == 6) {                    // leaves
        vec4 t = texture(uLeaves, vec3(vUv, float(vWhat.y)));
        c = t.rgb * t.rgb * 2.0 * c * (0.88 + 0.24 * vSeed);
        through = 0.55;
        if (dot(n, v) < 0.0) n = normalize(n + v * 0.6);
    } else {
        if (dot(n, v) < 0.0 && dot(n, face) < 0.0) n = -n;
        flatN = n;
        if (kSquare[m] >= 0) { vec3 s = stuff(m, n, dax, day_, dux, duy, dox, doy); c *= m == 20 ? mix(vec3(1.0), s, 0.55) : s; }
        if (m == 1) {                // whitewash: patched, washed off at its foot
            float a = n3(q * 1.7), low = smoothstep(1.1, 0.0, vOwn.y + 0.5 * a);
            c *= 0.92 + 0.16 * a;
            c = mix(c, c * vec3(0.62, 0.52, 0.40), 0.55 * low);
            c = mix(c, c * vec3(0.60, 0.44, 0.29), worn_.w * smoothstep(0.52, 0.66, n3(q * 0.33) * 0.7 + 0.45 * low));      // bare clay, here and there
        } else if (m == 2 || m == 19) {   // thatch, straw: laid down in stalks
            float s = n3(vec3(vUv.x * 3.0, vUv.y * 0.9, vSeed * 9.0));
            c *= 0.80 + 0.40 * s;
            if (m == 2) c = mix(c, vec3(0.075, 0.085, 0.034), 0.42 * smoothstep(0.52, 0.72, n3(q * 0.55) * 0.75 + s * 0.25) * max(n.y, 0.0));
            through = 0.08;
        } else if (m == 3 || m == 18) {   // wood, shingles
            c *= 0.84 + 0.32 * n3(vec3(vUv.x * 4.0, vUv.y * 0.7, vSeed * 20.0));
        } else if (m == 4) {         // laid stones
            c *= 0.84 + 0.32 * n3(q * 0.9);
            c = mix(c, c * vec3(0.62, 0.72, 0.42), 0.45 * smoothstep(0.50, 0.70, n3(q * 1.3 + 5.0)) * worn_.w);
        } else if (m == 5) {         // living rock
            float a = n3(q * 0.7), d = worn_.w;
            c *= 0.72 + 0.55 * a;
            c = mix(c, vec3(0.10, 0.115, 0.045), 0.65 * smoothstep(0.35, 0.8, n.y) * smoothstep(0.40, 0.60, a * 0.6 + d * 0.4));
            c = mix(c, vec3(0.36, 0.34, 0.22), 0.35 * smoothstep(0.66, 0.74, n3(q * 3.1 + 20.0)));
        } else if (m == 7) {         // bark
            c *= 0.84 + 0.32 * n3(q * 1.5);
            if (vTint.g > 0.2) {        // a birch: smooth and white, barred across, black and cloven at its foot
                float bar = smoothstep(0.66, 0.74, n3(vec3(vUv.x * 7.0, vUv.y * 42.0, vSeed * 30.0)) * 0.6 + 0.4 * n3(vec3(vUv.x * 2.0, vUv.y * 9.0, vSeed * 30.0 + 7.0))), foot = smoothstep(1.3, 0.1, vOwn.y + 0.8 * n3(q * 3.0));
                c = mix(vTint.rgb * (0.86 + 0.24 * n3(q * 2.0)), c * 0.35, foot * 0.8), c *= 1.0 - 0.80 * bar;
                n = normalize(mix(flatN, n, 0.18 + 0.82 * foot));
            }
        } else if (m == 8 || m == 14) {   // cloth; and with stitches in red and black
            c *= 0.88 + 0.24 * n3(q * 5.0);
            if (m == 14) { vec2 s = vUv * 34.0; vec2 d = abs(fract(s * 0.25) - 0.5) * 4.0; float k = step(abs(d.x + d.y - 1.6), 0.55) * step(fract(vUv.y * 2.2), 0.30); c = mix(c, mix(vec3(0.34, 0.030, 0.026), vec3(0.03), step(0.7, hash1(floor(s * 0.25)))), k * clamp(1.0 - 8.0 * fwidth(vUv.y), 0.0, 1.0) * 0.85); }
            through = 0.12;
        } else if (m == 24) {        // what people wear
            c *= 0.90 + 0.20 * n3(q * 4.0), through = 0.05;
            c = dress(c / max(dot(vTint.rgb, vec3(1.0)), 1e-3) * dot(vTint.rgb, vec3(1.0)), vWhat.y);
            {
                float high, thread;
                high = 0.0, thread = 0.0;
                // (where arm and body meet, the cloth's own measure is torn or drawn out, and would smear the threads: none there. How much longer or shorter a length of it
                // is in the measure than on the body, the most and the least, squared:)
                float g11 = dot(dox, dox), g22 = dot(doy, doy), g12 = dot(dox, doy), h11 = dot(dux, dux), h22 = dot(duy, duy), h12 = dot(dux, duy), over = g11 * g22 - g12 * g12;
                float sum = (h11 * g22 + h22 * g11 - 2.0 * h12 * g12) / over, times = (h11 * h22 - h12 * h12) / over, part = sqrt(max(0.25 * sum * sum - times, 0.0));
                if (0.5 * sum + part < 3.0 && 0.5 * sum - part > 0.16) c = embroidery(c, vWhat.y, dux, duy, high, thread);
                if (thread > 0.0) {
                    gloss = mix(gloss, 0.26, thread), shine = mix(shine, 0.035, thread);
                    vec3 sx = dFdx(vAt), sy = dFdy(vAt), r1 = cross(sy, n), r2 = cross(n, sx);
                    float det = dot(sx, r1), hx = dFdx(high), hy = dFdy(high);
                    if (abs(det) > 1e-14) n = normalize(mix(n, normalize(abs(det) * n - sign(det) * (hx * r1 + hy * r2)), 0.8));
                }
            }
            if (vWhat.y == 7) { through = 0.0; float w_ = smoothstep(0.45, 0.75, n3(q * 9.0)); c = mix(c, c * 1.5 + 0.010, 0.45 * w_), gloss = 0.36 - 0.20 * w_, shine = 0.045; }
        } else if (m == 25) {        // eyes, and beads of glass
            gloss = 0.90, shine = 0.035;
            if (vWhat.y == 0) {
                float r = length(vUv) * 0.1;
                vec3 white = vec3(0.60, 0.555, 0.51) * (1.0 - 0.45 * smoothstep(0.007, 0.012, r)), iris = vTint.rgb * (0.7 + 1.1 * n3(vec3(atan(vUv.y, vUv.x) * 7.0, r * 900.0, 3.0))) * (1.0 - 0.75 * smoothstep(0.0046, 0.0058, r));
                c = mix(vec3(0.004), mix(iris, white, smoothstep(0.0056, 0.0062, r)), smoothstep(0.0021, 0.0027, r));
            }
        } else if (m == 9 || m == 15) {   // metal, worn at the edges; copper
            float rust = m == 15 ? 0.0 : worn_.w * smoothstep(0.44, 0.62, n3(q * 0.9)); gloss = 0.75 * (1.0 - worn_.z) * (1.0 - 0.7 * rust), shine = mix(0.35, 0.05, rust), c *= 0.86 + 0.28 * n3(q * 3.0);
            if (m == 15 && vWhat.y == 1) gloss = 0.30 + 0.25 * n3(q * 21.0), shine = 0.10;        // old plate, long out of doors
            c = mix(c, vec3(0.135, 0.062, 0.028) * dot(c, vec3(4.0)) + vec3(0.02, 0.008, 0.003), 0.75 * rust);
            if (m == 15) c = mix(c, vec3(0.13, 0.24, 0.20), 0.30 * smoothstep(0.52, 0.70, n3(q * 3.0)));
        } else if (m == 10) {        // a window: dark by day, a lamp behind it in the evening
            gloss = 0.95, shine = 0.09;
            float w = 0.65 + 0.35 * n3(vec3(vUv * 2.0, vSeed * 40.0));
            glow = vec3(1.0, 0.52, 0.17) * vMore.y * w * 1.55;
        } else if (m == 11) {        // what burns
            glow = c * (vMore.y > 0.0 ? 5.0 * vMore.y : 0.0) + (c.g > c.r ? c * 0.8 : vec3(0.0)); c *= 0.6;
        } else if (m == 12) {        // bricks
            c *= 0.88 + 0.24 * n3(q * 2.0);
        } else if (m == 26) {        // a face: its own colours laid by where one is on it
            int part = vWhat.y;
            vec3 h = vOwn - vec3(0.0, 1.608, -0.012);
            vec3 skin = vPerson[0].rgb, hair = vPerson[1].rgb;
            float detail = vPerson[4].z, age = vPerson[3].y;
            float fine = 1.0 - smoothstep(1.2, 5.0, length(vAt - uHead));      // (grain finer than a pixel would only sparkle)
            if (part == 5) {             // the eye: the white, and behind the clear front the coloured ring with the black of it, seen at its own depth
                vec3 q = h - vec3(h.x < 0.0 ? -0.0308 : 0.0308, 0.0095, -0.0652);
                vec3 e = normalize(q);
                float front = step(e.z, 0.0), rs = length(e.xy);
                // which way in the world the eye's own across and up lie here, to look past the surface to the ring behind it
                vec3 px = dFdx(vAt), py = dFdy(vAt); vec2 ux = dFdx(q.xy), uy = dFdy(q.xy);
                float det = ux.x * uy.y - ux.y * uy.x;
                vec2 seen = e.xy;
                if (abs(det) > 1e-14) {
                    vec3 T = (px * uy.y - py * ux.y) / det, B = (py * ux.x - px * uy.x) / det;
                    T = normalize(T - n * dot(T, n)), B = normalize(B - n * dot(B, n));
                    seen -= vec2(dot(v, T), dot(v, B)) / max(dot(v, n), 0.35) * (0.0022 / 0.0125) * (1.0 - smoothstep(0.30, 0.52, rs)) * fine;
                }
                float r = length(seen), a = atan(seen.y, seen.x), own_ = vSeed * 40.0;
                float wide = 0.155 + 0.105 * uNight + 0.012 * sin(uTime * 0.7 + own_);          // the black opens in the dark and is never quite still
                float spoke = n3(vec3(cos(a) * 11.0, sin(a) * 11.0, r * 6.0 + own_)), fibre = n3(vec3(cos(a) * 31.0, sin(a) * 31.0, r * 11.0 + own_));
                float crypt = n3(vec3(seen * 17.0, own_ + 5.0));
                vec3 ring = vPerson[2].rgb * (0.45 + 0.75 * spoke + 0.55 * mix(0.5, fibre, fine));
                ring = mix(ring, ring * vec3(1.7, 1.25, 0.65) + vec3(0.012, 0.007, 0.0), 0.55 * smoothstep(0.30, 0.20, r));     // warmer about the black
                float collar = 0.245 + 0.030 * (n3(vec3(cos(a) * 9.0, sin(a) * 9.0, own_ + 2.0)) - 0.5) * 2.0;      // the ragged ring about the black
                ring += vec3(0.085, 0.070, 0.045) * smoothstep(0.035, 0.0, abs(r - collar)) * fine;
                ring = mix(ring, ring * 1.55 + 0.012, 0.6 * smoothstep(0.66, 0.80, n3(vec3(seen * 34.0, own_ + 9.0))) * smoothstep(0.26, 0.34, r) * fine);
                ring *= (1.0 - 0.35 * smoothstep(0.62, 0.80, crypt)) * (1.0 - 0.45 * smoothstep(wide + 0.045, wide, r));
                ring = mix(ring, ring * 0.22, smoothstep(0.37, 0.455, r));                                                       // the dark rim of the ring
                ring *= 1.0 + 0.35 * max(dot(vec3(-seen, 0.0), vec3(uSun.x, -uSun.y, 0.0)), 0.0);
                vec3 white = mix(vec3(0.54, 0.505, 0.465), vec3(0.45, 0.31, 0.27), smoothstep(0.62, 0.96, rs));
                float vein = smoothstep(0.035, 0.0, abs(n3(vec3(e.xy * vec2(9.0, 16.0), own_)) - 0.5)) * smoothstep(0.55, 0.85, rs);
                white = mix(white, vec3(0.40, 0.17, 0.15), 0.16 * vein * fine);
                c = mix(white, mix(vec3(0.0025), ring, smoothstep(wide - 0.008, wide + 0.014, r)), (1.0 - smoothstep(0.455, 0.505, rs)) * front);
                c *= vTint.a * (1.0 - 0.45 * smoothstep(0.0, 0.0075, h.y - 0.0095));      // the upper lid's shade lies across it
                gloss = 0.92, shine = mix(0.022, 0.040, 1.0 - smoothstep(0.44, 0.52, rs));
            } else if (part == 6) {      // lashes
                c = hair * 0.22 + vec3(0.003), gloss = 0.25, shine = 0.015;
            } else if (part == 3) {
                c = vec3(0.17, 0.12, 0.09) * vTint.a * (1.0 - 0.25 * age), gloss = 0.45, shine = 0.03;      // (in the mouth's shade)
            } else {
                float blush = vTint.r * vPerson[3].w, lip = vTint.g, shaved = vTint.b * vPerson[2].a, x = abs(h.x);
                // The red of the lips is drawn by its outline (measures of the head at rest), not by the net's corners, which made it a jagged
                // patch: a bow above, fine corners, a rounder lower edge (the lip atlas).
                float end = min(x / 0.0246, 1.0), seam = -0.0627 - 0.0012 * end * end;
                if (part != 1 && h.z < -0.075 && x < 0.032 && h.y > -0.085 && h.y < -0.046) {
                    float above = seam + 0.0062 * pow(1.0 - end * end, 0.85) * (1.0 - 0.17 * exp(-pow(x / 0.0030, 2.0)) + 0.11 * exp(-pow((x - 0.0066) / 0.0042, 2.0)));
                    float below = seam - 0.0070 * pow(1.0 - end * end, 0.65);
                    lip = smoothstep(-0.00055, 0.00055, above - h.y) * smoothstep(-0.0011, 0.0011, h.y - below) * (1.0 - smoothstep(0.93, 1.0, x / 0.0246));
                }
                float seed = vSeed * 113.0, lips_ = smoothstep(0.30, 0.85, lip) * (part == 1 ? 0.0 : 1.0), bare = 1.0 - lips_;
                float px = length(fwidth(vOwn));                                  // how much skin one pixel covers: grain finer than that is let go, not left to sparkle
                float pores_ = 1.0 - smoothstep(0.00022, 0.00060, px), grain_ = 1.0 - smoothstep(0.00010, 0.00030, px), spots_ = 1.0 - smoothstep(0.0006, 0.0018, px), lines_ = 1.0 - smoothstep(0.0005, 0.0016, px);
                // 1: where on the face this is
                float front = smoothstep(-0.030, -0.055, h.z);
                float nose = spot(vec2(x, h.y), vec2(0.0, -0.027), vec2(0.016, 0.018)) * smoothstep(-0.070, -0.084, h.z);
                float cheek = spot(vec2(x, h.y), vec2(0.041, -0.024), vec2(0.020, 0.020)) * front;
                float brow_ = smoothstep(0.036, 0.056, h.y) * front, chin = spot(vec2(x, h.y), vec2(0.0, -0.096), vec2(0.022, 0.015)) * front;
                float socket = spot(vec2(x, h.y), vec2(0.030, 0.0095), vec2(0.017, 0.013)) * front, round_ = spot(vec2(x, h.y), vec2(0.0, -0.060), vec2(0.032, 0.018)) * front;
                float ear = smoothstep(0.070, 0.078, x), neck = smoothstep(-0.112, -0.135, h.y);
                // 2 and 3: the tone given, turned a little toward warm, neutral, cool or olive
                float tone = fract(vSeed * 7.31) * 3.0;
                vec3 under = tone < 1.0 ? mix(vec3(1.025, 1.0, 0.955), vec3(1.0), tone) : tone < 2.0 ? mix(vec3(1.0), vec3(0.990, 0.992, 1.030), tone - 1.0) : mix(vec3(0.990, 0.992, 1.030), vec3(0.975, 1.005, 0.930), tone - 2.0);
                c = skin * 0.93 * under;
                // 4: blood is nearer the top in some places, and yellow in others
                float red = clamp((0.45 + 0.9 * blush) * cheek + 0.55 * nose + 0.60 * ear + 0.30 * chin + 0.15 * round_, 0.0, 1.0);
                c *= mix(vec3(1.0), vec3(1.07, 0.80, 0.78), red * (0.70 + 0.50 * fract(vSeed * 3.7)));
                // weather on it: the nose, cheeks and forehead browner than what is under the chin and by the ears
                float burnt = clamp(0.9 * nose + 0.7 * cheek + 0.5 * brow_, 0.0, 1.0) * fract(vSeed * 5.3 + 0.2);
                c *= mix(vec3(1.0), vec3(0.84, 0.74, 0.66), burnt);
                c *= mix(vec3(1.0), vec3(1.005, 0.985, 0.915), brow_ * 0.6);
                c *= 1.0 - socket * vec3(0.09, 0.17, 0.12) * (0.55 + 0.6 * fract(vSeed * 9.1) + age);
                c *= mix(vec3(1.0), vec3(0.975, 0.975, 0.995), round_ * 0.6);
                c *= mix(vec3(1.0), vec3(1.015, 1.01, 0.99), neck);
                // 5: uneven as skin is, in redness apart from lightness
                float m1 = n3(vOwn * 85.0 + seed) - 0.5, m2 = n3(vOwn * 230.0 + seed + 11.0) - 0.5, m3 = n3(vOwn * 140.0 + seed + 23.0) - 0.5;
                c *= 1.0 + (0.07 + 0.07 * age) * m1 + 0.055 * m2;
                c *= vec3(1.0) + vec3(0.02, -0.06, -0.05) * m3 * (1.0 + age) * bare;
                float high = 0.0, rough = 0.0;                                     // height of the skin's own relief, metres
                vec3 id; float d;
                // blotches to be seen from across a yard: paler, ruddier and sallower patches some millimetres to some centimetres wide
                float b1 = n3(vOwn * 48.0 + seed + 41.0) - 0.5, b2 = n3(vOwn * 120.0 + seed + 47.0) - 0.5, b3 = n3(vOwn * 330.0 + seed + 53.0) - 0.5, b4 = n3(vOwn * 620.0 + seed + 59.0) - 0.5;
                c *= 1.0 + bare * (0.14 * b1 + 0.19 * b2 + 0.26 * b3 * spots_ + 0.20 * b4 * pores_);
                // pores and specks large enough to be seen at arm's length
                d = cells(vOwn * 640.0 + seed + 71.0, id);
                float speck = step(id.x, 0.55) * (1.0 - smoothstep(0.16, 0.40, d)) * pores_ * bare;
                c *= 1.0 - speck * (0.07 + 0.12 * id.y + 0.10 * nose + 0.06 * cheek) * vec3(0.7, 1.0, 1.05);
                high -= 0.00009 * speck * (1.0 + age);
                c *= vec3(1.0) + vec3(0.05, -0.09, -0.08) * bare * clamp(b2 * 1.6 + b3, -0.6, 0.6) * (0.5 + cheek + nose);
                // fine broken veins on the cheeks and nose, more with the years
                float vein_ = smoothstep(0.045, 0.0, abs(n3(vOwn * 420.0 + seed + 61.0) - 0.5)) * clamp(cheek + nose, 0.0, 1.0) * smoothstep(0.48, 0.70, n3(vOwn * 130.0 + seed + 67.0));
                c *= mix(vec3(1.0), vec3(1.0, 0.72, 0.72), vein_ * (0.35 + 0.65 * age) * spots_ * bare);
                // the fold from the nose to the mouth's corner, faint in the young
                vec2 fa = vec2(0.0175, -0.0345), fb = vec2(0.0315, -0.0660), fd = fb - fa, fp = vec2(x, h.y) - fa;
                float ft = clamp(dot(fp, fd) / dot(fd, fd), 0.0, 1.0), fold_ = exp(-pow(length(fp - fd * ft) / 0.0022, 2.0)) * front * (1.0 - 0.7 * ft * ft);
                c *= 1.0 - vec3(0.06, 0.11, 0.10) * fold_ * (0.6 + age) * bare, high -= 0.00022 * fold_ * (0.5 + age);
                high += (0.00030 * b3 * spots_ + 0.00016 * b4 * pores_ + 0.00045 * b2) * bare * (0.7 + age);
                // the neck: its creases lie across it, in front and at the sides, and wander a little; its grain is finer than the face's
                float nk = smoothstep(-0.112, -0.130, h.y);
                if (nk > 0.0) {
                    float wander = 0.004 * (n3(vOwn * 38.0 + seed) - 0.5) + 2.2 * x * x;
                    float l1 = exp(-pow((h.y + 0.131 - wander) / 0.0011, 2.0)), l2 = exp(-pow((h.y + 0.149 - wander * 1.3) / 0.0013, 2.0)), l3 = exp(-pow((h.y + 0.120 - wander) / 0.0007, 2.0));
                    float fold = nk * vNeck.x * (l1 + 0.8 * l2 + 0.5 * l3) * smoothstep(0.035, -0.005, h.z) * (0.6 + 0.8 * n3(vOwn * 110.0 + 3.0));
                    high -= 0.00035 * fold;
                    c *= 1.0 - 0.10 * fold;
                    high += nk * 0.00006 * vNeck.y * (n3(vOwn * 1300.0) - 0.5);
                }
                // 6: freckles, some people having none; moles, few; here and there a small blemish
                if (vPerson[3].z > 0.01) {
                    float where_ = clamp(spot(vec2(x, h.y), vec2(0.0, -0.020), vec2(0.050, 0.022)) * front + 0.45 * brow_ + 0.35 * neck, 0.0, 1.0);
                    vec3 bent = vOwn + 0.0006 * (vec3(n3(vOwn * 900.0), n3(vOwn * 900.0 + 5.0), n3(vOwn * 900.0 + 9.0)) - 0.5);
                    d = cells(bent * 370.0 + seed, id);
                    float f = step(id.x, vPerson[3].z * where_ * 0.85) * (1.0 - smoothstep(0.12 + 0.20 * id.y, 0.26 + 0.20 * id.y, d));
                    c *= mix(vec3(1.0), vec3(0.74, 0.60, 0.47), f * (0.40 + 0.50 * id.z) * mix(0.35, 1.0, spots_) * bare);
                }
                d = cells(vOwn * 62.0 + seed + 3.0, id);
                float mole = step(id.x, 0.035) * (1.0 - smoothstep(0.040 + 0.045 * id.y, 0.060 + 0.045 * id.y, d)) * bare * step(0.5, float(part != 1));
                c = mix(c, c * vec3(0.42, 0.30, 0.22), mole * (0.6 + 0.4 * id.z) * spots_), high += 0.00022 * mole * step(0.5, id.z);
                d = cells(vOwn * 120.0 + seed + 13.0, id);
                c *= mix(vec3(1.0), vec3(1.02, 0.80, 0.78), step(id.x, 0.05 * (1.0 - age)) * (1.0 - smoothstep(0.08, 0.24, d)) * 0.5 * spots_ * bare);
                // 7: the years: brown spots, and a greyer, drier skin
                float years = smoothstep(0.35, 1.0, age);
                d = cells(vOwn * 150.0 + seed + 29.0, id);
                c *= mix(vec3(1.0), vec3(0.88, 0.80, 0.72), step(id.x, 0.085 * years) * (0.4 + 0.6 * id.z) * (1.0 - smoothstep(0.08, 0.34, d + 0.25 * (n3(vOwn * 700.0) - 0.5))) * spots_ * bare);
                c = mix(c, vec3(dot(c, vec3(0.34, 0.5, 0.16))) * vec3(1.03, 0.98, 0.92), 0.10 * years);
                // 8: lines, each where the face folds, never alike on two people
                float old_ = smoothstep(0.14, 0.92, age), line_ = 0.0;
                if (old_ > 0.0 && part != 1) {
                    float wob = (n3(vOwn * 55.0 + seed) - 0.5) * 0.0050, broken = smoothstep(0.25, 0.55, n3(vOwn * 90.0 + seed + 3.0));
                    float fy = h.y + wob + 0.10 * x * x * 40.0 * 0.01;
                    line_ += (groove(fy - 0.0500 - 0.002 * fract(seed), 0.0008) + groove(fy - 0.0600, 0.0009) + 0.7 * groove(fy - 0.0705 + 0.002 * fract(seed * 3.0), 0.0008)) * smoothstep(0.050, 0.020, x) * front * broken * 0.9;
                    line_ += groove(x - 0.0058 - wob * 0.4, 0.0008) * smoothstep(0.018, 0.026, h.y) * smoothstep(0.048, 0.034, h.y) * front * step(0.35, fract(seed * 1.7));
                    vec2 eo = vec2(x - 0.0465, h.y - 0.0085);
                    float ang = atan(eo.y, eo.x), rad = length(eo);
                    line_ += (groove(ang - 0.45 + wob * 20.0, 0.10) + groove(ang + 0.02 + wob * 20.0, 0.10) + groove(ang + 0.55 - wob * 20.0, 0.11)) * smoothstep(0.003, 0.006, rad) * smoothstep(0.019, 0.010, rad) * step(0.0, eo.x) * 0.8;
                    float ux = (x - 0.031) / 0.017;
                    line_ += (groove(h.y - (-0.0035 + 0.0030 * ux * ux) + wob * 0.3, 0.0007) + 0.6 * groove(h.y - (-0.0080 + 0.0040 * ux * ux) + wob * 0.3, 0.0008)) * smoothstep(1.1, 0.5, abs(ux)) * front * 0.8;
                    vec2 na = vec2(0.0185, -0.0360), nb = vec2(0.0335, -0.0690), ab = nb - na, ap = vec2(x, h.y) - na;
                    float t = clamp(dot(ap, ab) / dot(ab, ab), 0.0, 1.0);
                    line_ += 1.3 * groove(length(ap - ab * t) + wob * 0.3, 0.0013) * (1.0 - 0.6 * t * t) * front;
                    line_ += groove(abs(fract((x + wob * 0.5) / 0.0042) - 0.5) * 0.0042, 0.0005) * spot(vec2(x, h.y), vec2(0.010, -0.050), vec2(0.014, 0.006)) * front * 0.4 * smoothstep(0.6, 0.9, age);
                    line_ += (groove(h.y + 0.150 + 0.25 * x * x * 40.0 * 0.01 + wob, 0.0012) + groove(h.y + 0.171 + wob, 0.0011)) * smoothstep(-0.02, -0.04, h.z) * 0.8;
                    line_ = min(line_, 1.4) * old_ * bare;
                }
                high -= 0.00034 * line_ * lines_, rough += 0.05 * line_, c *= 1.0 - vec3(0.10, 0.15, 0.15) * line_;
                // 9: pores, unlike from place to place: coarse on the nose, fine on the brow, hardly any by the eyes, none on the lips
                float deep = (0.000018 + 0.000034 * nose + 0.000016 * cheek + 0.000012 * chin + 0.000006 * brow_) * (1.0 - 0.75 * socket) * bare * (0.6 + 0.8 * detail) * (1.0 + 0.5 * age);
                if (pores_ > 0.0) {
                    float fine_ = mix(1500.0, 1150.0, nose);
                    d = cells(vOwn * fine_ + (n3(vOwn * 500.0) - 0.5) * 0.9 + seed, id);
                    float pit = (1.0 - smoothstep(0.12, 0.34 + 0.20 * id.y, d)) * step(0.25 - 0.20 * nose, id.x);
                    high -= deep * pit * pores_, c *= 1.0 - (0.014 + 0.022 * nose) * pit * pores_ * bare, rough += 0.03 * pit * pores_;
                }
                // 10: the grain between them
                float g1 = n3(vOwn * 2300.0 + seed) - 0.5, g2 = n3(vOwn * 900.0 + seed + 17.0) - 0.5;
                high += (0.000010 * g1 * grain_ + 0.000018 * g2 * pores_) * bare * (1.0 + age);
                c *= 1.0 + 0.045 * g1 * grain_ * bare;
                // the lips' own folds run up and down
                float ridge = n3(vec3(vOwn.x * 1500.0 + 2.0 * n3(vOwn * 300.0), vOwn.y * 180.0, vOwn.z * 500.0)) - 0.5;
                high += 0.00014 * ridge * lips_ * pores_;
                shaved *= smoothstep(-0.022, -0.050, h.y + 0.012 * (n3(vOwn * 90.0 + seed) - 0.5)) * 0.85 + 0.0;      // (no hard upper edge: it dies away up the cheek)
                if (shaved > 0.0) {      // the beard's shadow, and its points where one is near
                    c = mix(c, mix(skin, hair + vec3(0.03, 0.04, 0.055), 0.70), shaved * 0.62);
                    float dot_ = smoothstep(0.56, 0.74, n3(vOwn * 1100.0 + seed));
                    c *= 1.0 - 0.55 * shaved * mix(0.20, dot_, grain_ * 0.5 + pores_ * 0.5);
                }
                // the relief bends the light (from how the height changes across the screen)
                vec3 sx = dFdx(vAt), sy = dFdy(vAt), r1 = cross(sy, n), r2 = cross(n, sx);
                float det = dot(sx, r1), hx = dFdx(high), hy = dFdy(high);
                if (abs(det) > 1e-14) { vec3 bent_ = normalize(abs(det) * n - sign(det) * (hx * r1 + hy * r2)); n = normalize(mix(n, bent_, 0.85)); }
                // how rough: oily down the middle of the face, drier on the cheeks
                gloss = 0.33 - 0.24 * vPerson[0].a + 0.16 * b2 + 0.12 * b3 * pores_ + 0.09 * nose + 0.05 * brow_ + 0.03 * chin - 0.04 * cheek + 0.05 * socket - 0.05 * neck - rough - 0.06 * years + 0.04 * (n3(vOwn * 120.0 + seed) - 0.5);
                shine = 0.028;
                if (part == 1) {          // the lids: the margin's wet rim, the lashes that grow from it
                    float lash = smoothstep(0.08, 0.24, lip) * (1.0 - smoothstep(0.30, 0.50, lip));
                    float wetRim = smoothstep(0.36, 0.53, lip);
                    c = mix(c, mix(c, vec3(0.50, 0.24, 0.21), 0.55), wetRim);
                    c = mix(c, hair * 0.30 + vec3(0.004), lash * vPerson[4].y * (h.y > 0.0095 ? 1.0 : 0.45));
                    gloss = mix(gloss, 0.55, wetRim);
                } else if (lip > 0.0) {
                    vec3 rose = skin * mix(vec3(0.80, 0.56, 0.57), vec3(0.74, 0.43, 0.46), vPerson[3].x);      // muted, pinkish-nude
                    rose *= 0.92 + 0.16 * n3(vOwn * vec3(1100.0, 260.0, 500.0)) * fine + 0.08 * (1.0 - fine);
                    rose *= mix(0.97, 0.84, smoothstep(seam - 0.0008, seam + 0.0008, h.y));      // the upper lip lies in its own shade
                    c = mix(c, rose, 0.92 * lip), gloss = mix(gloss, 0.36, lip);
                    c *= 1.0 - 0.50 * exp(-pow((h.y - seam) / 0.00075, 2.0)) * smoothstep(0.30, 0.80, lip) * (1.0 - smoothstep(0.022, 0.027, x));      // where they part
                }
                if (part == 0 && h.z < -0.045 && h.y > 0.008 && h.y < 0.052) {      // the brows: hairs that run outward, thick at their beginning, thinning to the tail
                    // each person's own: how long, how far apart, how high, how arched and where, tail up or down, how heavy
                    float pick = dot(vPerson[0].rgb, vec3(97.1, 161.3, 233.9)) + dot(vPerson[2].rgb, vec3(123.7, 71.9, 41.3)) + 37.7 * vPerson[3].x;
                    vec4 q = fract(sin(pick + vec4(0.0, 1.9, 4.1, 6.3)) * 437.585), w_ = fract(sin(pick * 1.37 + vec4(2.7, 5.2, 7.9, 9.4)) * 251.317);
                    float s = (x - mix(0.0292, 0.0352, q.y)) / (0.0245 * mix(0.82, 1.15, q.x)), peak = mix(-0.20, 0.70, w_.x);
                    float man = step(0.001, vPerson[2].a);      // (after the reference sheets: a man's low, thick and nearly straight; a woman's finer and gently arched)
                    float arch = 0.0224 - 0.0006 * man + mix(-0.0018, 0.0018, q.z) + mix(0.0008, mix(0.0054, 0.0036, man), q.w) * (1.0 - pow((s - peak) / 1.25, 2.0)) + mix(-0.0018, 0.0018, w_.y) * s;
                    float thick = mix(0.0022, 0.0046, vPerson[1].a) * mix(mix(0.65, 1.10, w_.z), mix(0.90, 1.60, w_.z), man) * (1.0 - mix(0.30, 0.82, w_.w) * smoothstep(-0.2, 1.0, s));
                    float d = h.y - arch, body = (1.0 - smoothstep(thick * 0.45, thick * 1.15, abs(d))) * (1.0 - smoothstep(0.78, 1.05, abs(s))) * smoothstep(-1.05, -0.55, s);
                    float hairs = n3(vec3((x + d * 0.9) * 340.0, (d - (x - 0.030) * (0.55 - 0.60 * s)) * 2300.0, 2.0));
                    c = mix(c, hair * mix(0.80, 0.55, man) * vec3(1.14, 0.98, 0.82), body * mix(0.72 + 0.12 * man, smoothstep(0.30, 0.64, hairs) * 1.20, fine) * (0.68 + 0.32 * vPerson[1].a) * (0.65 + 0.70 * n3(vOwn * 260.0 + seed)));
                }
                c *= vTint.a;
                through = 0.0;
            }
        } else if (m == 13) {        // skin: blood under it, and a little fat upon it
            float a = n3(vOwn * 420.0), b = n3(vOwn * 130.0 + 5.0); c *= vec3(0.95, 0.93, 0.92) + vec3(0.08, 0.12, 0.13) * a * (0.6 + 0.8 * b); gloss = 0.20 + 0.12 * b, shine = 0.028; through = 0.12;
        }
        else if (m == 16 || m == 22) { c *= 0.82 + 0.36 * n3(q * 7.0); through = 0.10; if (m == 16) {   // hair: fine strands that run down from the crown, and across above a lip; too fine to see, they are only a soft sheen
            float fine = 1.0 - smoothstep(1.0, 4.5, length(vAt - uHead)), x = abs(vUv.x);
            bool lip = vUv.y > 0.040 && vUv.y < 0.072 && x < 0.036 && vOwn.z < -0.070;
            vec3 g = lip ? vec3(x * 160.0, (vUv.y - 0.22 * x) * 1500.0, vOwn.z * 400.0) : vec3(vUv.x * 1100.0 + 3.0 * n3(vOwn * 40.0), vUv.y * 70.0, vOwn.z * 500.0);
            float s = n3(g) * 0.65 + n3(g * vec3(2.3, 2.0, 2.3) + 7.0) * 0.35;
            c *= mix(1.0, 0.45 + 1.10 * smoothstep(0.22, 0.80, s), fine) * (0.85 + 0.30 * n3(vOwn * 55.0)), gloss = 0.20 + 0.14 * s * fine, shine = 0.045; } }   // hair, fleece
        else if (m == 17) { glow = c * (0.8 + 2.2 * uNight); }       // a small cold light in an engine
        else if (m == 20) {          // the fortress and the great pillars, all stone and distance
            vec3 r = vOwn * 0.021; float a = n3(r), b = n3(r * vec3(4.0, 1.3, 4.0) + 9.0), d = n3(r * 9.0);
            c *= 0.52 + 0.45 * a + 0.38 * b + 0.22 * d;
            if (vWhat.y == 0) { vec2 s = vec2(vUv.x, vUv.y) / vec2(11.0, 17.0); vec2 e = abs(fract(s) - 0.5); float r1 = hash1(floor(s) + vSeed); float win = step(e.x, 0.10) * step(e.y, 0.20) * clamp(1.0 - 2.0 * fwidth(s.y), 0.0, 1.0); c *= 1.0 - 0.55 * win; glow = vec3(1.0, 0.60, 0.28) * win * step(0.62, r1) * uNight * 0.9; glow += vec3(1.0, 0.60, 0.28) * uNight * 0.012 * step(0.0, vOwn.y); }
        } else if (m == 21 || m == 23) { gloss = 0.95, shine = 0.045; }          // glass
        else c *= 0.90 + 0.20 * n3(q * 4.0);
    }
    float wet = uWet * (0.4 + 0.6 * max(n.y, 0.0));
    if (m != 6 && m != 11) c *= 1.0 - 0.38 * wet * (1.0 - gloss), gloss = max(gloss, 0.55 * wet), shine = max(shine, 0.05 * wet);
    float sun = m == 20 ? 1.0 : sunAt(vAt, m == 6 ? n * 0.4 : flatN), lit = max(dot(n, uSun), 0.0);
    if (m != 6) lit *= smoothstep(-0.12, 0.10, dot(flatN, uSun));      // (no bump is lit where its wall is not)
    if (m == 20) lit = lit * 0.85 + 0.05;
    vec3 blood = m == 13 || (m == 26 && vWhat.y < 3) || (m == 26 && vWhat.y == 4) ? vec3(0.22, 0.060, 0.034) * (smoothstep(-0.40, 0.45, dot(n, uSun)) - smoothstep(-0.05, 0.60, dot(n, uSun))) : vec3(0.0);
    if (m == 6) lit = mix(lit, 0.5 + 0.5 * dot(n, uSun), 0.45);
    vec3 light = skyLight(n, open_ * (m == 6 ? 0.95 : 1.0)) + uSunColour * ((lit + blood) * sun * mix(1.0, open_, 0.4)) + lampsAt(vAt, n);
    vec3 o = c * light;
    if (m == 23) o = drink(v, flatN, sun, skyLight(vec3(0.0, 1.0, 0.0), 1.0) + uSunColour * 0.35 * sun);
    if (m == 26 && vThin > 0.0) o += c * vec3(0.85, 0.22, 0.12) * uSunColour * (vThin * (0.55 * pow(max(dot(-v, uSun), 0.0), 3.0) + 0.25 * max(dot(-n, uSun), 0.0)) * open_);      // light through the thin of an ear, a nostril, a lid
    if (through > 0.0) { float b = max(dot(-n, uSun), 0.0) + 0.6 * pow(max(dot(-v, uSun), 0.0), 3.0); o += c * vec3(1.05, 1.15, 0.55) * uSunColour * (b * sun * through * open_); }
    if (gloss > 0.02) {
        vec3 r = reflect(-v, n);
        float f = shine + (1.0 - shine) * pow(1.0 - max(dot(n, v), 0.0), 5.0), e = exp2(2.0 + 8.0 * gloss), s = pow(max(dot(normalize(uSun + v), n), 0.0), e) * (e + 8.0) / 25.0;
        vec3 sky = r.y > 0.0 ? mix(mix(uLow, uHigh, 0.5) * 0.8, overSky(r), gloss) : uLow * 0.25;
        o = o * (1.0 - f * gloss) + (sky * open_ * f * gloss + uSunColour * min(s, 12.0) * sun * f * 0.8) * (m == 9 || m == 15 ? 0.4 + c * 3.0 : vec3(1.0));
    }
    if (uView > 0) {
        vec3 d = vec3(0.5);
        float key = 0.35 + 0.65 * max(dot(n, normalize(-v + vec3(0.0, 0.6, 0.0))), 0.0) ;
        if (uView == 1) d = n * 0.5 + 0.5;                                                                          // normals
        else if (uView == 2) d = vec3(fract(vUv * 40.0), 0.3) * (mod(floor(vUv.x * 40.0) + floor(vUv.y * 40.0), 2.0) < 1.0 ? 1.0 : 0.55);      // the sheet's coordinates
        else if (uView == 3) { float t = clamp(vMoved / 0.02, 0.0, 1.0); d = mix(mix(vec3(0.05, 0.10, 0.45), vec3(0.10, 0.75, 0.35), smoothstep(0.0, 0.5, t)), vec3(0.95, 0.25, 0.05), smoothstep(0.5, 1.0, t)) * key; }
        else if (uView == 4) {      // stretched or pressed: the area a pixel covers now, against what it covered in the net before any shape
            float now = length(cross(dFdx(vAt), dFdy(vAt))), was = length(cross(dFdx(vOwn), dFdy(vOwn))), t = clamp(log2(max(now, 1e-12) / max(was, 1e-12)) * 0.7, -1.0, 1.0);
            d = (t > 0.0 ? mix(vec3(0.55), vec3(0.95, 0.15, 0.05), t) : mix(vec3(0.55), vec3(0.05, 0.25, 0.95), -t)) * key; }
        else if (uView == 5) d = (0.25 + 0.70 * fract(float(gl_PrimitiveID) * vec3(0.1031, 0.2973, 0.4519))) * key;      // how thick the triangles lie
        else if (uView == 6) d = pow(max(c, 0.0), vec3(0.4545));                                                    // the colour of the thing itself
        else if (uView == 7) d = vec3(1.0 - gloss);                                                                 // roughness
        else if (uView == 8) d = vec3(shine * 12.0);                                                                // shine
        else if (uView == 9) d = vec3(clamp(vThin, 0.0, 1.0), 0.15, 0.15) + blood * 3.0;                             // light within the skin
        else d = vec3(0.05, 0.08, 0.05);                                                                             // lines over the shaded
        fragColour = vec4(d, alpha);
        return;
    }
    o = fogged(o + glow, vAt);
    fragColour = vec4(film(o), alpha);
}
)";
inline constexpr const char* kThingShadeFrag = R"(
in vec2 vUv;
in vec3 vAt;
flat in ivec2 vWhat;
flat in vec3 vMore;
uniform sampler2DArray uLeaves;
void main() {
    if (abs(vMore.x) < 0.999) { float g = dith(gl_FragCoord.xy); if (vMore.x >= 0.0 ? g >= vMore.x : g < -vMore.x) discard; }
    if (vWhat.x == 6 && texture(uLeaves, vec3(vUv, float(vWhat.y))).a < 0.42) discard;
}
)";

// ---- the ground, and the sea over it ----
inline constexpr const char* kLandVert = R"(
layout(location = 0) in vec2 aAt;          // 0 .. 64; below 0: the skirt
layout(location = 1) in float aSkirt;
layout(location = 5) in vec4 iTile;        // its corner from the camera (x, z), its side, its layer
layout(location = 6) in vec4 iMore;        // where its going over begins and ends; its parent's layer; which quarter of it
uniform sampler2DArray uHeights;
out vec3 vAt;
out vec3 vPlace;       // in the tile, and its layer
out vec3 vOver;        // in the parent, and that one's layer
out float vMorph, vHeight;
#ifdef SEA
uniform float uWaves;
#endif
float high(ivec2 q) { return texelFetch(uHeights, ivec3(clamp(q, 0, 64), int(iTile.w)), 0).r; }
void main() {
    vec2 q = aAt;
    vec2 xz = iTile.xy + q / 64.0 * iTile.z;
    float h = high(ivec2(q)), d = length(vec3(xz.x, uOrg.y - h > 60.0 ? (uOrg.y - 40.0) : 0.0, xz.y));
    float m = smoothstep(iMore.x, iMore.y, length(xz));
    if (iMore.z < 0.0) m = 0.0;
    ivec2 i = ivec2(q), odd = i & 1;
    if (m > 0.0) {       // toward its parent's ground, just as that one has it
        ivec2 o = ivec2(int(iMore.w) & 1, int(iMore.w) >> 1) * 32;
        int k = int(iMore.z);
        h = mix(h, 0.5 * (texelFetch(uHeights, ivec3(o + (i - odd) / 2, k), 0).r + texelFetch(uHeights, ivec3(o + (i + odd) / 2, k), 0).r), m);
    }
    vPlace = vec3(q / 64.0, iTile.w), vMorph = m, vHeight = h;
    vOver = vec3((vec2(float(int(iMore.w) & 1), float(int(iMore.w) >> 1)) + q / 64.0) * 0.5, iMore.z);
#ifdef SEA
    vec2 w = xz + uOrg.xz;
    float deep = smoothstep(1.2, 9.0, -h) * exp(-length(xz) / 700.0);
    float y = uWaves * deep * (0.20 * sin(w.y * W(0.105) * 6.2831853 + w.x * W(0.021) * 6.2831853 - uTime * 1.5) + 0.13 * sin(w.y * W(0.168) * 6.2831853 - w.x * W(0.074) * 6.2831853 - uTime * 2.1) + 0.07 * sin(w.x * W(0.262) * 6.2831853 + w.y * W(0.18) * 6.2831853 + uTime * 2.7));
    vAt = vec3(xz.x, y - uOrg.y, xz.y);
#else
    vAt = vec3(xz.x, h - uOrg.y - aSkirt * iTile.z * 0.03, xz.y);
#endif
    gl_Position = uProj * vec4(vAt - uHead, 1.0);
}
)";
inline constexpr const char* kLandFrag = R"(
in vec3 vAt, vPlace, vOver;
in float vMorph, vHeight;
uniform sampler2DArray uHeights, uTint, uMask;
out vec4 fragColour;
vec3 wide(vec3 p) { return vec3((p.xy * 127.0 + 0.5) / 128.0, p.z); }
vec3 fine(vec3 p) { return vec3((p.xy * 64.0 + 0.5) / 65.0, p.z); }
void main() {
    vec3 n = texture(uHeights, fine(vPlace)).yzw;
    vec4 t = texture(uTint, wide(vPlace)), k = texture(uMask, wide(vPlace));
    if (vMorph > 0.0) n = mix(n, texture(uHeights, fine(vOver)).yzw, vMorph), t = mix(t, texture(uTint, wide(vOver)), vMorph), k = mix(k, texture(uMask, wide(vOver)), vMorph);
    n = normalize(n);
    vec3 c = t.rgb * t.rgb, v = normalize(uHead - vAt);
    float l = length(vAt - uHead);
    vec2 w = vAt.xz + uOrg.xz;
    float road = k.r, crop = k.g, sand = k.b, bloom = k.a, y = vAt.y + uOrg.y;
    float a = n2(w * W(0.31)), b = n2(w * W(1.9)), d = n2(w * W(9.0)), e = n2(w * W(31.0));
    // rock where it is steep, in layers
    float steep = smoothstep(0.80, 0.62, n.y + 0.10 * (a - 0.5));
    float ledge = n3(vec3(w * W(0.12), y * 1.1)), chalk = n3(vec3(w.x * W(0.5), y * 3.2, w.y * W(0.5)));
    vec3 side = vec3(w.x, y, w.y) / 4.0, rk = abs(n); rk.y = 0.0; rk /= max(rk.x + rk.z, 1e-3);
    vec4 r1 = texture(uRelief, vec3(side.zy, 4.0)), r2 = texture(uRelief, vec3(side.xy, 4.0));
    vec3 rock = mix(vec3(0.225, 0.200, 0.160), vec3(0.36, 0.325, 0.262), ledge) * (0.72 + 0.5 * chalk) * (texture(uStuff, vec3(side.zy, 4.0)).rgb * rk.x + texture(uStuff, vec3(side.xy, 4.0)).rgb * rk.z) * 2.0;
    float grassy = (1.0 - road) * (1.0 - sand) * (1.0 - steep);
    c *= mix(1.0, 0.80 + 0.36 * b, 0.9 * grassy + 0.55 * road) * (0.85 + 0.30 * a);
    // earth, turf or sand; each laid on twice, askew and at another size, so that the squares cannot be made out
    float bare = clamp(max(road, 0.55 * crop) + 0.8 * smoothstep(0.62, 0.72, b * 0.6 + d * 0.4) * grassy, 0.0, 1.0), beach = clamp(sand - road, 0.0, 1.0), mingle = smoothstep(0.40, 0.60, n2(w * W(0.43) + 17.0));
    vec2 w1 = w * 0.5, w2 = vec2(dot(w, vec2(W(0.271), W(0.163))), dot(w, vec2(-W(0.163), W(0.271)))), w3 = vec2(dot(w, vec2(W(0.047), -W(0.029))), dot(w, vec2(W(0.029), W(0.047))));
    vec3 kinds = vec3(bare * (1.0 - beach), (1.0 - bare) * (1.0 - beach), beach), made = vec3(0.0), broad = vec3(0.0); vec4 lean = vec4(0.0), lean2 = vec4(0.0);
    vec2 g1x = dFdx(w1), g1y = dFdy(w1), g2x = dFdx(w2), g2y = dFdy(w2), g3x = dFdx(w3), g3y = dFdy(w3);
    for (int q = 0; q < 3; ++q) if (kinds[q] > 0.01) {
        float s = float(13 + q);
        made += kinds[q] * mix(textureGrad(uStuff, vec3(w1, s), g1x, g1y).rgb, textureGrad(uStuff, vec3(w2, s), g2x, g2y).rgb, mingle), broad += kinds[q] * textureGrad(uStuff, vec3(w3, s), g3x, g3y).rgb;
        lean += kinds[q] * textureGrad(uRelief, vec3(w1, s), g1x, g1y), lean2 += kinds[q] * textureGrad(uRelief, vec3(w2, s), g2x, g2y);
    }
    c *= mix(made * 2.0 * mix(vec3(1.0), broad * 2.0, 0.45), vec3(1.0), steep);
    vec2 l1 = lean.xy * 2.0 - 1.0 - 1.0 / 255.0, l2 = lean2.xy * 2.0 - 1.0 - 1.0 / 255.0; l2 = vec2(l2.x * 0.857 - l2.y * 0.515, l2.x * 0.515 + l2.y * 0.857);
    vec2 tilt = mix(l1, l2, mingle) * (1.0 - steep);
    // flowers further off than those that stand there one by one: a breath of their colours
    if (bloom > 0.02) {
        float p = smoothstep(0.50, 0.68, n2(w * W(0.055) + 7.0) * 0.7 + b * 0.3), q = smoothstep(0.52, 0.70, n2(w * W(0.043) + 31.0) * 0.7 + b * 0.3), r = smoothstep(0.50, 0.66, n2(w * W(0.071) + 53.0) * 0.6 + b * 0.4), far_ = 0.35 + 0.65 * smoothstep(30.0, 110.0, l);
        c = mix(c, vec3(0.42, 0.045, 0.022), 0.27 * p * bloom * far_), c = mix(c, vec3(0.44, 0.42, 0.36), 0.20 * q * bloom * far_), c = mix(c, vec3(0.12, 0.13, 0.34), 0.26 * r * (1.0 - p) * bloom * far_);
    }
    c = mix(c, rock, steep);
    float gloss = 0.0, open_ = mix(1.0, 0.80 + 0.2 * b, grassy);
    // puddles in the ruts; more of them when it has rained
    float low = smoothstep(0.50 - 0.10 * uWet, 0.44 - 0.10 * uWet, a * 0.55 + n2(w * W(0.9) + 3.0) * 0.45) * smoothstep(0.55, 0.85, road) * smoothstep(0.985, 0.997, n.y);
    float damp = max(uWet, 0.8 * smoothstep(0.62, 0.45, a * 0.55 + n2(w * W(0.9) + 3.0) * 0.45) * road);
    if (y < 0.55) damp = max(damp, smoothstep(0.55, 0.1, y));
    c *= 1.0 - 0.50 * damp * (1.0 - 0.6 * grassy);
    vec3 bump = normalize(n + vec3(n2(w * W(3.1) + 11.0) - 0.5, 0.0, n2(w * W(3.1) + 40.0) - 0.5) * 0.35 * (1.0 - low) * exp(-l / 60.0) + vec3(tilt.x, 0.0, tilt.y) * 1.15 * (1.0 - low) + steep * vec3((r2.x * 2.0 - 1.0) * rk.z, ((r1.y + r2.y) - 1.0) * 0.5, (r1.x * 2.0 - 1.0) * rk.x));
    float sun = sunAt(vAt, n), lit = max(dot(bump, uSun), 0.0);
    lit = mix(lit, 0.75 * lit + 0.22 * max(uSun.y + 0.25, 0.0), grassy);
    vec3 o = c * (skyLight(bump, open_) + uSunColour * lit * sun + lampsAt(vAt, bump));
    o += c * vec3(1.0, 1.1, 0.5) * uSunColour * grassy * 0.35 * pow(max(dot(-v, uSun), 0.0), 3.0) * sun;
    if (low > 0.01 || damp > 0.3) {
        vec3 m = low > 0.01 ? normalize(vec3(0.0, 1.0, 0.0) + 0.012 * vec3(n3l(vec3(w * 2.0, uTime * 0.8)) - 0.5, 0.0, n3l(vec3(w * 2.0 + 9.0, uTime * 0.8)) - 0.5)) : bump;
        vec3 r = reflect(-v, m); r.y = abs(r.y);
        float f = 0.02 + 0.98 * pow(1.0 - max(dot(m, v), 0.0), 5.0);
        o = mix(o, mix(vec3(0.030, 0.024, 0.017) * (uLow + uHigh), overSky(normalize(r)), clamp(f * 1.25, 0.0, 1.0)), low);
        o += uSunColour * sun * (1.0 - low) * smoothstep(0.3, 1.0, damp) * (0.5 * road + 0.5 * sand + 0.08) * 0.25 * pow(max(dot(normalize(uSun + v), bump), 0.0), 40.0);
    }
    fragColour = vec4(film(fogged(o, vAt)), 1.0);
}
)";
inline constexpr const char* kSeaFrag = R"(
in vec3 vAt;
#ifdef POND
in vec2 vRim;
#else
in vec3 vPlace, vOver;
in float vMorph, vHeight;
uniform sampler2DArray uHeights;
#endif
uniform sampler2D uScene, uDeep;         // what has been drawn, and how far off it is
uniform vec2 uSize;
uniform float uNear, uReversed;
out vec4 fragColour;
float farOf(vec2 uv) { float z = texture(uDeep, uv).r; return uReversed > 0.5 ? uNear / max(z, 1e-7) : uNear / max(1.0 - z, 1e-7); }
void main() {
#ifdef POND
    float deep = 1.2 * clamp(1.0 - dot(vRim, vRim), 0.0, 1.0) + 0.1, open_ = 0.0;
#else
    vec2 q = (vPlace.xy * 64.0 + 0.5) / 65.0;
    float ground = texture(uHeights, vec3(q, vPlace.z)).r;
    if (vMorph > 0.0) ground = mix(ground, texture(uHeights, vec3((vOver.xy * 64.0 + 0.5) / 65.0, vOver.z)).r, vMorph);
    float deep = -ground, open_ = smoothstep(1.4, 7.0, deep);
    if (deep < -0.6) discard;
#endif
    vec2 w = vAt.xz + uOrg.xz;
    vec3 toEye = uHead - vAt;
    float l = length(toEye);
    vec3 v = toEye / l;
    // three trains of ripples, the small ones gone where they would be less than a pixel (the noise's own smaller pictures see to it)
    float t = uTime;
    vec2 g = vec2(0.0);
    g += (vec2(n3(vec3(w * W(0.33) + vec2(0.0, -t * 0.22), t * 0.10)), n3(vec3(w * W(0.33) + vec2(23.0, -t * 0.22), t * 0.10))) - 0.5) * mix(0.10, 0.42, open_);
    g += (vec2(n3(vec3(w * W(1.3) + vec2(t * 0.16, -t * 0.45), t * 0.30)), n3(vec3(w * W(1.3) + vec2(17.0, -t * 0.45), t * 0.30))) - 0.5) * mix(0.10, 0.36, open_);
    g += (vec2(n3(vec3(w * W(4.7) + vec2(-t * 0.4, -t * 0.8), t * 0.7)), n3(vec3(w * W(4.7) + vec2(31.0, -t * 0.8), t * 0.7))) - 0.5) * mix(0.05, 0.22, open_);
    if (uWet > 0.5) g += (vec2(n3(vec3(w * 9.0, t * 5.0)), n3(vec3(w * 9.0 + 20.0, t * 5.0))) - 0.5) * 0.10 * (uWet - 0.5);
    g *= 0.55 * mix(1.0, 0.35, smoothstep(200.0, 2500.0, l));
    vec3 n = normalize(vec3(g.x, 1.0, g.y));
    float f = 0.02 + 0.98 * pow(1.0 - max(dot(n, v), 0.0), 5.0);
    f = mix(f, min(f, 0.72), smoothstep(100.0, 1500.0, l) * open_);         // (a rough sea far off never mirrors all of it)
    vec2 uv = gl_FragCoord.xy / uSize;
    // through it: the bed, and what stands in it
    vec2 bent = uv + g * 0.05 * clamp(deep, 0.0, 1.5) / (1.0 + 0.1 * l);
    float own = l, behind = farOf(bent);
    vec4 clip = uProj * vec4(vAt - uHead, 1.0);
    if (behind < clip.w) bent = uv, behind = farOf(uv);
    float path = max(behind - clip.w, 0.0) * l / clip.w;
    vec3 bed = unfilm(texture(uScene, bent).rgb), thick = exp(-path * mix(vec3(0.75, 0.34, 0.30), vec3(0.42, 0.13, 0.10), open_));
    float sun = cloudShade(vAt);
    vec3 body = mix(vec3(0.030, 0.034, 0.018), vec3(0.012, 0.045, 0.050), open_) * (skyLight(vec3(0.0, 1.0, 0.0), 1.0) + uSunColour * max(uSun.y, 0.0) * 0.6 * sun);
    vec3 under = bed * thick + body * (1.0 - thick);
    // over it: the sky, and what stands on the shore, as far as the picture has it
    vec3 r = reflect(-v, n);
    r = normalize(vec3(r.x, max(r.y, 0.02 + 0.03 * open_), r.z));
    vec3 mirror = overSky(r);
    float hit = 0.0; vec3 got = vec3(0.0);
    float step_ = 0.35 + 0.02 * l, s = step_ * (0.6 + 0.8 * dith(gl_FragCoord.xy));
    if (l < 1500.0) for (int k = 0; k < 26; ++k) {
        vec4 p = uProj * vec4(vAt - uHead + r * s, 1.0);
        if (p.w < 0.05) break;
        vec2 at = p.xy / p.w * 0.5 + 0.5;
        if (at.x < 0.0 || at.x > 1.0 || at.y < 0.0 || at.y > 1.0) break;
        float z = farOf(at);
        if (z < p.w && z > p.w - step_ * 2.5 - 0.5) { vec2 rim = smoothstep(vec2(0.0), vec2(0.08), at) * smoothstep(vec2(0.0), vec2(0.08), 1.0 - at); hit = rim.x * rim.y, got = unfilm(texture(uScene, at).rgb); break; }
        s += step_, step_ *= 1.22;
    }
    mirror = mix(mirror, got, hit);
    vec3 h = normalize(uSun + v);
    float wideness = mix(0.004, 0.030, open_) + 0.00001 * l, nh = max(dot(n, h), 0.0), sp = exp((nh * nh - 1.0) / max(nh * nh * wideness, 1e-5)) / (wideness * 14.0);
    vec3 o = mix(under, mirror, f) + uSunColour * min(sp, 14.0) * f * sun * (1.0 - hit) * 0.55;
    // foam: where a wave ends on the shore, and on the backs of a few
    float shore = smoothstep(0.0, 0.12, deep) * smoothstep(0.95, 0.10, deep), lap = 0.5 + 0.5 * sin(deep * 7.0 - t * 1.1 + 5.0 * n2(w * W(0.07)));
#ifndef POND
    float salt = smoothstep(1.2, 2.6, abs(texture(uHeights, vec3(clamp(q + vec2(0.0, 0.08), 0.0, 1.0), vPlace.z)).r));
    float foam = shore * smoothstep(0.52, 0.72, lap * 0.45 + 0.55 * n2(w * W(2.1) + vec2(0.0, t * 0.2))) * salt;
    foam += open_ * smoothstep(0.735, 0.80, n2(w * W(0.21) + vec2(t * 0.05, -t * 0.25)) * 0.55 + n2(w * W(1.7)) * 0.45) * 0.55 * exp(-l / 900.0);
    o = mix(o, vec3(0.62, 0.63, 0.60) * (skyLight(vec3(0.0, 1.0, 0.0), 1.0) + uSunColour * max(uSun.y, 0.05) * sun), clamp(foam, 0.0, 0.85));
#endif
    o += lampsAt(vAt, n) * 0.05;
    float edge = smoothstep(0.0, 0.05, deep);
    fragColour = vec4(film(fogged(o, vAt)), edge);
}
)";
inline constexpr const char* kPondVert = R"(
uniform vec4 uPond;      // from the camera, and how wide
out vec3 vAt;
out vec2 vRim;
void main() {
    float a = 6.2831853 * float((gl_VertexID + 1) / 2 + gl_InstanceID) / 48.0;
    int c = gl_VertexID % 3, k = gl_VertexID / 3 + (c == 2 ? 1 : 0);
    a = 6.2831853 * float(k) / 48.0;
    vRim = c == 0 ? vec2(0.0) : vec2(cos(a), sin(a));
    vAt = uPond.xyz + vec3(vRim.x, 0.0, vRim.y) * uPond.w;
    gl_Position = uProj * vec4(vAt - uHead, 1.0);
}
)";

// ---- grass, ears, flowers near by ----
inline constexpr const char* kGrassVert = R"(
layout(location = 5) in vec4 iAt;          // in its square; how tall
layout(location = 6) in vec4 iTint;        // and its place in the row of those that go first
layout(location = 7) in uvec4 iKind;       // picture, turn, width, how it bends
uniform vec3 uCorner;
uniform vec4 uGrass;       // full to here, none from here; everything's size
uniform float uWind;
out vec3 vAt;
out vec2 vUv;
out vec3 vTint;
flat out float vLayer;
out float vUp;
void main() {
    vec3 at = uCorner + iAt.xyz;
    float d = length(at.xz), keep_ = 1.0 - smoothstep(uGrass.x, uGrass.y, d);
    keep_ = keep_ * keep_ * 1.0;
    float grown = smoothstep(0.0, 0.10, keep_ * 1.10 - iTint.a);      // the last in the row go first, and each sinks away rather than vanish
    int q = gl_VertexID / 6, c = gl_VertexID % 6;
    vec2 e = vec2(c == 1 || c == 2 || c == 4 ? 1.0 : 0.0, c == 2 || c == 4 || c == 5 ? 1.0 : 0.0);
    float a = float(iKind.y) / 255.0 * 6.2831853 + float(q) * 1.0471976, tall = iAt.w * grown, half_ = iAt.w * float(iKind.z) / 128.0 * 0.5 * (1.0 + 0.5 * (1.0 - keep_)) * min(grown * 3.0, 1.0);
    vec2 w = at.xz + uOrg.xz, way = vec2(cos(a), sin(a));
    float gust = 0.5 + 0.5 * sin(uTime * 0.9 - w.x * W(0.026) * 6.2831853 + w.y * W(0.011) * 6.2831853 + 2.0 * sin(w.y * W(0.017) * 6.2831853)), f = sin(uTime * 2.3 + w.x * 1.7 + w.y * 0.9 + float(iKind.y));
    vec2 lean = vec2(0.85, 0.35) * uWind * (0.10 + 0.22 * gust + 0.05 * f) * float(iKind.w) / 128.0 * iAt.w * e.y * e.y;
    float under = length(at.xz) < 1.2 ? 1.0 : 1.0;
    vAt = at + vec3(way.x * (e.x * 2.0 - 1.0) * half_ + lean.x, e.y * tall * under - 0.02 - dot(lean, lean) * 0.4, way.y * (e.x * 2.0 - 1.0) * half_ + lean.y);
    vUv = vec2(e.x, 1.0 - e.y), vLayer = float(iKind.x), vTint = iTint.rgb * iTint.rgb, vUp = e.y;
    gl_Position = grown <= 0.0 ? vec4(0.0, 0.0, -2.0, 1.0) : uProj * vec4(vAt - uHead, 1.0);
}
)";
inline constexpr const char* kGrassFrag = R"(
in vec3 vAt;
in vec2 vUv;
in vec3 vTint;
flat in float vLayer;
in float vUp;
uniform sampler2DArray uLeaves;
out vec4 fragColour;
void main() {
    vec4 t = texture(uLeaves, vec3(vUv, vLayer));
    float alpha = clamp((t.a - 0.36) / max(fwidth(t.a), 0.02) + 0.5, 0.0, 1.0);
    if (alpha < 0.02) discard;
    vec3 v = normalize(uHead - vAt), c = t.rgb * t.rgb * 2.0 * vTint;
    float sun = sunAt(vAt, vec3(0.0, 0.6, 0.0)), up = 0.38 + 0.62 * vUp;
    vec3 o = c * (skyLight(vec3(0.0, 1.0, 0.0), up) + uSunColour * sun * up * (0.30 + 0.45 * max(uSun.y, 0.0)) + lampsAt(vAt, vec3(0.0, 1.0, 0.0)));
    o += c * vec3(1.10, 1.12, 0.60) * uSunColour * sun * vUp * (0.16 + 0.60 * pow(max(dot(-v, uSun), 0.0), 3.0));
    fragColour = vec4(film(fogged(o, vAt)), alpha);
}
)";

// ---- the sky ----
inline constexpr const char* kWholeVert = "out vec2 vAt;\nvoid main() { vAt = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2) * 2.0 - 1.0; gl_Position = vec4(vAt, FAR_Z, 1.0); }\n";
inline constexpr const char* kSkyFrag = R"(
in vec2 vAt;
uniform mat3 uRays;
uniform vec3 uMoon, uPole;
uniform float uWheel, uSunIs;
out vec4 fragColour;
vec3 milkyWay(vec3 d) {
    float b = dot(d, normalize(vec3(0.31, 0.62, -0.72))), band = exp(-b * b * 40.0);
    if (band < 0.01) return vec3(0.0);
    float clumps = n3l(d * 6.0 + 9.0) * 0.5 + n3l(d * 13.0) * 0.3 + n3l(d * 29.0) * 0.2, grain = n3l(d * 90.0) * 0.6 + n3l(d * 210.0) * 0.4;
    return vec3(0.78, 0.82, 1.0) * band * (0.25 + 1.0 * clumps * clumps) * (0.7 + 0.6 * grain) * (1.0 - 0.55 * exp(-b * b * 700.0) * smoothstep(0.35, 0.70, n3l(d * 18.0 + 3.0)));
}
void main() {
    vec3 d = normalize(uRays * vec3(vAt, 1.0)), c = skyAt(d);
    c += uSunColour * smoothstep(0.99994, 0.99998, dot(d, uSun)) * 14.0 * uSunIs;
    if (uNight > 0.35) {
        vec3 ds = d * cos(uWheel) - cross(uPole, d) * sin(uWheel) + uPole * (dot(uPole, d) * (1.0 - cos(uWheel)));
        c += milkyWay(ds) * 0.055 * smoothstep(0.45, 1.0, uNight) * smoothstep(0.03, 0.35, d.y);
        vec3 q = ds * 210.0, cell = floor(q);
        float r = fract(sin(dot(cell, vec3(127.1, 311.7, 74.7))) * 43758.5453), px = length(fwidth(d)) * 0.7, size = max(0.00055, px);
        if (r > 0.985) {
            vec3 o = fract(sin(vec3(dot(cell, vec3(12.9, 78.2, 37.7)), dot(cell, vec3(93.9, 67.3, 11.1)), dot(cell, vec3(45.1, 23.4, 98.7)))) * 43758.5453);
            float off = length(normalize(cell + 0.3 + 0.4 * o) - ds) / size;
            c += mix(vec3(0.7, 0.8, 1.0), vec3(1.0, 0.85, 0.7), o.x) * exp(-off * off * 1.6) * (0.25 + 1.6 * pow((r - 0.985) / 0.015, 6.0)) * min(0.0009 / size, 1.4) * smoothstep(0.4, 0.95, uNight) * smoothstep(0.04, 0.3, d.y);
        }
        float am = length(d - uMoon) / 0.0125;
        if (am < 1.05) {
            vec3 mx = normalize(cross(vec3(0.0, 1.0, 0.0), uMoon)), my = cross(uMoon, mx);
            vec2 p = vec2(dot(d - uMoon, mx), dot(d - uMoon, my)) / 0.0125;
            vec3 n = vec3(p, sqrt(max(1.0 - dot(p, p), 0.0)));
            float lit = clamp(dot(n, normalize(vec3(0.42, 0.20, 1.0))) * 1.6 + 0.15, 0.0, 1.0), seas = 1.0 - 0.38 * smoothstep(0.42, 0.62, n3l(vec3(p * 1.7, 2.0)) * 0.7 + n3l(vec3(p * 5.0, 5.0)) * 0.3);
            c = mix(c, vec3(0.90, 0.90, 0.86) * 1.7 * lit * seas, (1.0 - smoothstep(0.95, 1.03, am)) * smoothstep(0.45, 0.8, uNight));
        }
        c += vec3(0.30, 0.36, 0.48) * 0.10 * pow(max(dot(d, uMoon), 0.0), 60.0) * smoothstep(0.45, 0.8, uNight);
    }
    vec4 m = cloudsAt(d);
    c = c * m.a + m.rgb;
    fragColour = vec4(film(fogged(c, uHead + d * mix(60000.0, 9000.0, smoothstep(0.0, 0.10, d.y)) * (1.0 - smoothstep(0.10, 0.25, d.y)) + d)), 1.0);
}
)";
// Heaps of fair-weather cloud, flat below and round above: a picture of the whole sky, made a strip at a time.
inline constexpr const char* kPaintFrag = R"(
uniform vec2 uSize;
out vec4 fragColour;
const float kFoot = 1250.0, kTop = 3300.0;
float dens(vec3 p, bool fine_) {
    vec2 q = p.xz / 2600.0 + uDrift * 40.0;
    float up = (p.y - kFoot) / (kTop - kFoot);
    if (up < 0.0 || up > 1.0) return 0.0;
    float big = n3l(vec3(q * 0.55, 3.3)) * 0.55 + n3l(vec3(q * 1.7, 13.7)) * 0.45, lump = big - mix(0.60, 0.33, uCover);
    float tall = 0.72 * sqrt(clamp(lump / 0.26, 0.0, 1.0));
    float body = lump * 5.0 - max(up - 0.15 - 0.75 * tall, 0.0) * 5.0 - (1.0 - smoothstep(0.0, 0.06, up)) * 1.2;
    if (body < -0.9) return 0.0;
    vec3 r = p / 620.0 + vec3(uDrift.x * 160.0, -uTime * 0.004, uDrift.y * 160.0);
    float b = (1.0 - abs(2.0 * n3l(r) - 1.0)) * 0.55 + (1.0 - abs(2.0 * n3l(r * 2.1 + 7.0) - 1.0)) * 0.28;
    if (fine_) b += (1.0 - abs(2.0 * n3l(r * 4.5 + 3.0) - 1.0)) * 0.13 + n3l(r * 11.0) * 0.07; else b += 0.10;
    return clamp((body + (b - 0.62) * 2.1) * 1.9, 0.0, 1.0);
}
void main() {
    float az = gl_FragCoord.x / uSize.x * 6.2831853, el = pow(gl_FragCoord.y / uSize.y, 1.5) * 1.5707963;
    if (az > 3.14159265) az -= 6.2831853;
    vec3 d = vec3(cos(az) * cos(el), sin(el), sin(az) * cos(el)), S = vec3(0.0);
    float T = 1.0, dy = max(d.y, 0.012), a = kFoot / dy, b = min(kTop / dy, a + 26000.0), dt = (b - a) / 72.0, cs = dot(d, uSun);
    float phase = 0.60 + 1.7 * pow(max(cs, 0.0), 6.0) + 0.2 * max(-cs, 0.0);
    if (a < 70000.0) for (int i = 0; i < 72 && T > 0.02; ++i) {
        float t = a + (float(i) + 0.1 + 0.8 * dith(gl_FragCoord.xy)) * dt;
        vec3 p = d * t;
        float dn = dens(p, true);
        if (dn <= 0.0) continue;
        float od = 0.0, ls = 70.0, at = 0.0;
        for (int k = 0; k < 5; ++k) od += dens(p + uSun * (at + ls * 0.5), false) * ls, at += ls, ls *= 1.7;
        od *= 0.0050;
        float up = clamp((p.y - kFoot) / (kTop - kFoot), 0.0, 1.0);
        vec3 L = uSunColour * (exp(-od) + 0.22 * exp(-od * 0.25)) * phase * 0.42 + mix(uLow * 0.55, uHigh * 1.1 + uLow * 0.35, smoothstep(0.0, 0.6, up)) * (0.62 + 0.30 * (1.0 - dn));
        float gone = exp(-t / 42000.0);
        L = mix(uLow * 0.97, L, gone);
        float st = exp(-dn * 0.0036 * min(dt, 600.0));
        S += T * L * (1.0 - st), T *= st;
    }
    float f = smoothstep(0.012, 0.05, d.y);
    fragColour = vec4(S * f, mix(1.0, T, f));
}
)";

// ---- smoke, dust, lamps' halos, rain ----
inline constexpr const char* kPuffVert = R"(
layout(location = 5) in vec4 iAt;      // from the camera; how wide
layout(location = 6) in vec4 iTint;    // and how thick
layout(location = 7) in vec4 iKind;    // 0 smoke, 1 a halo; its turn; its seed; a drop's length
uniform vec3 uAcross, uUp;
out vec3 vAt;
out vec2 vUv;
flat out vec4 vTint, vKind;
void main() {
    vec2 e = vec2(gl_VertexID & 1, gl_VertexID >> 1) * 2.0 - 1.0;
    float c = cos(iKind.y), s = sin(iKind.y);
    vec2 r = iKind.x > 1.5 ? e : vec2(e.x * c - e.y * s, e.x * s + e.y * c);
    vAt = iAt.xyz + (iKind.x > 1.5 ? uAcross * r.x * iAt.w * 0.55 + vec3(0.10, 1.0, 0.04) * r.y * iKind.w : (uAcross * r.x + uUp * r.y) * iAt.w);
    vUv = e, vTint = iTint, vKind = iKind;
    gl_Position = uProj * vec4(vAt - uHead, 1.0);
}
)";
inline constexpr const char* kPuffFrag = R"(
in vec3 vAt;
in vec2 vUv;
flat in vec4 vTint, vKind;
uniform sampler2D uDeep;
uniform vec2 uSize;
uniform float uNear, uReversed;
out vec4 fragColour;
void main() {
    float r = length(vUv);
    if (r > 1.0) discard;
    if (vKind.x > 1.5) { float a = 0.45 * vTint.a * (1.0 - vUv.x * vUv.x) * (1.0 - vUv.y * vUv.y); fragColour = vec4(film(fogged(mix(uLow, uHigh, 0.4) * 0.9 + uSunColour * 0.05, vAt)) * a, a); return; }
    float z = texture(uDeep, gl_FragCoord.xy / uSize).r, behind = uReversed > 0.5 ? uNear / max(z, 1e-7) : uNear / max(1.0 - z, 1e-7), own = 1.0 / gl_FragCoord.w;
    if (vKind.x > 0.5) { float g = (1.0 - r) * (1.0 - r); fragColour = vec4(vTint.rgb * vTint.a * g * (0.35 + 0.65 * g) * smoothstep(-0.4, 0.3, behind - own), 0.0); return; }
    float a = smoothstep(1.0, 0.1, r + 0.55 * (n3l(vec3(vUv * 1.3 + vKind.z * 50.0, vKind.z * 20.0)) - 0.5)) * vTint.a * smoothstep(0.0, 0.8, behind - own);
    vec3 o = vTint.rgb * (skyLight(vec3(0.0, 1.0, 0.0), 1.0) * 0.9 + uSunColour * (0.35 + 0.3 * pow(max(dot(normalize(vAt - uHead), uSun), 0.0), 4.0)) + lampsAt(vAt, vec3(0.0, 1.0, 0.0)));
    fragColour = vec4(film(fogged(o, vAt)) * a, a);
}
)";

// ---- the last of it ----
inline constexpr const char* kPostFrag = R"(
uniform sampler2D uPicture;
uniform float uFade, uNarrow;
uniform vec2 uMiddle;
in vec2 vAt;
out vec4 fragColour;
vec3 at(vec2 p) { return texture(uPicture, p).rgb; }
float luma(vec3 c) { return dot(c, vec3(0.30, 0.59, 0.11)); }
void main() {
    vec2 uv = vAt * 0.5 + 0.5, px = 1.0 / vec2(textureSize(uPicture, 0));
    vec3 c = at(uv);
    float m = luma(c), a = luma(at(uv + px * vec2(-0.5, -0.5))), b = luma(at(uv + px * vec2(0.5, -0.5))), d = luma(at(uv + px * vec2(-0.5, 0.5))), e = luma(at(uv + px * vec2(0.5, 0.5)));
    float lo = min(m, min(min(a, b), min(d, e))), hi = max(m, max(max(a, b), max(d, e)));
    if (hi - lo > max(0.045, hi * 0.14)) {
        vec2 way = vec2(-((a + b) - (d + e)), (a + d) - (b + e));
        way = clamp(way / (min(abs(way.x), abs(way.y)) + max((a + b + d + e) * 0.03, 0.008)), -4.0, 4.0) * px;
        vec3 near_ = 0.5 * (at(uv - way / 6.0) + at(uv + way / 6.0)), wide_ = near_ * 0.5 + 0.25 * (at(uv - way * 0.5) + at(uv + way * 0.5));
        float l = luma(wide_);
        c = l < lo || l > hi ? near_ : wide_;
    }
    float r = length((uv - uMiddle) * vec2(1.0, px.x / px.y) * 2.0);
    c *= 1.0 - uNarrow * smoothstep(1.05 - 0.55 * uNarrow, 1.25 - 0.45 * uNarrow, r);
    fragColour = vec4(c * uFade + (dith(gl_FragCoord.xy) - 0.5) / 255.0 * step(0.001, uFade), 1.0);
}
)";

}  // namespace lany::glsl
