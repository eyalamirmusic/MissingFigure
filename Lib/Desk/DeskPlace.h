#pragma once

#include "DeskLayout.h"

#include <World/NamedViews.h>

namespace MissingFigure
{
// Everything on the desk, without the page's tiles whose lizards are up and about.
// Their paper and its construction lines stay. The small book may be put elsewhere
// than the print has it, for a place that needs the room.
MeshData buildDeskMesh(const Vector<int>& missingTiles = {},
                       const Vec3& smallBookMovedBy = {});

// The desk itself and the room round it, already in place. Drawn apart from the
// still life, because the renderer fits its shadows to the static mesh.
MeshData buildRoomMesh();

// Nothing moves here yet; looking and zooming turn the camera about its target.
OwningPointer<Place>
    makeDeskPlace(const OrbitCamera& camera = deskReferenceCamera());

// "reptiles", seen as the print is.
const Vector<NamedView>& deskNamedViews();
} // namespace MissingFigure
