#include "PanelledDoor.h"

#include "GardenShapes.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto liningThickness = 0.045f;
constexpr auto leafThickness = 0.046f;
constexpr auto leafGap = 0.004f;
constexpr auto floorGap = 0.012f;

// How far behind the wall's near face the middle of a shut leaf stands.
constexpr auto leafSetBack = 0.07f;

constexpr auto borderWidth = 0.095f;
constexpr auto bottomRailHeight = 0.2f;
constexpr auto archSegments = 14;

// The doorway pulled in by `inset`: up the left jamb, over, and down the right.
Vector<Vec2> doorwayPath(const DoorShape& shape, float inset, float bottom)
{
    auto half = shape.openingWidth * 0.5f;
    auto side = half - inset;
    auto path = Vector<Vec2> {{-side, bottom}};

    if (shape.archRise <= 0.f)
    {
        path.add({-side, shape.openingHeight - inset});
        path.add({side, shape.openingHeight - inset});
    }
    else
    {
        auto rise = shape.archRise;
        auto fullRadius = (half * half + rise * rise) / (2.f * rise);
        auto radius = fullRadius - inset;
        auto centre = shape.openingHeight - fullRadius;

        auto reach = std::asin(std::min(1.f, side / radius));

        for (auto segment = 0; segment <= archSegments; ++segment)
        {
            auto angle = reach * ((float) segment * 2.f / archSegments - 1.f);
            path.add({radius * std::sin(angle), centre + radius * std::cos(angle)});
        }
    }

    path.add({side, bottom});
    return path;
}

void addUprightBox(MeshData& mesh,
                   const Vec2& low,
                   const Vec2& high,
                   float depth,
                   const SurfaceStyle& style)
{
    if (high.x - low.x < 0.01f || high.y - low.y < 0.01f)
        return;

    addBox(mesh,
           Frame::at({(low.x + high.x) * 0.5f, (low.y + high.y) * 0.5f, 0.f}),
           {high.x - low.x, high.y - low.y, depth},
           style);
}

DoorShape leafShape(const DoorShape& shape)
{
    auto leaf = shape;
    leaf.openingWidth =
        (shape.openingWidth - 2.f * (liningThickness + leafGap)) / shape.leafCount;
    leaf.openingHeight = shape.openingHeight - liningThickness - leafGap;
    return leaf;
}

void addHandle(MeshData& mesh, const Vec3& centre, const SurfaceStyle& style)
{
    for (auto face: {-1.f, 1.f})
    {
        auto base =
            Frame::fromUpAndForward(centre, {0.f, 0.f, face}, {0.f, 1.f, 0.f});
        addLathe(mesh,
                 base,
                 {{0.028f, 0.012f},
                  {0.028f, 0.029f},
                  {0.012f, 0.034f},
                  {0.011f, 0.055f},
                  {0.026f, 0.064f},
                  {0.031f, 0.077f},
                  {0.024f, 0.091f},
                  {0.008f, 0.096f}},
                 14,
                 style);
    }
}
} // namespace

void addDoorSurround(MeshData& mesh,
                     const DoorShape& shape,
                     const SurfaceStyle& style)
{
    // Bedded a little into the wall, so no face lies on the hole's own.
    addUprightBand(mesh,
                   {},
                   {.outer = doorwayPath(shape, -0.02f, 0.f),
                    .inner = doorwayPath(shape, liningThickness, 0.f),
                    .near = -0.018f,
                    .far = 0.17f},
                   style);

    addUprightBand(mesh,
                   {},
                   {.outer = doorwayPath(shape, -0.085f, 0.f),
                    .inner = doorwayPath(shape, 0.012f, 0.f),
                    .near = -0.032f,
                    .far = 0.03f},
                   style);

    // The stop the leaf shuts against.
    auto stop = leafSetBack - leafThickness * 0.5f - leafGap;
    addUprightBand(mesh,
                   {},
                   {.outer = doorwayPath(shape, liningThickness - 0.01f, 0.f),
                    .inner = doorwayPath(shape, liningThickness + 0.016f, 0.f),
                    .near = stop - 0.024f,
                    .far = stop},
                   style);

    addBox(mesh,
           Frame::at(localPoint(0.f, 0.004f, 0.07f)),
           {shape.openingWidth - 2.f * liningThickness + 0.01f, 0.008f, 0.2f},
           style);
}

Vec3 doorLeafSize(const DoorShape& shape)
{
    auto leaf = leafShape(shape);
    return {leaf.openingWidth, leaf.openingHeight, leafThickness};
}

void addDoorLeaf(MeshData& mesh,
                 const DoorShape& shape,
                 DoorHinge hinge,
                 const SurfaceStyle& style)
{
    auto leaf = leafShape(shape);
    auto width = leaf.openingWidth;
    auto half = width * 0.5f;
    auto door = MeshData {};

    addUprightBand(door,
                   {},
                   {.outer = doorwayPath(leaf, 0.f, floorGap),
                    .inner = doorwayPath(leaf, borderWidth, bottomRailHeight),
                    .near = -leafThickness * 0.5f,
                    .far = leafThickness * 0.5f,
                    .isClosed = true},
                   style);

    auto panelStyle = style;
    panelStyle.tone = style.tone * 0.86f;

    // Laid flat, the outline runs counter-clockwise, as a slab wants it.
    auto path = doorwayPath(leaf, 0.03f, floorGap + 0.03f);
    auto outline = Vector<Vec2> {};

    for (auto index = path.size() - 1; index >= 0; --index)
        outline.add(path[index]);

    addSlab(door,
            Frame::fromUpAndForward({}, {0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}),
            outline,
            -0.009f,
            0.009f,
            panelStyle,
            {0.f, 1.f});

    auto innerSide = half - borderWidth;
    auto springing = leaf.openingHeight - std::max(leaf.archRise, borderWidth);
    auto crown = leaf.openingHeight - borderWidth * 0.5f;
    auto tierCount = leaf.openingHeight > 2.8f ? 3 : 2;
    auto railHalf = 0.055f;
    auto stileHalf = 0.04f;

    auto railAt = [&](int tier)
    {
        if (tier == 0)
            return bottomRailHeight;

        if (tier == tierCount)
            return springing;

        auto lockRail = shape.handleHeight - 0.1f;
        return tier == 1 ? lockRail : lockRail + (springing - lockRail) * 0.58f;
    };

    addUprightBox(door,
                  {-stileHalf, bottomRailHeight - 0.02f},
                  {stileHalf, crown},
                  leafThickness - 0.006f,
                  style);

    for (auto tier = 1; tier < tierCount; ++tier)
        addUprightBox(door,
                      {-innerSide - 0.02f, railAt(tier) - railHalf},
                      {innerSide + 0.02f, railAt(tier) + railHalf},
                      leafThickness - 0.003f,
                      style);

    for (auto tier = 0; tier < tierCount; ++tier)
        for (auto side: {-1.f, 1.f})
        {
            auto margin = 0.035f;
            auto low = railAt(tier) + (tier > 0 ? railHalf : 0.f) + margin;
            auto high =
                railAt(tier + 1) - (tier + 1 < tierCount ? railHalf : 0.f) - margin;
            auto from = side * (stileHalf + margin);
            auto to = side * (innerSide - margin);

            addUprightBox(door,
                          {std::min(from, to), low},
                          {std::max(from, to), high},
                          0.032f,
                          style);
        }

    auto freeSide = hinge == DoorHinge::Left ? 1.f : -1.f;
    auto metal = style;
    metal.tone = 0.22f;
    metal.medium = Medium::Stone;
    addHandle(door, {freeSide * (half - 0.055f), shape.handleHeight, 0.f}, metal);

    for (auto part: {0.12f, 0.5f, 0.86f})
        addCylinder(door,
                    Frame::at({-freeSide * half, springing * part, 0.f}),
                    0.011f,
                    0.11f,
                    8,
                    metal);

    mesh.append(door, Frame::at({freeSide * half, 0.f, 0.f}));
}

Frame doorHinge(const DoorShape& shape, DoorHinge hinge)
{
    auto side = shape.openingWidth * 0.5f - liningThickness - leafGap;
    return Frame::at(
        localPoint(hinge == DoorHinge::Left ? -side : side, 0.f, leafSetBack));
}

Frame openedDoor(const Frame& hingeLine, DoorHinge hinge, float openAngle)
{
    auto turn = hinge == DoorHinge::Left ? openAngle : -openAngle;
    return Frame::fromUpAndForward(
        hingeLine.position,
        hingeLine.up,
        hingeLine.turnedAbout(hingeLine.up, turn).forward);
}
} // namespace MissingFigure
