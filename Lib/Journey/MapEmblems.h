#pragma once

#include "Journey.h"
#include "MapInk.h"

namespace MissingFigure
{
// Clears its own paper first, so it stands in front of the ground.
void drawEmblem(MapInk& ink, const WorldPlace& place, const Journey& journey);

// The fold: the tail of the lizard in the panel, run on across the water.
void drawCrease(MapInk& ink, const MapLine& line);

// Closed, about a unit high, standing on the origin.
const MapLine& playerOutline(PlayerForm form);
} // namespace MissingFigure
