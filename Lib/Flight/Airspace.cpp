#include "Airspace.h"

#include <algorithm>

namespace MissingFigure
{
Vec2 Airspace::nearestOnLine(const Vec2& level) const
{
    auto line = to - from;
    auto squared = lengthSquared(line);

    if (squared == 0.f)
        return from;

    return from + line * std::clamp(dot(level - from, line) / squared, 0.f, 1.f);
}

float Airspace::room(const Vec2& level) const
{
    return radius - distance(level, nearestOnLine(level));
}

bool Airspace::contains(const Vec3& world, float allowed) const
{
    return room(levelOf(world)) >= -allowed && world.y >= lowest - allowed
           && world.y <= highest + allowed;
}
} // namespace MissingFigure
