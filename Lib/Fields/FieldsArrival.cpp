#include "FieldsArrival.h"

#include "FieldsTowns.h"

#include <Core/MeshShapes.h>

namespace MissingFigure
{
namespace
{
constexpr auto upward = Vec3 {0.f, 1.f, 0.f};

// From the barn's middle along its ridge: between two windows, with the whole passage
// inside the walls.
constexpr auto doorAlong = 1.2f;

// As a VestibuleDoor is by itself.
constexpr auto doorHalfWidth = 0.525f;
constexpr auto doorHeight = 1.9f;

constexpr auto frameWidth = 0.14f;
constexpr auto frameDepth = 0.12f;
constexpr auto frameObject = 970u;

// The yard, clear of the posts of the gate and of the barn's wall.
constexpr auto yardHalfWidth = 0.85f;
constexpr auto yardFromWall = 0.4f;

struct LandEdge
{
    EdgeName name;
    Vec3 middle;
    Vec3 along;
};

// The one the door looks at from close by.
std::optional<LandEdge> edgeBefore(const Frame& door, const SurfaceNetwork& network)
{
    constexpr auto farthest = 3.f;

    for (const auto& patch: network.patches())
    {
        if (patch.id != "fields.front")
            continue;

        for (auto index = 0; index < patch.edgeCount(-1); ++index)
        {
            const auto& edge = patch.edges[index];
            auto from = patch.axesAt(edge.pointAt(0.f)).position;
            auto to = patch.axesAt(edge.pointAt(edge.length)).position;
            auto along = normalize(to - from);
            auto share = dot(door.position - from, along);
            auto middle = from + along * share;

            if (share > yardHalfWidth && share < edge.length - yardHalfWidth
                && distance(middle, door.position) < farthest)
                return LandEdge {{patch.id, index}, middle, along};
        }
    }

    return std::nullopt;
}
} // namespace

Frame fieldsBarnDoor()
{
    const auto barn = fieldsFarmsteads()[0];
    auto place = barn.plot.at(doorAlong, barn.farm.half.y, fieldsGroundLift);
    auto outward = barn.plot.direction(0.f, 1.f);

    // The day's barn is the night's in the mirror.
    place.x = -place.x;
    outward.x = -outward.x;
    return Frame::fromUpAndForward(place, upward, outward);
}

void addFieldsBarnDoor(MeshData& mesh)
{
    constexpr auto sunk = 0.1f;
    constexpr auto style = SurfaceStyle {
        .tone = 0.92f, .medium = Medium::Paper, .objectId = frameObject};

    auto door = fieldsBarnDoor();
    auto middle = doorHalfWidth + frameWidth * 0.5f;

    for (auto side: {-1.f, 1.f})
        addBox(mesh,
               door.movedTo(
                   door.pointAlong(side * middle, (doorHeight - sunk) * 0.5f, 0.f)),
               {frameWidth, doorHeight + sunk, frameDepth},
               style);

    addBox(mesh,
           door.movedTo(door.pointAlong(0.f, doorHeight + frameWidth * 0.5f, 0.f)),
           {(doorHalfWidth + frameWidth) * 2.f, frameWidth, frameDepth},
           style);
}

bool addFieldsYard(SurfaceNetwork& network)
{
    auto door = fieldsBarnDoor();
    auto edge = edgeBefore(door, network);

    if (!edge)
        return false;

    auto along = edge->along * (dot(edge->along, door.right()) < 0.f ? -1.f : 1.f);
    auto points = Vector<Vec3> {edge->middle - along * yardHalfWidth,
                                door.pointAlong(-yardHalfWidth, 0.f, yardFromWall),
                                door.pointAlong(yardHalfWidth, 0.f, yardFromWall),
                                edge->middle + along * yardHalfWidth};

    auto yard = FloorPatch {};
    yard.id = fieldsYard;
    yard.frame = door;

    // Counter-clockwise, seen by someone looking out: from the land's left corner.
    for (auto index = 0; index < points.size(); ++index)
    {
        auto local = door.pointToLocal(points[index]);
        yard.corners.add({local.x, -local.z});
    }

    network.add(yard);
    constexpr auto toLand = 3;
    return network.join(edge->name, {fieldsYard, toLand});
}
} // namespace MissingFigure
