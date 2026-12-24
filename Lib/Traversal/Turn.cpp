#include "Turn.h"

#include <cmath>

namespace MissingFigure
{
Vec2 turnOf(float radians)
{
    return {std::cos(radians), std::sin(radians)};
}

float angleOf(const Vec2& turn)
{
    return std::atan2(turn.y, turn.x);
}

Vec2 turnedBy(const Vec2& direction, const Vec2& turn)
{
    return {direction.x * turn.x - direction.y * turn.y,
            direction.x * turn.y + direction.y * turn.x};
}

Vec2 turnBetween(const Vec2& from, const Vec2& to)
{
    return turnedBy(to, {from.x, -from.y});
}
} // namespace MissingFigure
