#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// The page's one shape, from docs/studies/reptiles.md: x to the lizard's right, y
// ahead, in hexagon edges. Counter-clockwise from the right cheek, over the snout
// and down the left side; copies of it tile the page without gaps.
constexpr auto tileCornerCount = 88;

const Array<Vec2, tileCornerCount>& tileOutline();

// The point this far round, in corners: 3.5 is midway from corner 3 to corner 4.
Vec2 tileOutlinePoint(float corner);
} // namespace MissingFigure
