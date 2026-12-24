#pragma once

#include <Core/Frame.h>

namespace MissingFigure
{
// What is left of a heading once room is made for the `others`: whoever would walk
// into one of them goes round instead.
Vec3 wayRoundOthers(const Frame& here,
                    const Vec3& heading,
                    const Vector<Frame>& others);
} // namespace MissingFigure
