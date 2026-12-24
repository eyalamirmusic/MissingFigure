#pragma once

#include "BookPassage.h"

namespace MissingFigure
{
// All drawn as one thing, so that no outline comes between the layers of a step. The
// numbers are the desk's, whose objects these become.
constexpr auto passageBookId = std::uint32_t {3};
constexpr auto passageGroundId = std::uint32_t {2};
constexpr auto passagePageTone = 0.78f;

constexpr auto passageWayCount = 10;

// Of feet from the flight and from the outer edge.
constexpr auto passageClearance = 0.3f;

// The flight, piece by piece.
void addPassageStack(BookPassage& passage);

// Flagstones that wear into a page.
void addPassageGround(BookPassage& passage);

void addPassageSurfaces(BookPassage& passage);

// Even stations from the first to the last, with the last in it.
Vector<float> passageStations(float from, float to, float spacing);
} // namespace MissingFigure
