#include "RisingPose.h"

#include <BirdForm/BirdShape.h>
#include <Figures/Curves.h>

#include <cmath>

namespace MissingFigure
{
namespace
{
// From someone upright to the bird along them: the head ahead, the chest below.
Quat lyingDown()
{
    return turnX(-halfPi);
}

Vec3 shoulderMiddle(const JointPlacements& placed)
{
    return (placed.position(Joint::LeftUpperArm)
            + placed.position(Joint::RightUpperArm))
           * 0.5f;
}

// The whole turn of a hanging arm to straight out with the thumb toward the head, a
// part of it left for the joints further down.
Quat armOut(const FigureSkeleton& skeleton, Side side, float lift, float leftOver)
{
    auto sign = signOf(side);
    auto out = Vec3 {sign * std::cos(lift), 0.f, std::sin(lift)};
    auto hanging = Frame::fromUpAndForward(
        {}, skeleton.restArmDirection(side), {0.f, 0.f, -1.f});
    auto spread = Frame::fromUpAndForward({}, out, {0.f, 1.f, 0.f});

    // Back about the arm, toward the thumb being ahead.
    spread = spread.turnedAbout(out, -sign * leftOver);
    return spread.rotation() * hanging.inverse().rotation();
}

FigurePose lyingPose(const FigureSkeleton& skeleton, const BirdPose& birdPose)
{
    auto result = FigurePose {};
    result.rotation(Joint::Neck) = turnX(radians(26.f));
    result.rotation(Joint::Head) = turnX(radians(48.f));

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        auto down = skeleton.restArmDirection(side);
        constexpr auto turnEach = radians(28.f);

        result.rotation(jointOn(side, Joint::LeftUpperArm)) =
            armOut(skeleton, side, birdPose.shoulderLift, 2.f * turnEach);

        for (auto joint: {Joint::LeftForearm, Joint::LeftHand})
            result.rotation(jointOn(side, joint)) =
                Quat::fromAxisAngle(down, sign * turnEach);

        result.rotation(jointOn(side, Joint::LeftThigh)) = turnZ(-sign * 0.035f);
        result.rotation(jointOn(side, Joint::LeftFoot)) = turnX(radians(-68.f));
    }

    return result;
}

float shareOf(Joint joint, float stage)
{
    switch (joint)
    {
        case Joint::Pelvis:
        case Joint::Neck:
        case Joint::Head:
            return easeBetween(0.26f, 0.96f, stage);
        case Joint::Spine:
        case Joint::Chest:
            return easeBetween(0.f, 0.5f, stage);
        case Joint::LeftThigh:
        case Joint::RightThigh:
        case Joint::LeftShin:
        case Joint::RightShin:
        case Joint::LeftFoot:
        case Joint::RightFoot:
        case Joint::LeftToes:
        case Joint::RightToes:
            return easeBetween(0.3f, 0.75f, stage);
        default:
            return easeBetween(0.f, 0.4f, stage);
    }
}
} // namespace

RisingPose poseOnTheWayUp(const FigureSkeleton& skeleton,
                          const FigurePose& walk,
                          const Frame& birdFrame,
                          const BirdPose& birdPose,
                          float birdLength,
                          float stage)
{
    auto lying = lyingPose(skeleton, birdPose);
    lying.rotation(Joint::Pelvis) = birdFrame.rotation() * lyingDown();

    auto result = RisingPose {.person = walk, .bird = birdFrame};

    for (auto index = 0; index < jointCount; ++index)
        result.person.rotations[index] =
            slerp(walk.rotations[index],
                  lying.rotations[index],
                  shareOf((Joint) index, stage));

    auto lean = shareOf(Joint::Pelvis, stage);
    auto toShoulders =
        Vec3 {0.f, BirdShape::wingHeight, BirdShape::wingAxis} * birdLength;

    // The shoulders lead from where the walk has them to where the bird does.
    auto shoulders = lerp(shoulderMiddle(skeleton.place(walk)),
                          birdFrame.pointToWorld(toShoulders),
                          lean);
    auto placed = skeleton.place(result.person);
    result.person.pelvisOffset += shoulders - shoulderMiddle(placed);

    if (stage < 1.f)
    {
        auto turn = placed.rotation(Joint::Chest) * turnX(halfPi);
        result.bird = Frame::fromRotation({}, turn);
        result.bird.position = shoulders - result.bird.pointToWorld(toShoulders);
    }

    result.neckBend = halfPi * 0.9f * (1.f - lean);
    return result;
}
} // namespace MissingFigure
