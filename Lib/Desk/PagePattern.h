#pragma once

#include "PlanShapes.h"

#include <Core/MeshData.h>

namespace MissingFigure
{
// The drawing in the open sketchbook: one lizard repeated by thirds of a turn, in
// three grays. All points are world points lying on the page.

enum class TileGray
{
    White,
    Middle,
    Dark
};

struct PageTile
{
    int index = 0;
    TileGray gray = TileGray::White;
    float tone = 0.8f;

    // Its hexagon's centre.
    Vec3 centre;

    // Up off the page, forward from the lizard's tail to its head.
    Frame frame;

    // Of the pattern's drawing, counter-clockwise seen from above, in radians.
    float rotation = 0.f;

    // 88 points, counter-clockwise seen from above; neighbours have the very same
    // points along the edge they share. Runs past the page where the page cuts the
    // tile off, and then `isWhole` is false.
    Vector<Vec3> outline;
    bool isWhole = true;
};

int pageTileCount();
const PageTile& tileAt(int index);

// The tile under the point, or else the one with the nearest centre.
const PageTile& nearestTile(const Vec3& pagePoint);

// The part of the patterned page that may be drawn on.
const Plan& drawnRegion();

// One tile as drawn: its gray, the outline's inner half and the lines inside it.
void addPageTile(MeshData& mesh, int index);

// The drawing's hexagons, which stay on the paper when a lizard leaves.
void addPageConstruction(MeshData& mesh);

constexpr auto firstPageTileObjectId = std::uint32_t {200};
} // namespace MissingFigure
