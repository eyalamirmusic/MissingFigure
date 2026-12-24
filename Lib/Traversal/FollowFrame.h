#pragma once

#include "SurfaceNetwork.h"

namespace MissingFigure
{
// A unit or shorter world direction across `up`, from a stick or keys (x right, y
// forward) and the frame they are meant in. Any camera frame will do: looking
// straight along up neither stops nor flips it.
Vec3 wishDirection(const Vec2& move, const Frame& view, const Vec3& up);

// What a camera hangs from: at the walker, its up the walker's up, its forward the
// way the player looks, flattened. It turns only with the surface and by turn(), so
// input held in it follows a cove round.
class FollowFrame
{
public:
    // At once, with nothing left to ease.
    void reset(const Frame& walker);

    // Once per step, after Walker::advance.
    void follow(const Travel& travel, const Frame& walker, float seconds);

    // Positive turns the view left.
    void turn(float yawBy);

    // Read input against this: wishDirection(move, steady(), steady().up).
    const Frame& steady() const { return base; }

    // For the picture: steady(), rolled about its forward by what is not yet eased.
    Frame eased() const;

    float rollLeft() const { return roll; }

    // Turns the horizon later and never fast.
    bool reducedRoll = false;

    // How long an eased roll takes to shrink to about a third.
    static constexpr float rollSeconds = 0.18f;
    static constexpr float reducedRollSeconds = 0.9f;

    // Radians per second, with reducedRoll.
    static constexpr float reducedRollSpeed = radians(25.f);

private:
    Frame base;
    float roll = 0.f;
};
} // namespace MissingFigure
