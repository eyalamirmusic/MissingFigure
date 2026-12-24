#include "BirdPose.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
BirdPose birdPoseAt(float seconds, float effort)
{
    auto strength = std::clamp(effort, 0.f, 1.f);
    auto beats = seconds / birdBeatSeconds;
    auto phase = twoPi * (beats - std::floor(beats));

    // Above zero while the wings rise. The hand comes after the arm.
    auto height = std::sin(phase);
    auto rising = std::cos(phase);
    auto handRising = std::cos(phase - 0.45f);
    auto folding = 0.5f + 0.5f * handRising;

    // Even a glide breathes a little.
    constexpr auto stillness = 0.03f;
    auto stroke = stillness + (1.f - stillness) * strength;

    // The glide is a shallow bow: up from the shoulder, down from the wrist.
    auto pose = BirdPose {};
    pose.shoulderLift = 0.17f - 0.03f * strength + 0.62f * stroke * height;
    pose.handLift = -0.2f + 0.08f * strength - 0.4f * stroke * handRising;
    pose.tipLift = 0.1f - 0.22f * stroke * handRising;
    pose.handSweep = 0.05f + 0.42f * stroke * folding * folding;
    pose.twist = 0.02f + 0.2f * stroke * rising;

    // The body sinks as the wings rise; head and tail stay behind.
    pose.neckLift = 0.01f * stroke * rising;
    pose.tailLift = 0.006f * stroke * rising;
    return pose;
}
} // namespace MissingFigure
