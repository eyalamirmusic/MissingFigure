#include "FollowFrame.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
Vec3 flattened(const Vec3& direction, const Vec3& up)
{
    return direction - up * dot(direction, up);
}

// Its axis, as long as its angle.
Vec3 rotationVector(const Quat& rotation)
{
    auto axis = rotation.w < 0.f ? -rotation.xyz() : rotation.xyz();
    auto sine = length(axis);

    if (sine < 1.e-6f)
        return axis * 2.f;

    return axis * (2.f * std::atan2(sine, std::abs(rotation.w)) / sine);
}
} // namespace

Vec3 wishDirection(const Vec2& move, const Frame& view, const Vec3& up)
{
    // The view's right outlasts its forward when looking along up; its forward
    // outlasts its right when rolled on its side.
    auto forward = cross(up, view.right()) * 2.f + flattened(view.forward, up);
    auto level = Frame::fromUpAndForward({}, up, forward);
    auto wish = level.right() * move.x + level.forward * move.y;
    auto size = length(wish);

    return size > 1.f ? wish / size : wish;
}

void FollowFrame::reset(const Frame& walker)
{
    base = walker;
    roll = 0.f;
}

void FollowFrame::follow(const Travel& travel, const Frame& walker, float seconds)
{
    // Through a mapped join the eased horizon goes along with the world, so only the
    // surface's own turn is left to ease.
    auto turnBySurface = (travel.mapped.inverse() * travel.carried).rotation();
    auto rolled = dot(rotationVector(turnBySurface), base.forward);
    auto forward = travel.carried.directionToWorld(base.forward);

    roll = std::remainder(roll - rolled, twoPi);
    base = Frame::fromUpAndForward(walker.position, walker.up, forward);

    auto shrunk =
        roll * std::exp(-seconds / (reducedRoll ? reducedRollSeconds : rollSeconds));

    if (reducedRoll)
    {
        auto most = reducedRollSpeed * seconds;
        shrunk = std::clamp(shrunk, roll - most, roll + most);
    }

    roll = shrunk;
}

void FollowFrame::turn(float yawBy)
{
    base = base.turnedAbout(base.up, yawBy);
}

Frame FollowFrame::eased() const
{
    return base.turnedAbout(base.forward, roll);
}
} // namespace MissingFigure
