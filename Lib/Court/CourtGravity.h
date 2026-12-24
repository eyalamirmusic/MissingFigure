#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// The study measures the court in stair rises. Everything the court and its gardens
// hand out is in metres; divide by this to compare a position with
// docs/studies/relativity.md.
inline constexpr auto courtUnit = 0.29f;

// The study's three groups, by which way they stand.
enum class CourtGravity
{
    // Up is +y: the player's.
    A,

    // Up is -x.
    B,

    // Up is +z.
    C
};

constexpr Vec3 courtUp(CourtGravity gravity)
{
    switch (gravity)
    {
        case CourtGravity::B:
            return {-1.f, 0.f, 0.f};

        case CourtGravity::C:
            return {0.f, 0.f, 1.f};

        case CourtGravity::A:
            break;
    }

    return {0.f, 1.f, 0.f};
}
} // namespace MissingFigure
