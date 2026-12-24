#pragma once

#include "Journey.h"

#include <Core/MeshData.h>
#include <Core/SceneLight.h>

namespace MissingFigure
{
// Metres, across and up the sheet.
constexpr auto mapSheetSize = Vec2 {1.2f, 0.84f};

struct MapPrint
{
    // Lies across the frame it is placed by, its middle on the position: x runs to
    // the right, the top of the sheet is forward, and it is read from above.
    MeshData mesh;

    // The middle of the player's outline, in metres right and up the sheet.
    Vec2 player;
};

// The same journey always gives the same print. Print again when it changes.
MapPrint printMap(const Journey& journey);

// So the ink is black and the paper white wherever the sheet is.
SceneLight mapLight(const Frame& sheet);
} // namespace MissingFigure
