#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// A rotation in a patch's plane is a unit Vec2 (cosine, sine), counter-clockwise
// seen from above. {1, 0} is no turn.
Vec2 turnOf(float radians);

// -pi to pi.
float angleOf(const Vec2& turn);

Vec2 turnedBy(const Vec2& direction, const Vec2& turn);

// The turn taking one unit vector onto another.
Vec2 turnBetween(const Vec2& from, const Vec2& to);
} // namespace MissingFigure
