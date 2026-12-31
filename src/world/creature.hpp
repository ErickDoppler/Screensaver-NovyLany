// How a beast's bones stand (its measures are in world/library.hpp).
#pragma once

#include "world/body.hpp"

namespace lany {

inline void Creature::leg(int k, Vec3 h, Vec3 f, float a, float b, Vec3 to) { hip[k] = h, foot[k] = f, l1[k] = a, l2[k] = b, pole[k] = to, knee[k] = kneeOf(h, f, a, b, to); }
inline void Creature::bones(const Stance& s, Xf (&o)[kCreatureBones]) const {
    const Vec3 mid{0, hip[legs > 2 ? 2 : 0].y, 0};
    const Xf body = move(mid + Vec3{0, -s.down, 0}) * turnX(s.pitch) * turnZ(s.roll) * move(mid * -1.0f);
    o[CBody] = body, o[CJaw] = body;
    o[CNeck] = body * move(neck) * turnY(s.neckTurn) * turnX(s.neckUp), o[CHead] = o[CNeck] * move(head - neck) * turnY(s.headTurn) * turnX(s.headUp);
    o[CTail] = body * move(tail) * turnY(s.tailTurn) * turnX(-s.tailUp), o[CTail2] = o[CTail] * move(tail2 - tail) * turnY(s.tailTurn * 1.4f) * turnX(-s.tailCurl);
    for (int k = 0; k < 4; ++k) {
        const int q = k < legs ? k : 0;
        const Vec3 h = body.point(hip[q]); Vec3 f = foot[q] + s.foot[q];
        const Vec3 n = kneeOf(h, f, l1[q], l2[q], pole[q]);
        o[CThigh + k] = boneXf(h, n, {0, 0, -1}), o[CShin + k] = boneXf(n, f, {0, 0, -1});
    }
}
inline void Creature::done() { Xf o[kCreatureBones]; bones(Stance{}, o); for (int k = 0; k < kCreatureBones; ++k) back[k] = undo(o[k]); }

}  // namespace lany
