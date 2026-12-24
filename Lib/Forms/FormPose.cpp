#include "FormPose.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// The way down in five even stages: upright, stooping, on hands and feet with the
// back level, and sinking between the elbows. Lengths are the person's own. The
// lizard is lower still, but by then there is little left of this; hips as far down
// as that would fold the thighs right through the seat.
using Keys = Array<float, 5>;

constexpr Keys hipHeights {0.930f, 0.820f, 0.460f, 0.330f, 0.280f};
constexpr Keys hipsBack {0.f, 0.090f, 0.200f, 0.205f, 0.205f};
constexpr Keys hipPitches {0.f, -28.f, -74.f, -62.f, -54.f};
constexpr Keys chestPitches {0.f, -48.f, -101.f, -98.f, -92.f};
constexpr Keys headPitches {0.f, -16.f, -30.f, -34.f, -30.f};

// How far each angle is the pose's and no longer the walk's.
constexpr Keys poseShares {0.f, 0.7f, 1.f, 1.f, 1.f};
constexpr Keys kneesOut {0.05f, 0.12f, 0.4f, 0.9f, 1.f};
constexpr Keys kneesAhead {1.f, 1.f, 0.7f, 0.15f, 0.1f};

float keyed(const Keys& keys, float stage)
{
    auto position = clamp01(stage) * 4.f;
    auto index = std::min((int) position, 3);
    auto amount = position - (float) index;
    auto before = keys[std::max(0, index - 1)];
    auto from = keys[index];
    auto to = keys[index + 1];
    auto after = keys[std::min(4, index + 2)];

    // Never past a key, so nothing dips into the floor between two of them.
    auto slopeBetween = [](float first, float second)
    {
        if (first * second <= 0.f)
            return 0.f;

        auto most = 3.f * std::min(std::abs(first), std::abs(second));
        return std::copysign(std::min(std::abs(first + second) * 0.5f, most), first);
    };

    auto start = index > 0 ? slopeBetween(from - before, to - from) : 0.f;
    auto end = index < 3 ? slopeBetween(to - from, after - to) : 0.f;
    auto square = amount * amount;
    auto cube = square * amount;
    return from + start * (cube - 2.f * square + amount)
           + (to - from) * (3.f * square - 2.f * cube) + end * (cube - square);
}

BodyTargets targetsOf(const FigureSkeleton& skeleton, const FigurePose& pose)
{
    auto placed = skeleton.place(pose);
    auto result = BodyTargets {};

    result.lower.pelvis = placed.position(Joint::Pelvis);
    result.lower.pelvisRotation = placed.rotation(Joint::Pelvis);
    result.upper.chest = placed.rotation(Joint::Chest);
    result.upper.head = placed.rotation(Joint::Head);

    for (auto side: {Side::Left, Side::Right})
    {
        auto at = [&](Joint left) { return placed.position(jointOn(side, left)); };
        auto turnOf = [&](Joint left)
        { return placed.rotation(jointOn(side, left)); };

        // The way a joint sticks out from the line between the limb's two ends.
        auto bend = [&](Joint from, Joint middle, Joint to, const Vec3& otherwise)
        {
            auto line = normalize(at(to) - at(from));
            auto out = across(at(middle) - at(from), line);
            return normalize(normalize(out) * std::min(1.f, length(out) * 50.f)
                             + otherwise * 0.05f);
        };

        auto& foot = result.lower.feet[(int) side];
        foot.ankle = at(Joint::LeftFoot);
        foot.rotation = turnOf(Joint::LeftFoot);
        foot.toes = turnOf(Joint::LeftToes);
        foot.kneeToward = bend(
            Joint::LeftThigh, Joint::LeftShin, Joint::LeftFoot, {0.f, 0.f, -1.f});

        auto& hand = result.upper.hands[(int) side];
        hand.wrist = at(Joint::LeftHand);
        hand.rotation = turnOf(Joint::LeftHand);
        hand.elbowToward = bend(Joint::LeftUpperArm,
                                Joint::LeftForearm,
                                Joint::LeftHand,
                                {0.f, 0.f, 1.f});
        hand.curl = 0.28f;
        hand.thumbCurl = 0.1f;
    }

    return result;
}
} // namespace

FigurePose poseOnTheWayDown(const FigureSkeleton& skeleton,
                            const FigurePose& walk,
                            const PerFormLimb<FormFoot>& feet,
                            float stage,
                            float size)
{
    auto scale = skeleton.scale();
    auto upright = targetsOf(skeleton, walk);
    auto targets = upright;

    // What is left of the walk's own sway shrinks as the pose takes over.
    auto share = keyed(poseShares, stage);
    auto pitched = [&](const Quat& walking, const Keys& pitches)
    { return turnX(radians(keyed(pitches, stage))) * slerp(walking, {}, share); };

    auto lowest = keyed(hipHeights, stage);
    auto drop = lowest / hipHeights[0];
    targets.lower.pelvis = {upright.lower.pelvis.x * (1.f - share),
                            upright.lower.pelvis.y * drop,
                            upright.lower.pelvis.z * (1.f - share)
                                + keyed(hipsBack, stage) * scale};
    targets.lower.pelvisRotation = pitched(upright.lower.pelvisRotation, hipPitches);
    targets.upper.chest = pitched(upright.upper.chest, chestPitches);
    targets.upper.head = pitched(upright.upper.head, headPitches);

    for (auto side: {Side::Left, Side::Right})
    {
        auto sign = signOf(side);
        auto index = (int) side;
        const auto& hind = feet[index + 2];
        const auto& fore = feet[index];

        auto& foot = targets.lower.feet[index];
        auto sole = hind.placement.position / size;
        const auto& up = hind.placement.up;
        const auto& toes = hind.placement.forward;
        auto turn = hind.placement.rotation();

        // Someone smaller still stands on the ground the walk put the shoes on.
        foot.ankle.x /= size;
        foot.ankle.z /= size;
        foot.ankle =
            lerp(foot.ankle,
                 sole + up * skeleton.ankleHeight() - toes * (0.02f * scale),
                 hind.grip);
        foot.rotation = slerp(foot.rotation, turn, hind.grip);
        foot.toes = slerp(foot.toes, turn, hind.grip);
        foot.kneeToward = normalize(
            lerp(foot.kneeToward,
                 {sign * keyed(kneesOut, stage), 0.2f, -keyed(kneesAhead, stage)},
                 share));

        // An arm hangs from the shoulder until the hand is down.
        auto& hand = targets.upper.hands[index];
        auto hanging = shoulderPosition(skeleton, targets, side)
                       + upright.upper.hands[index].wrist
                       - shoulderPosition(skeleton, upright, side);
        hanging.y = std::max(hanging.y, 0.07f * scale);

        auto palmUp = fore.placement.up;
        auto fingers = fore.placement.forward;
        auto wrist = fore.placement.position / size + palmUp * (0.018f * scale)
                     - fingers * (0.066f * scale);

        // From too high for the palm the fingertips come down first, and the hand
        // lies down behind them as the shoulder sinks.
        auto handLength = 0.17f * scale;
        auto armReach = 0.98f * skeleton.armLength();
        auto fromShoulder = shoulderPosition(skeleton, targets, side) - wrist;
        auto above = dot(fromShoulder, palmUp);
        auto beside = lengthSquared(fromShoulder) - above * above;
        auto lacking =
            above
            - std::sqrt(std::max(0.0025f * scale, armReach * armReach - beside));

        // Gradually at both ends, so the elbow neither locks nor snaps loose.
        constexpr auto softness = 0.25f;
        auto lift = lacking / handLength;
        auto raised = 0.5f * (lift + std::sqrt(lift * lift + softness * softness));
        auto tilt = 1.35f * std::tanh(raised);
        auto tips = wrist + fingers * handLength;
        auto pointing = fingers * std::cos(tilt) - palmUp * std::sin(tilt);
        palmUp = palmUp * std::cos(tilt) + fingers * std::sin(tilt);
        fingers = pointing;
        wrist = tips - fingers * handLength;

        hand.wrist = lerp(hanging, wrist, fore.grip);
        hand.rotation = slerp(hand.rotation,
                              handRotation(skeleton, side, fingers, -palmUp),
                              fore.grip);
        hand.elbowToward =
            normalize(lerp(hand.elbowToward, {sign * 1.f, 0.3f, 0.7f}, share));
        hand.curl = mix(hand.curl, 0.f, fore.grip);
        hand.thumbCurl = mix(hand.thumbCurl, -0.15f, fore.grip);
    }

    // At the very start it is the walk itself, to the last joint.
    auto solved = solvePose(skeleton, targets);
    return interpolate(walk, solved, easeBetween(0.f, 0.08f, stage));
}
} // namespace MissingFigure
