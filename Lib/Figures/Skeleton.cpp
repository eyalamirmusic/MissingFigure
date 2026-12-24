#include "Skeleton.h"

#include "Curves.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto restArmAngle = radians(30.f);

constexpr Array<Joint, jointCount> parents {
    Joint::Pelvis,         Joint::Pelvis,        Joint::Spine,
    Joint::Chest,          Joint::Neck,          Joint::Chest,
    Joint::Chest,          Joint::LeftClavicle,  Joint::RightClavicle,
    Joint::LeftUpperArm,   Joint::RightUpperArm, Joint::LeftForearm,
    Joint::RightForearm,   Joint::LeftHand,      Joint::RightHand,
    Joint::LeftFingers,    Joint::RightFingers,  Joint::LeftHand,
    Joint::RightHand,      Joint::Pelvis,        Joint::Pelvis,
    Joint::LeftThigh,      Joint::RightThigh,    Joint::LeftShin,
    Joint::RightShin,      Joint::LeftFoot,      Joint::RightFoot};
} // namespace

Joint parentOf(Joint joint)
{
    return parents[(int) joint];
}

Frame JointPlacements::frame(Joint joint) const
{
    return Frame::fromRotation(position(joint), rotation(joint));
}

FigurePose interpolate(const FigurePose& from, const FigurePose& to, float amount)
{
    auto result = FigurePose {};

    for (auto joint = 0; joint < jointCount; ++joint)
        result.rotations[joint] =
            slerp(from.rotations[joint], to.rotations[joint], amount);

    result.pelvisOffset = lerp(from.pelvisOffset, to.pelvisOffset, amount);
    return result;
}

FigureSkeleton::FigureSkeleton(float statureToUse)
    : height(statureToUse)
{
    auto set = [&](Joint joint, const Vec3& position)
    { rest[(int) joint] = position * scale(); };

    set(Joint::Pelvis, {0.f, 0.93f, 0.f});
    set(Joint::Spine, {0.f, 1.03f, 0.01f});
    set(Joint::Chest, {0.f, 1.17f, 0.015f});
    set(Joint::Neck, {0.f, 1.43f, 0.015f});
    set(Joint::Head, {0.f, 1.495f, 0.005f});

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        auto shoulder = Vec3 {sign * 0.158f, 1.375f, 0.004f};
        auto alongArm = [&](float distance)
        { return shoulder + restArmDirection(side) * distance; };

        set(jointOn(side, Joint::LeftClavicle), {sign * 0.03f, 1.39f, 0.004f});
        set(jointOn(side, Joint::LeftUpperArm), shoulder);
        set(jointOn(side, Joint::LeftForearm), alongArm(0.28f));
        set(jointOn(side, Joint::LeftHand), alongArm(0.53f));
        set(jointOn(side, Joint::LeftFingers), alongArm(0.632f));
        set(jointOn(side, Joint::LeftFingertips), alongArm(0.676f));
        set(jointOn(side, Joint::LeftThumb),
            alongArm(0.565f) - Vec3 {0.f, 0.f, 0.025f});

        set(jointOn(side, Joint::LeftThigh), {sign * 0.086f, 0.885f, 0.f});
        set(jointOn(side, Joint::LeftShin), {sign * 0.080f, 0.475f, 0.f});
        set(jointOn(side, Joint::LeftFoot), {sign * 0.076f, 0.085f, 0.f});
        set(jointOn(side, Joint::LeftToes), {sign * 0.076f, 0.02f, -0.135f});
    }
}

float FigureSkeleton::boneLength(Joint from, Joint to) const
{
    return length(restPosition(to) - restPosition(from));
}

JointPlacements FigureSkeleton::place(const FigurePose& pose) const
{
    auto result = JointPlacements {};
    result.positions[0] = rest[0] + pose.pelvisOffset;
    result.rotations[0] = pose.rotations[0];

    for (auto joint = 1; joint < jointCount; ++joint)
    {
        auto parent = (int) parents[joint];
        const auto& parentRotation = result.rotations[parent];

        result.positions[joint] =
            result.positions[parent] + parentRotation * (rest[joint] - rest[parent]);
        result.rotations[joint] = normalize(parentRotation * pose.rotations[joint]);
    }

    return result;
}

Vec3 FigureSkeleton::restArmDirection(Side side) const
{
    return {
        signOf(side) * std::sin(restArmAngle), -std::cos(restArmAngle), 0.f};
}

Vec3 FigureSkeleton::restArmHinge(Side side) const
{
    return {std::cos(restArmAngle), signOf(side) * std::sin(restArmAngle), 0.f};
}

float FigureSkeleton::legLength() const
{
    return boneLength(Joint::LeftThigh, Joint::LeftShin)
           + boneLength(Joint::LeftShin, Joint::LeftFoot);
}

float FigureSkeleton::armLength() const
{
    return boneLength(Joint::LeftUpperArm, Joint::LeftForearm)
           + boneLength(Joint::LeftForearm, Joint::LeftHand);
}
} // namespace MissingFigure
