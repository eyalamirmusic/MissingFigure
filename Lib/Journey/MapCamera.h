#pragma once

#include "MapPrint.h"

#include <Core/CameraView.h>

namespace MissingFigure
{
// Opening the map. The eye backs away from the player and out through the paper, by
// the break in their outline, until the whole sheet is in view. It never turns, so
// the way back is the same line and ends on the very pose it left.
class MapCamera
{
public:
    // `player` is MapPrint::player; `aspect` is the picture's width over height.
    MapCamera(const CameraView& presentView, const Vec2& player, float aspect);

    // 0 is the present view, bit for bit; 1 has the whole sheet in it.
    CameraView viewAt(float progress) const;

    // Until then draw the world, and from then on the sheet and nothing else.
    static bool isOnSheet(float progress) { return progress >= passing; }

    // Where MapPrint::mesh goes.
    const Frame& sheet() const { return sheetFrame; }

    static constexpr float passing = 0.2f;

private:
    CameraView present;
    Frame sheetFrame;
    Vec2 player;
    float farthest = 1.f;
};
} // namespace MissingFigure
