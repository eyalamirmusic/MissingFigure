#include "Walker.h"

#include "Turn.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
Vec2 toPatch(const Frame& axes, const Vec3& world)
{
    return {dot(world, axes.right()), dot(world, axes.forward)};
}

Frame facing(const Frame& axes, const Vec2& heading)
{
    return {axes.position,
            axes.up,
            normalize(axes.right() * heading.x + axes.forward * heading.y)};
}

Vec2 turnedTowards(const Vec2& from, const Vec2& to, float mostRadians)
{
    auto turn = angleOf(turnBetween(from, to));

    if (std::abs(turn) <= mostRadians)
        return to;

    return normalize(turnedBy(from, turnOf(std::copysign(mostRadians, turn))));
}
} // namespace

Walker::Walker(const SurfaceNetwork& networkToUse)
    : network(&networkToUse)
{
}

bool Walker::place(const WalkerPose& pose)
{
    auto index = network->find(pose.patch);

    if (index < 0)
        return false;

    point = {index, network->patch(index).clampedInside(pose.position)};
    heading = normalize(pose.heading);

    if (lengthSquared(heading) == 0.f)
        heading = {0.f, 1.f};

    // Until a first safe pose, anywhere is better than nowhere.
    if (safe.patch.empty())
        safe = this->pose();

    rememberIfSafe();
    return true;
}

bool Walker::placeNear(const Frame& world, float within)
{
    auto nearest = network->closestTo(world, within);

    if (!nearest)
        return false;

    return place({network->patch(nearest->patch).id,
                  nearest->position,
                  toPatch(network->axesAt(*nearest), world.forward)});
}

Travel Walker::advance(const Vec3& wishDirectionWorld, float speed, float seconds)
{
    assert(isPlaced());

    auto wish = toPatch(network->axesAt(point), wishDirectionWorld);
    auto strength = std::min(length(wishDirectionWorld), 1.f);

    // Nearly straight into or out of the ground: what is left has no direction.
    if (length(wish) <= 0.02f * length(wishDirectionWorld))
        strength = 0.f;

    auto travel =
        network->walk(point, wish, std::max(strength * speed * seconds, 0.f));

    if (strength > 0.f)
        heading = turnSpeed > 0.f
                      ? turnedTowards(heading, normalize(wish), turnSpeed * seconds)
                      : normalize(wish);

    heading = normalize(turnedBy(heading, travel.turned));
    point = travel.end;
    rememberIfSafe();

    return travel;
}

Frame Walker::frame() const
{
    return facing(network->axesAt(point), heading);
}

Frame Walker::footFrame(float alongRight, float alongForward) const
{
    auto offset =
        turnedBy(Vec2 {alongRight, alongForward}, turnBetween({0.f, 1.f}, heading));
    auto step = network->walk(point, offset, length(offset));

    return facing(network->axesAt(step.end), turnedBy(heading, step.turned))
        .movedTo(network->treadPointAt(step.end));
}

const std::string& Walker::patchId() const
{
    return network->patch(point.patch).id;
}

WalkerPose Walker::pose() const
{
    return {patchId(), point.position, heading};
}

bool Walker::returnToSafePose()
{
    return place(WalkerPose {safe});
}

void Walker::rememberIfSafe()
{
    if (!network->patch(point.patch).transitional)
        safe = pose();
}
} // namespace MissingFigure
