#pragma once

#include <Traversal/Route.h>

#include <string_view>

namespace MissingFigure
{
// All that can be walked on in the court, joined where it meets. A floor's patch has
// its origin on a line through the court's, so x and y are two of the court's own
// coordinates; courtStop() does the sums.
//
// The people's has the bare surfaces. The player's is short of every edge that leads
// nowhere, and of everything solid, by the player's own breadth.
const SurfaceNetwork& peoplesGround();
const SurfaceNetwork& playersGround();

// Of the study's units, on a floor or a flight.
RouteStop courtStop(std::string_view surface, const Vec3& study);

// Metres from the middle and up the curve.
RouteStop coveStop(float across, float along);

constexpr auto bodyRadius = 0.22f;
} // namespace MissingFigure
