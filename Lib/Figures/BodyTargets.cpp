#include "BodyTargets.h"

#include "Curves.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto straightestReach = 0.9995f;

// Takes one pair of perpendicular directions onto another.
Quat rotationBetweenPairs(const Vec3& fromMain,
                          const Vec3& fromSide,
                          const Vec3& toMain,
                          const Vec3& toSide)
{
    auto from = Frame::fromUpAndForward({}, fromMain, fromSide).rotation();
    auto to = Frame::fromUpAndForward({}, toMain, toSide).rotation();
    return normalize(to * from.conjugate());
}

struct Limb
{
    Vec3 upperDirection;
    Vec3 lowerDirection;
    Vec3 hinge;
};

Limb reach(const Vec3& root,
           const Vec3& target,
           const Vec3& bendToward,
           float upperLength,
           float lowerLength)
{
    auto toTarget = target - root;
    auto distance = length(toTarget);
    auto line = distance > 1.e-5f ? toTarget / distance : Vec3 {0.f, -1.f, 0.f};

    distance = std::clamp(distance,
                          std::abs(upperLength - lowerLength) + 0.02f,
                          (upperLength + lowerLength) * straightestReach);

    auto side = across(bendToward, line);
    side = lengthSquared(side) > 1.e-8f ? normalize(side) : anyPerpendicular(line);

    auto along = (upperLength * upperLength - lowerLength * lowerLength
                  + distance * distance)
                 / (2.f * distance);
    auto out = std::sqrt(std::max(0.f, upperLength * upperLength - along * along));

    auto middle = line * along + side * out;
    auto end = line * distance;

    return {middle / upperLength,
            (end - middle) / lowerLength,
            normalize(cross(side, line))};
}

struct SpineRotations
{
    Quat pelvis;
    Quat spine;
    Quat chest;
    Quat neck;
    Quat head;
};

SpineRotations spineRotations(const BodyTargets& targets)
{
    const auto& pelvis = targets.lower.pelvisRotation;
    const auto& chest = targets.upper.chest;
    const auto& head = targets.upper.head;

    return {
        pelvis, slerp(pelvis, chest, 0.5f), chest, slerp(chest, head, 0.5f), head};
}

struct ChestPlacement
{
    Vec3 position;
    Quat rotation;
};

ChestPlacement placeChest(const FigureSkeleton& skeleton, const BodyTargets& targets)
{
    auto spine = spineRotations(targets);
    auto bone = [&](Joint from, Joint to)
    { return skeleton.restPosition(to) - skeleton.restPosition(from); };

    return {targets.lower.pelvis + spine.pelvis * bone(Joint::Pelvis, Joint::Spine)
                + spine.spine * bone(Joint::Spine, Joint::Chest),
            spine.chest};
}

// Splits a turn into the part about `axis` and gives back a share of it.
Quat shareOfTwist(const Quat& rotation, const Vec3& axis, float share)
{
    auto along = dot(rotation.xyz(), axis);
    auto twist = normalize(
        Quat {axis.x * along, axis.y * along, axis.z * along, rotation.w});
    return slerp({}, twist, share);
}
} // namespace

UpperBodyTargets
    interpolate(const UpperBodyTargets& a, const UpperBodyTargets& b, float amount)
{
    auto result = UpperBodyTargets {};
    result.chest = slerp(a.chest, b.chest, amount);
    result.head = slerp(a.head, b.head, amount);

    for (auto side = 0; side < 2; ++side)
    {
        const auto& from = a.hands[side];
        const auto& to = b.hands[side];

        result.hands[side] = {lerp(from.wrist, to.wrist, amount),
                              slerp(from.rotation, to.rotation, amount),
                              lerp(from.elbowToward, to.elbowToward, amount),
                              mix(from.curl, to.curl, amount),
                              mix(from.thumbCurl, to.thumbCurl, amount)};
    }

    return result;
}

LowerBodyTargets
    interpolate(const LowerBodyTargets& a, const LowerBodyTargets& b, float amount)
{
    auto result = LowerBodyTargets {};
    result.pelvis = lerp(a.pelvis, b.pelvis, amount);
    result.pelvisRotation = slerp(a.pelvisRotation, b.pelvisRotation, amount);

    for (auto side = 0; side < 2; ++side)
    {
        const auto& from = a.feet[side];
        const auto& to = b.feet[side];

        result.feet[side] = {lerp(from.ankle, to.ankle, amount),
                             slerp(from.rotation, to.rotation, amount),
                             slerp(from.toes, to.toes, amount),
                             lerp(from.kneeToward, to.kneeToward, amount)};
    }

    return result;
}

Vec3 shoulderPosition(const FigureSkeleton& skeleton,
                      const BodyTargets& targets,
                      Side side)
{
    auto chest = placeChest(skeleton, targets);
    auto shoulder = skeleton.restPosition(jointOn(side, Joint::LeftUpperArm));

    return chest.position
           + chest.rotation * (shoulder - skeleton.restPosition(Joint::Chest));
}

Quat handRotation(const FigureSkeleton& skeleton,
                  Side side,
                  const Vec3& fingers,
                  const Vec3& palm)
{
    auto restPalm = skeleton.restArmHinge(side) * -signOf(side);
    return rotationBetweenPairs(
        skeleton.restArmDirection(side), restPalm, normalize(fingers), palm);
}

HandTarget hangingHand(const FigureSkeleton& skeleton,
                       const BodyTargets& targets,
                       Side side,
                       float forward,
                       float outward,
                       float bend)
{
    auto sign = signOf(side);
    auto facing = turnZ(sign * outward);
    auto upper = facing * turnX(forward) * Vec3 {0.f, -1.f, 0.f};
    auto lower = facing * turnX(forward + bend) * Vec3 {0.f, -1.f, 0.f};

    auto upperLength = skeleton.boneLength(Joint::LeftUpperArm, Joint::LeftForearm);
    auto lowerLength = skeleton.boneLength(Joint::LeftForearm, Joint::LeftHand);

    // The palm turns a little back, as a loose hand does.
    auto palm = Vec3 {-sign, 0.f, 0.35f};

    auto result = HandTarget {};
    result.wrist = shoulderPosition(skeleton, targets, side) + upper * upperLength
                   + lower * lowerLength;
    result.rotation = handRotation(skeleton, side, lower, palm);
    result.elbowToward = facing * turnX(forward) * Vec3 {sign * 0.25f, 0.f, 1.f};
    result.curl = 0.4f;
    result.thumbCurl = 0.16f;
    return result;
}

FigurePose solvePose(const FigureSkeleton& skeleton, const BodyTargets& targets)
{
    auto global = PerJoint<Quat> {};
    auto spine = spineRotations(targets);

    auto at = [&](Joint joint) -> Quat& { return global[(int) joint]; };

    at(Joint::Pelvis) = spine.pelvis;
    at(Joint::Spine) = spine.spine;
    at(Joint::Chest) = spine.chest;
    at(Joint::Neck) = spine.neck;
    at(Joint::Head) = spine.head;

    auto thighLength = skeleton.boneLength(Joint::LeftThigh, Joint::LeftShin);
    auto shinLength = skeleton.boneLength(Joint::LeftShin, Joint::LeftFoot);
    auto upperArmLength =
        skeleton.boneLength(Joint::LeftUpperArm, Joint::LeftForearm);
    auto forearmLength = skeleton.boneLength(Joint::LeftForearm, Joint::LeftHand);

    for (auto side: {Side::Left, Side::Right})
    {
        const auto& foot = targets.lower.feet[(int) side];
        const auto& hand = targets.upper.hands[(int) side];
        auto on = [&](Joint left) { return jointOn(side, left); };
        auto restBone = [&](Joint from, Joint to)
        {
            return normalize(skeleton.restPosition(on(to))
                             - skeleton.restPosition(on(from)));
        };

        auto hip = targets.lower.pelvis
                   + spine.pelvis
                         * (skeleton.restPosition(on(Joint::LeftThigh))
                            - skeleton.restPosition(Joint::Pelvis));
        auto leg = reach(hip, foot.ankle, foot.kneeToward, thighLength, shinLength);
        auto restKneeHinge = Vec3 {-1.f, 0.f, 0.f};

        at(on(Joint::LeftThigh)) =
            rotationBetweenPairs(restBone(Joint::LeftThigh, Joint::LeftShin),
                                 restKneeHinge,
                                 leg.upperDirection,
                                 leg.hinge);
        at(on(Joint::LeftShin)) =
            rotationBetweenPairs(restBone(Joint::LeftShin, Joint::LeftFoot),
                                 restKneeHinge,
                                 leg.lowerDirection,
                                 leg.hinge);
        at(on(Joint::LeftFoot)) = foot.rotation;
        at(on(Joint::LeftToes)) = foot.toes;

        auto arm = reach(shoulderPosition(skeleton, targets, side),
                         hand.wrist,
                         hand.elbowToward,
                         upperArmLength,
                         forearmLength);
        auto restDirection = skeleton.restArmDirection(side);
        auto restHinge = skeleton.restArmHinge(side);

        auto forearm = rotationBetweenPairs(
            restDirection, restHinge, arm.lowerDirection, arm.hinge);
        auto twist = shareOfTwist(
            hand.rotation * forearm.conjugate(), arm.lowerDirection, 0.6f);

        at(on(Joint::LeftClavicle)) = spine.chest;
        at(on(Joint::LeftUpperArm)) = rotationBetweenPairs(
            restDirection, restHinge, arm.upperDirection, arm.hinge);
        at(on(Joint::LeftForearm)) = twist * forearm;
        at(on(Joint::LeftHand)) = hand.rotation;

        // At rest the palm faces the body, so curling turns about the front axis.
        auto curl = turnZ(-signOf(side) * hand.curl);
        at(on(Joint::LeftFingers)) = hand.rotation * curl;
        at(on(Joint::LeftFingertips)) = hand.rotation * curl * curl;
        at(on(Joint::LeftThumb)) =
            hand.rotation * turnZ(-signOf(side) * hand.thumbCurl);
    }

    auto pose = FigurePose {};
    pose.pelvisOffset = targets.lower.pelvis - skeleton.restPosition(Joint::Pelvis);
    pose.rotations[0] = global[0];

    for (auto joint = 1; joint < jointCount; ++joint)
    {
        auto parent = (int) parentOf((Joint) joint);
        pose.rotations[joint] =
            normalize(global[parent].conjugate() * global[joint]);
    }

    return pose;
}
} // namespace MissingFigure
