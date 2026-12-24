#pragma once

#include <Core/Frame.h>

namespace MissingFigure
{
// The middle of someone, from the shins to the head, whichever way up they are.
struct BodyAxis
{
    static BodyAxis of(const Frame& standing);

    Vec3 low;
    Vec3 high;
};

// The shortest way from the one to the other.
Vec3 shortestWay(const BodyAxis& from, const BodyAxis& to);

// Whether both have the same gravity. True for someone without an up, of whom only
// the place is known.
bool standAlike(const Frame& one, const Frame& other);
} // namespace MissingFigure
