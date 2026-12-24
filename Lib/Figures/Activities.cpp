#include "Activities.h"

#include "Curves.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto bothSides = Array<Side, 2> {Side::Left, Side::Right};

// From a seat up to the pelvis of whoever sits on it.
constexpr auto pelvisAboveSeat = 0.133f;

constexpr auto mouthfulSeconds = 5.5f;

struct UpperBody
{
    UpperBody(const FigureSkeleton& skeletonToUse, const LowerBodyTargets& lower)
        : skeleton(skeletonToUse)
        , size(skeletonToUse.scale())
    {
        targets.lower = lower;
    }

    HandTarget& hand(Side side) { return targets.upper.hands[(int) side]; }

    void lean(float forward, float headForward = 0.f)
    {
        targets.upper.chest = turnX(-forward);
        targets.upper.head = turnX(-headForward);
    }

    // `fingers` and `palm` are given for a right hand and mirrored for a left.
    void hold(Side side,
              const Vec3& wrist,
              const Vec3& fingers,
              const Vec3& palm,
              const Vec3& elbow,
              float curl)
    {
        auto mirrored = [&](const Vec3& v)
        { return Vec3 {v.x * signOf(side), v.y, v.z}; };

        hand(side) = {
            mirrored(wrist),
            handRotation(skeleton, side, mirrored(fingers), mirrored(palm)),
            mirrored(elbow),
            curl,
            curl * 0.4f};
    }

    void hang(Side side, float forward, float outward, float bend)
    {
        hand(side) = hangingHand(skeleton, targets, side, forward, outward, bend);
    }

    Vec3 shoulder(Side side) const
    {
        return shoulderPosition(skeleton, targets, side);
    }

    const FigureSkeleton& skeleton;
    float size;
    BodyTargets targets;
};

float swingOf(const ActivityInput& input, Side side)
{
    return input.armSwing * -signOf(side);
}

void swingFreely(UpperBody& body, const ActivityInput& input, Side side)
{
    auto swing = swingOf(input, side);

    body.hang(side,
              -radians(2.f) * (1.f + input.walkAmount) + radians(21.f) * swing
                  + 0.3f * input.climbLean,
              radians(5.f),
              radians(12.f) + radians(7.f) * (input.walkAmount + swing)
                  + 0.5f * input.climbLean);
}

void walkUpright(UpperBody& body, const ActivityInput& input, float shoulderTurn)
{
    auto forward =
        radians(1.5f) + radians(2.5f) * input.walkAmount + input.climbLean;

    body.lean(forward, radians(2.f) + 0.5f * input.climbLean);
    body.targets.upper.chest =
        turnY(-radians(shoulderTurn) * input.armSwing) * body.targets.upper.chest;
}

void carryTray(UpperBody& body, const ActivityInput& input)
{
    walkUpright(body, input, 1.5f);

    // Held in front and steadied, so the hands ignore the bob of the walk.
    for (auto side: bothSides)
        body.hold(side,
                  {0.175f * body.size,
                   input.groundLevel + 1.045f * body.size,
                   -0.215f * body.size},
                  {-0.25f, 0.f, -1.f},
                  {0.f, 1.f, 0.f},
                  {0.45f, -0.35f, 1.f},
                  0.12f);
}

void carryBasket(UpperBody& body, const ActivityInput& input)
{
    walkUpright(body, input, 3.f);
    body.targets.upper.chest = turnZ(radians(3.5f)) * body.targets.upper.chest;

    swingFreely(body, input, Side::Left);
    body.hang(Side::Right,
              radians(3.f) + radians(5.f) * swingOf(input, Side::Right),
              radians(15.f),
              radians(9.f));

    auto& hand = body.hand(Side::Right);
    hand.rotation = handRotation(
        body.skeleton, Side::Right, {0.02f, -1.f, -0.05f}, {-1.f, 0.f, 0.1f});
    hand.curl = 1.25f;
    hand.thumbCurl = 0.7f;
}

void carrySack(UpperBody& body, const ActivityInput& input)
{
    walkUpright(body, input, 2.f);
    body.targets.upper.chest = turnZ(radians(4.f)) * turnX(-radians(9.f))
                               * body.targets.upper.chest;
    body.targets.upper.head = turnZ(radians(6.f)) * turnX(-radians(7.f));

    swingFreely(body, input, Side::Left);

    auto grip = body.shoulder(Side::Right)
                + body.targets.upper.chest
                      * (Vec3 {0.005f, -0.075f, -0.205f} * body.size);

    body.hold(Side::Right,
              grip,
              {-0.3f, 1.f, 0.15f},
              {-0.15f, -0.1f, 1.f},
              {0.45f, -1.f, 0.1f},
              1.3f);
}

void walkWithCompanion(UpperBody& body, const ActivityInput& input)
{
    walkUpright(body, input, 2.f);

    const auto& companion = input.companion;
    auto side = companion.side;
    auto size = body.size;
    auto level = input.groundLevel;

    swingFreely(body, input, otherSide(side));

    if (companion.isRoundWaist)
        body.hold(side,
                  {companion.distance + 0.01f, level + 1.08f * size, 0.155f * size},
                  {1.f, -0.1f, -0.45f},
                  {-0.4f, -0.1f, -1.f},
                  {0.3f, -1.f, 0.6f},
                  0.3f);
    else
        body.hold(side,
                  {companion.distance + 0.03f, level + 1.41f * size, 0.115f * size},
                  {1.f, -0.25f, -0.5f},
                  {-0.4f, -1.f, -0.7f},
                  {0.2f, -1.f, 0.8f},
                  0.4f);
}

void sitAtEase(UpperBody& body)
{
    body.lean(radians(2.f), radians(4.f));

    auto seat = body.targets.lower.pelvis.y;

    for (auto side: bothSides)
        body.hold(side,
                  {0.115f * body.size, seat + 0.055f, -0.255f * body.size},
                  {-0.25f, -0.18f, -1.f},
                  {-0.1f, -1.f, 0.f},
                  {0.5f, -0.4f, 1.f},
                  0.25f);
}

void sitForward(UpperBody& body)
{
    body.lean(radians(24.f), radians(10.f));

    auto seat = body.targets.lower.pelvis.y;

    // The forearms rest on the thighs and the hands hang between the knees.
    for (auto side: bothSides)
        body.hold(side,
                  {0.055f * body.size, seat + 0.055f, -0.43f * body.size},
                  {-0.35f, -0.55f, -0.75f},
                  {-0.8f, -0.4f, 0.1f},
                  {1.f, -0.25f, 0.35f},
                  0.45f);
}

void readBook(UpperBody& body)
{
    body.lean(radians(8.f), radians(27.f));

    auto seat = body.targets.lower.pelvis.y;

    for (auto side: bothSides)
        body.hold(side,
                  {0.095f * body.size, seat + 0.2f, -0.265f * body.size},
                  {0.12f, 0.68f, -0.74f},
                  {-0.1f, 0.74f, 0.68f},
                  {0.75f, -1.f, 0.4f},
                  0.15f);
}

void leanOnRail(UpperBody& body, const Furniture& furniture)
{
    body.lean(radians(39.f), radians(14.f));

    for (auto side: bothSides)
        body.hold(
            side,
            {0.07f, furniture.railHeight + 0.045f, -furniture.railAhead - 0.05f},
            {-0.75f, -0.35f, -0.5f},
            {-0.4f, -0.75f, 0.3f},
            {1.f, -0.55f, 0.35f},
            0.35f);
}

void eatAtTable(UpperBody& body, const ActivityInput& input)
{
    auto phase = input.seconds / mouthfulSeconds;
    phase -= std::floor(phase);

    auto raised = easeBetween(0.2f, 0.42f, phase) - easeBetween(0.52f, 0.76f, phase);
    auto table = input.furniture.tableHeight;

    body.lean(radians(9.f) + radians(3.f) * raised,
              mix(radians(20.f), radians(9.f), raised));

    body.hold(Side::Left,
              {0.19f, table + 0.03f, -0.33f},
              {-0.55f, -0.04f, -0.8f},
              {0.f, -1.f, 0.f},
              {1.f, -0.5f, 0.4f},
              0.25f);

    auto dipping = HandTarget {};
    auto mouth = body.targets.lower.pelvis.y + 0.5f * body.size;

    body.hold(Side::Right,
              {0.135f, table + 0.115f, -0.315f},
              {-0.35f, -0.35f, -0.9f},
              {-0.8f, -0.35f, 0.3f},
              {1.f, -0.55f, 0.3f},
              0.75f);
    dipping = body.hand(Side::Right);

    body.hold(Side::Right,
              {0.13f, mouth, -0.285f},
              {-0.8f, 0.45f, -0.05f},
              {-0.15f, -0.3f, 1.f},
              {1.f, -0.8f, -0.1f},
              0.75f);

    auto lower = UpperBodyTargets {};
    auto upper = UpperBodyTargets {};
    lower.hands[1] = dipping;
    upper.hands[1] = body.hand(Side::Right);
    body.hand(Side::Right) = interpolate(lower, upper, raised).hands[1];
}

FootTarget footOnFloor(const FigureSkeleton& skeleton,
                       Side side,
                       float outward,
                       float forward,
                       float turnedOut)
{
    auto sign = signOf(side);
    auto foot = FootTarget {};
    foot.ankle = {sign * outward * skeleton.scale(),
                  skeleton.ankleHeight(),
                  -forward * skeleton.scale()};
    foot.rotation = turnY(-sign * radians(turnedOut));
    foot.toes = foot.rotation;
    foot.kneeToward = normalize(Vec3 {sign * 0.12f, 0.3f, -1.f});
    return foot;
}
} // namespace

bool usesOwnLegs(Activity activity)
{
    switch (activity)
    {
        case Activity::SitOnChair:
        case Activity::SitOnStep:
        case Activity::SitReading:
        case Activity::LeanOnRail:
        case Activity::EatAtTable:
            return true;
        default:
            return false;
    }
}

LowerBodyTargets lowerBodyFor(const FigureSkeleton& skeleton,
                              const ActivityInput& input)
{
    auto size = skeleton.scale();
    auto result = LowerBodyTargets {};

    auto place = [&](Side side, float outward, float forward, float turnedOut)
    {
        result.feet[(int) side] =
            footOnFloor(skeleton, side, outward, forward, turnedOut);
    };

    auto sitAt = [&](float seat, float lean)
    {
        result.pelvis = {0.f, seat + pelvisAboveSeat * size, 0.f};
        result.pelvisRotation = turnX(radians(lean));
    };

    switch (input.activity)
    {
        case Activity::SitOnStep:
            sitAt(input.furniture.stepSeatHeight, -3.f);
            place(Side::Left, 0.125f, 0.40f, 9.f);
            place(Side::Right, 0.115f, 0.46f, 9.f);
            break;

        case Activity::LeanOnRail:
            result.pelvis = {-0.015f * size, 0.898f * size, 0.17f * size};
            result.pelvisRotation = turnZ(radians(2.f)) * turnX(-radians(21.f));
            place(Side::Left, 0.10f, -0.16f, 8.f);
            place(Side::Right, 0.13f, 0.03f, 12.f);
            break;

        case Activity::EatAtTable:
            sitAt(input.furniture.chairHeight, 0.f);
            place(Side::Left, 0.11f, 0.36f, 7.f);
            place(Side::Right, 0.10f, 0.28f, 7.f);
            break;

        case Activity::SitReading:
            sitAt(input.furniture.chairHeight, 9.f);
            place(Side::Left, 0.095f, 0.46f, 6.f);
            place(Side::Right, 0.10f, 0.40f, 8.f);
            break;

        default:
            sitAt(input.furniture.chairHeight, 5.f);
            place(Side::Left, 0.105f, 0.41f, 7.f);
            place(Side::Right, 0.105f, 0.44f, 8.f);
            break;
    }

    return result;
}

UpperBodyTargets upperBodyFor(const FigureSkeleton& skeleton,
                              const LowerBodyTargets& lower,
                              const ActivityInput& input)
{
    auto body = UpperBody {skeleton, lower};

    switch (input.activity)
    {
        case Activity::Free:
            walkUpright(body, input, 5.f);
            swingFreely(body, input, Side::Left);
            swingFreely(body, input, Side::Right);
            break;
        case Activity::SitOnChair:
            sitAtEase(body);
            break;
        case Activity::SitOnStep:
            sitForward(body);
            break;
        case Activity::SitReading:
            readBook(body);
            break;
        case Activity::LeanOnRail:
            leanOnRail(body, input.furniture);
            break;
        case Activity::EatAtTable:
            eatAtTable(body, input);
            break;
        case Activity::CarryTray:
            carryTray(body, input);
            break;
        case Activity::CarryBasket:
            carryBasket(body, input);
            break;
        case Activity::CarrySack:
            carrySack(body, input);
            break;
        case Activity::ArmRoundCompanion:
            walkWithCompanion(body, input);
            break;
    }

    return body.targets.upper;
}

bool hasProp(Activity activity)
{
    return activity == Activity::SitReading || activity == Activity::EatAtTable
           || activity == Activity::CarryTray || activity == Activity::CarryBasket
           || activity == Activity::CarrySack;
}

Frame propPlacement(const FigureSkeleton& skeleton,
                    const JointPlacements& joints,
                    Activity activity)
{
    auto size = skeleton.scale();
    auto left = joints.position(Joint::LeftHand);
    auto right = joints.position(Joint::RightHand);
    auto middle = lerp(left, right, 0.5f);
    auto upright = Vec3 {0.f, 1.f, 0.f};

    switch (activity)
    {
        case Activity::EatAtTable:
        {
            const auto& hand = joints.rotation(Joint::RightHand);
            auto fingers = hand * skeleton.restArmDirection(Side::Right);
            auto palm = hand * -skeleton.restArmHinge(Side::Right);
            auto thumb = hand * Vec3 {0.f, 0.f, -1.f};

            // Between the thumb and the forefinger, dipping with the hand.
            auto grip =
                right + (fingers * 0.098f + palm * 0.030f + thumb * 0.030f) * size;
            auto dip = 0.6f * (fingers.y - 0.25f);
            auto spoon =
                normalize(palm * 0.85f + fingers * 0.3f + upright * dip);
            return Frame::fromUpAndForward(
                grip, normalize(across(upright, spoon)), spoon);
        }

        case Activity::CarryTray:
        {
            auto forward = cross(upright, right - left);
            auto tray = Frame::fromUpAndForward(middle, upright, forward);
            return tray.movedTo(tray.pointAlong(0.f, 0.021f * size, 0.115f * size));
        }

        case Activity::CarryBasket:
        {
            auto along = joints.rotation(Joint::RightHand)
                         * skeleton.restArmDirection(Side::Right);
            auto inward = joints.rotation(Joint::RightHand)
                          * skeleton.restArmHinge(Side::Right);
            auto grip = right + (along * 0.112f - inward * 0.022f) * size;
            return Frame::fromUpAndForward(grip, upright, {0.f, 0.f, -1.f});
        }

        case Activity::SitReading:
        {
            auto page = Frame::fromUpAndForward(
                middle,
                normalize(across(joints.position(Joint::Head) - middle,
                                 normalize(right - left))),
                {0.f, 1.f, -1.f});
            return page.movedTo(page.pointAlong(0.f, 0.02f, 0.105f));
        }

        default:
        {
            auto shoulder = joints.frame(Joint::Chest);
            auto offset = skeleton.restPosition(Joint::RightUpperArm)
                          - skeleton.restPosition(Joint::Chest);
            return shoulder.movedTo(shoulder.pointToWorld(offset));
        }
    }
}
} // namespace MissingFigure
