#pragma once

#include "Activities.h"

#include <Core/MeshData.h>

namespace MissingFigure
{
// Each appends closed solids in the prop's own frame, to be drawn at the frame
// that Figure::propFrame() gives.

// The frame is at the middle of the tray's underside.
void addTrayWithGlasses(MeshData& mesh, std::uint32_t objectId);

// Open, with the frame's up out of the pages and forward toward their top.
void addOpenBook(MeshData& mesh, std::uint32_t objectId);

// Hangs from the frame, which is where the handle is gripped.
void addBasket(MeshData& mesh, std::uint32_t objectId);

// Lies over the right shoulder, where the frame is, and down the back.
void addSack(MeshData& mesh, std::uint32_t objectId);

// Pinched at the frame, with the bowl forward.
void addSpoon(MeshData& mesh, std::uint32_t objectId);

// What the activity needs, or nothing.
MeshData propMesh(Activity activity, std::uint32_t objectId);
} // namespace MissingFigure
