// A body's bones: one and the same reckoning bends people as they are made (in the library) and as they walk (in the world).
#pragma once

#include "world/library.hpp"

namespace lany {

enum Bone { BHips = 0, BBody, BHead, BArmL, BArmR, BForeL, BForeR, BThighL, BThighR, BShinL, BShinR, BFootL, BFootR, BHemL, BHemR, BNeck, kBones = 33, kTrue = 16 };

struct Pose {
    float down = 0.0f, lean = 0.0f, twist = 0.0f, side = 0.0f;
    Vec3 hand[2] = {{-0.240f, -0.105f, -0.045f}, {0.240f, -0.105f, -0.045f}};      // from the hips
    Vec3 foot[2] = {{-0.10f, 0, 0}, {0.11f, 0, 0.02f}};                       // on the ground
    float tip[2] = {0, 0}, turn = 0.0f, nod = 0.0f, skirt = 0.0f;
};

inline Xf boneXf(Vec3 a, Vec3 b, Vec3 forward) {    // from joint a down to b; its front looks forward
    Xf x;
    x.y = mc::normalize(a - b), x.x = mc::normalize(mc::cross(x.y, forward * -1.0f)), x.z = mc::cross(x.x, x.y), x.o = a;
    return x;
}
inline Vec3 kneeOf(Vec3 a, Vec3& b, float l1, float l2, Vec3 pole) {
    Vec3 d = b - a;
    float l = mc::length(d);
    const float most = (l1 + l2) * 0.9995f;
    if (l > most) d = d * (most / l), b = a + d, l = most;
    l = std::max(l, std::abs(l1 - l2) + 0.01f);
    const Vec3 u = mc::normalize(d);
    const float c = mc::clampf((l1 * l1 + l * l - l2 * l2) / (2.0f * l1 * l), -1.0f, 1.0f), s = std::sqrt(1.0f - c * c);
    Vec3 p = pole - u * mc::dot(pole, u);
    p = mc::length(p) > 1e-4f ? mc::normalize(p) : Vec3{0, 0, -1};
    return a + u * (l1 * c) + p * (l1 * s);
}
inline Xf undo(const Xf& a) {      // (a turn and a place only)
    Xf r;
    r.x = {a.x.x, a.y.x, a.z.x}, r.y = {a.x.y, a.y.y, a.z.y}, r.z = {a.x.z, a.y.z, a.z.z};
    r.o = r.way(a.o) * -1.0f;
    return r;
}

constexpr float kForeLong = 0.285f;
inline Pose bindPose(const Folk& f) {      // as they are made: the arms a little away, the legs straight
    Pose p;
    const float a = 0.62f, l = f.armLong + kForeLong;
    for (int k = 0; k < 2; ++k) { const float s = k ? 1.0f : -1.0f; p.hand[k] = {s * (f.wide + l * std::sin(a)), f.shoulder - l * std::cos(a), 0}, p.foot[k] = {s * f.hipWide, 0, 0}; }
    return p;
}
// The two joints of the neck, from the base of the throat (z backwards): the lower at the seventh cervical vertebra, where the neck leaves the
// chest, the upper under the skull (atlas on the occiput), level with just below the ear holes. A turn or a nod is shared between them, about half
// each, as in people: the joint under the skull gives half the nodding, the one below it half the turning (docs/NECK.md).
constexpr Vec3 kNeckRoot{0.0f, 0.040f, 0.030f}, kSkullJoint{0.0f, 0.142f, 0.012f};
// Where each bone is, from the ground between the feet; hands: where the palms are, turned as the body is.
inline void bonesOf(const Folk& f, const Pose& p, Xf (&o)[kTrue], Xf* hands = nullptr) {
    o[BHips] = move(p.side, f.hip - p.down, 0) * turnY(p.twist * 0.5f);
    o[BBody] = move(p.side, f.hip - p.down, 0) * turnY(p.twist) * turnX(-p.lean);
    // (both rest where the throat begins, as the head's mesh was made, and differ only in what they turn about)
    const float yaw = p.turn - p.twist, pitch = p.nod + p.lean * 0.7f;
    o[BNeck] = o[BBody] * move(0, f.neck, 0) * move(kNeckRoot) * turnY(yaw * 0.45f) * turnX(pitch * 0.5f) * move(kNeckRoot * -1.0f);
    o[BHead] = o[BNeck] * move(kSkullJoint) * turnY(yaw * 0.55f) * turnX(pitch * 0.5f) * move(kSkullJoint * -1.0f);
    const float shin = f.hip - f.legLong + 0.02f;
    for (int k = 0; k < 2; ++k) {
        const float s = k ? 1.0f : -1.0f;
        const Vec3 hip = Vec3{p.side + s * f.hipWide, f.hip - p.down, 0};
        Vec3 foot = p.foot[k];
        const Vec3 knee = kneeOf(hip, foot, f.legLong, shin, {s * 0.08f, 0.1f, -1.0f});
        o[BThighL + k] = boneXf(hip, knee, {0, 0, -1}), o[BShinL + k] = boneXf(knee, foot, {0, 0, -1});
        o[BFootL + k] = move(foot) * turnX(-p.tip[k]);
        const Vec3 along = mc::normalize(foot - knee), hang = mc::normalize(along * 0.55f + Vec3{0, -0.55f, 0});
        o[BHemL + k] = boneXf(knee, knee + hang, {0, 0, -1});
        const Vec3 sh{s * f.wide, f.shoulder, 0};
        Vec3 hand = p.hand[k];
        const Vec3 elbow = kneeOf(sh, hand, f.armLong, kForeLong, {s * 0.55f, -0.45f, 0.75f});
        o[BArmL + k] = o[BBody] * boneXf(sh, elbow, {0, 0.2f, -1}), o[BForeL + k] = o[BBody] * boneXf(elbow, hand, {-s * 0.5f, 0.3f, -0.8f});
        if (hands) hands[k] = o[BBody] * move(hand);
    }
}

}  // namespace lany
