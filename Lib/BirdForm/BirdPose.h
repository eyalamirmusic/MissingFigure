#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// How a bird holds itself. Angles are radians and the same for both wings; the default
// is the flat spread it is modelled in.
struct BirdPose
{
    // Upward bends, each added to the one before it on the way out.
    float shoulderLift = 0.f;
    float handLift = 0.f;
    float tipLift = 0.f;

    // The hand folding back at the wrist.
    float handSweep = 0.f;

    // Of the outer wing about its length; positive raises the leading edge.
    float twist = 0.f;

    // Of the head and the tail against the shoulders, in lengths of the bird.
    float neckLift = 0.f;
    float tailLift = 0.f;
};

// One whole wingbeat, whatever the effort, so a change of effort never skips.
constexpr float birdBeatSeconds = 0.8f;

// `effort` runs from 0, a glide, to 1, the full stroke. The wings are highest a
// quarter of the way through a beat and lowest at three quarters.
BirdPose birdPoseAt(float seconds, float effort);
} // namespace MissingFigure
