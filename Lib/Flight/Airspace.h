#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// Where one may fly: all that is within `radius` of the level line between two
// points, given as world x and z. The same point twice makes a circle.
struct Airspace
{
    Vec2 nearestOnLine(const Vec2& level) const;

    // Metres to the side of the region; negative outside it.
    float room(const Vec2& level) const;

    bool contains(const Vec3& world, float allowed = 0.f) const;

    Vec2 from;
    Vec2 to;

    // At least three of FlightLimits::turningRadius().
    float radius = 90.f;

    // World heights. The lowest clears everything that stands in the region.
    float lowest = 8.f;
    float highest = 40.f;
};

inline Vec2 levelOf(const Vec3& world)
{
    return {world.x, world.z};
}
} // namespace MissingFigure
