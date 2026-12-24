#pragma once

#include <Core/MeshData.h>
#include <Traversal/Route.h>

namespace MissingFigure
{
// The bridges of deskGround() are made for its lizards, who stretch over them. Under
// one a third as long they would be empty air, so a strip of paper lies folded where
// the round leaves the things it goes over. In the site's coordinates.
void addPaperStrip(MeshData& mesh,
                   const SurfaceNetwork& network,
                   const Vector<RouteStop>& round);

// Whether any of the patch's ground has nothing right under it.
bool isOverAir(const SurfacePatch& patch);
} // namespace MissingFigure
