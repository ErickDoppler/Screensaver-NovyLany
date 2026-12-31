// The one head everybody has: a mesh whose lines run round the eyes and the mouth, always with the same corners in the same order,
// and the shapes it can take (targets): those of a person's own (identity) and those that pass over a face (expression). docs/FACES.md.
#pragma once

#include <array>
#include <string>
#include <vector>

#include "world/shape.hpp"

namespace lany {

// What tells one head from another. Each from -1 to 1 but for the first four (from 0 to 1): how much of a woman, of a child, of an old man, of an old woman.
enum IdentityTarget {
    IWoman = 0, IChild, IOldMan, IOldWoman,
    IHeadWide, IHeadHigh, IHeadDeep, IForeheadHigh, IForeheadWide, ITemples, IFaceLong, IMidfaceLong,
    ICheekboneWide, ICheekboneOut, ICheekFull, ILowCheekFull, IJawWide, IJawAngle, IChinWide, IChinHigh, IChinOut,
    IEyeSize, IEyesApart, IEyeDeep, IEyeSlant, ISocketDeep, IUpperLid, ILowerLid, IBrowRidge, IBrowHigh,
    INoseLong, INoseWide, IBridgeHigh, IBridgeCurve, ITipOut, ITipWide, ITipUp, INostrilWide,
    IMouthWide, IUpperLip, ILowerLip, ICupid, IMouthOut, IPhiltrum, IMouthCurve,
    IEarSize, IEarOut, IEarAngle, ILobe, IFolds, IChinDimple, INeckThick,
    ILikeness, kLikenesses = 12, kIdentity = ILikeness + kLikenesses
};
// What passes over it, from 0 to 1; those with a left and a right come in pairs (left first: the side of its own left hand, -x... as it looks along -z).
enum ExpressionTarget {
    EBlinkL = 0, EBlinkR, ESquintL, ESquintR, EWidenL, EWidenR, ELidsDown, EBrowUpL, EBrowUpR, EBrowDownL, EBrowDownR, EBrowInner, EBrowKnit, ENoseWrinkle,
    ESmileL, ESmileR, EFrownL, EFrownR, ECornerOutL, ECornerOutR, EOpen, EClose, EUpperUp, ELowerDown, EPress, EPucker, ECheekUpL, ECheekUpR, EPuff, ESuck,
    EJawOpen, EJawLeft, EJawRight, kExpression
};
constexpr int kNeck = 12;      // the shapes of the neck (world/neck.hpp)
extern const char* const kIdentityName[kIdentity];
extern const char* const kExpressionName[kExpression];

enum Landmark { LEyeL = 0, LEyeR, LInnerL, LInnerR, LOuterL, LOuterR, LBrowL, LBrowR, LNoseRoot, LNoseTip, LNoseBase, LMouthL, LMouthR, LLipUp, LLipLow, LChin, LJawL, LJawR, LBoneL, LBoneR, LEarL, LEarR, kLandmarks };

// How a corner of the net belongs: what the material and the movements must know of it.
struct HeadCorner { Vec2 uv; float lip = 0, blush = 0, shaved = 0, thin = 0, shade = 1; std::uint8_t part = 0; };      // part: 0 skin, 1 the lids, 2 within the mouth, 3 teeth, 4 an ear
struct HeadShape {
    std::vector<Vec3> at;                                      // the young man's, about the middle of the head
    std::vector<HeadCorner> corner;
    std::vector<int> twin;                                     // the same corner on the other side
    std::vector<std::uint32_t> net[3];                         // near, less near, far: the same corners, every one, every second, every fourth
    std::vector<std::vector<Vec3>> neck;
    std::vector<std::vector<Vec3>> identity, expression;       // how far each corner goes
    std::array<int, kLandmarks> mark{};                        // (the eyes' middles are corners of their own, at the end)
    int eyes = 0;                                              // where those two are
    std::vector<float> warp;                                   // how this skull differs from the one hair and hats were shaped about
    void make();                                               // from the data built into the program
};
Vec3 refit(const HeadShape& h, Vec3 p);

using Identity = std::array<float, kIdentity>;
using Expression = std::array<float, kExpression>;
// The corners of one person's head. uneven: what the one side has more than the other.
void shapeOf(const HeadShape& h, const Identity& who, const Identity& uneven, std::vector<Vec3>& at);
void turnsOf(const HeadShape& h, const std::vector<Vec3>& at, std::vector<Vec3>& normal);

}  // namespace lany
