#pragma once

#include <Core/Maths.h>

#include <functional>

namespace MissingFigure
{
struct SheetTriangle
{
    int a = 0;
    int b = 0;
    int c = 0;
};

// Counter-clockwise in the sheet's coordinates.
struct SheetTriangulation
{
    Vector<Vec2> points;
    Vector<SheetTriangle> triangles;
};

// A rectangle of the sheet whose triangles never straddle a drawn line.
struct SheetRegion
{
    Vec2 lowest;
    Vec2 highest;

    // Closed. Each needs a point wherever it crosses a crease or a level edge of the
    // rectangle; parts outside are ignored.
    Vector<Vector<Vec2>> outlines;

    // Level lines strictly inside, from edge to edge.
    Vector<float> creases;

    // Metres between points away from the lines.
    std::function<float(const Vec2&)> spacing;
};

// Points on a level edge depend only on the outlines crossing it, so two regions
// sharing an edge match along it.
SheetTriangulation triangulate(const SheetRegion& region);
} // namespace MissingFigure
