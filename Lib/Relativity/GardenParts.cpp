#include <CourtGardens/CourtGardens.h>

#include "GardenParts.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace MissingFigure
{
namespace
{
// The landing's dark alcove and the tower's arch are the court's own, and open. The
// print's table is bare, on thin legs, and its upper gardens have no paths.
bool isLeftOut(std::string_view name)
{
    return name.starts_with("landing door") || name.starts_with("tower door")
           || name == "table cloth" || name == "couple's garden path"
           || name == "leaner's garden path";
}

std::string_view nameOf(CourtGroundId id)
{
    switch (id)
    {
        case CourtGroundId::DinersGarden:
            return "diners' garden";
        case CourtGroundId::DinersPlatform:
            return "diners' platform";
        case CourtGroundId::CouplesGarden:
            return "couple's garden";
        case CourtGroundId::LeanersGarden:
            return "leaner's garden";
        case CourtGroundId::TreeGarden:
            return "tree garden";
    }

    return {};
}

// The player's path runs through the foot of the diners' garden, where its far wall
// and three of its bushes would stand across the way.
constexpr auto pathHeadroom = 9.3f * courtUnit;

bool isAcrossPath(std::string_view name)
{
    return name == "diners' garden bush 3" || name == "diners' garden bush 5";
}

Vec3 moveOffPath(std::string_view name)
{
    return name == "diners' garden bush 2" ? Vec3 {0.f, 2.4f, 0.f} * courtUnit
                                           : Vec3 {};
}

// One closed solid of the wall. Those along the garden's far side are cut off over
// the path; the rest lie under it.
void openSolid(GardenPiece& wall, int from, int to)
{
    constexpr auto farSide = 31.f * courtUnit;

    auto highest = -1.e6f;
    auto nearest = 1.e6f;

    for (auto index = from; index < to; ++index)
    {
        auto point = wall.placement.pointToWorld(wall.mesh.vertices[index].position);
        highest = std::max(highest, point.y);
        nearest = std::min(nearest, point.x);
    }

    if (nearest < farSide || highest < pathHeadroom)
        return;

    for (auto index = from; index < to; ++index)
    {
        auto& position = wall.mesh.vertices[index].position;
        auto point = wall.placement.pointToWorld(position);
        point.y = std::max(point.y, pathHeadroom);
        position = wall.placement.pointToLocal(point);
    }
}

// Its solids follow one another in the mesh.
void openFarWall(GardenPiece& wall)
{
    const auto& indices = wall.mesh.indices;
    auto begun = 0;
    auto end = 0;

    for (auto index = 0; index < indices.size(); index += 3)
    {
        auto [low, high] =
            std::minmax({indices[index], indices[index + 1], indices[index + 2]});

        if ((int) low >= end && end > begun)
        {
            openSolid(wall, begun, end);
            begun = end;
        }

        end = std::max(end, (int) high + 1);
    }

    openSolid(wall, begun, end);
}

void openFarWall(RelativityBlocker& wall)
{
    // The other two runs lie along the garden, not up it.
    if (std::abs(wall.centre.forward.y) < 0.9f)
        return;

    auto top = wall.centre.position.y + wall.size.z * 0.5f;
    wall.centre.position.y = (top + pathHeadroom) * 0.5f;
    wall.size.z = top - pathHeadroom;
}

// The pot in the couple's opening is the planter's twin.
void addCouplesPot(GardenParts& parts, std::uint32_t& nextId)
{
    auto pot = Frame::fromUpAndForward(
        Vec3 {-10.25f, 37.7f, 4.f} * courtUnit, {-1.f, 0.f, 0.f}, {0.f, 1.f, 0.f});
    auto origin = Frame {};
    auto twins = Vector<GardenPiece> {};

    for (const auto& piece: parts.pieces)
        if (piece.name == "planter")
            origin = piece.placement;

    for (const auto& piece: parts.pieces)
    {
        if (piece.name != "planter" && piece.name != "planter flowers")
            continue;

        auto twin = piece;
        twin.name = "couple's " + piece.name;
        twin.placement = pot * (origin.inverse() * piece.placement);
        twin.objectId = nextId++;

        for (auto& vertex: twin.mesh.vertices)
            vertex.objectId = twin.objectId;

        twins.add(twin);
    }

    for (const auto& twin: twins)
        parts.pieces.add(twin);

    parts.blockers.add({"couple's planter",
                        CourtGravity::B,
                        pot.movedTo(pot.pointAlong(0.f, 0.325f, 0.f)),
                        {0.57f, 0.65f, 0.57f}});
}
} // namespace

GardenParts gardenParts(std::uint32_t firstObjectId)
{
    auto gardens = buildCourtGardens({.firstObjectId = firstObjectId});
    auto parts = GardenParts {};

    for (const auto& item: gardens.furnishings)
    {
        if (isLeftOut(item.name) || isAcrossPath(item.name))
            continue;

        auto& piece = parts.pieces.add(
            {item.name, item.mesh, item.placement, item.objectId});
        piece.placement.position += moveOffPath(item.name);

        if (item.name == "diners' garden wall")
            openFarWall(piece);
    }

    for (const auto& door: gardens.doors)
        if (!isLeftOut(door.name))
            parts.doors.add({door.name,
                             door.objectId,
                             door.leaf,
                             door.hinge,
                             door.leafPlacement(door.restAngle)});

    for (const auto& blocker: gardens.blockers)
    {
        if (isAcrossPath(blocker.furnishing))
            continue;

        auto& added = parts.blockers.add(
            {blocker.furnishing, blocker.gravity, blocker.centre, blocker.size});
        added.centre.position += moveOffPath(blocker.furnishing);

        if (blocker.furnishing == "diners' garden wall")
            openFarWall(added);
    }

    for (const auto& seat: gardens.seats)
        parts.seats.add({seat.name, seat.placement});

    for (const auto& ground: gardens.grounds)
        parts.grounds.add(
            {std::string {nameOf(ground.id)}, ground.gravity, ground.corners});

    auto nextId = gardens.nextObjectId;
    addCouplesPot(parts, nextId);
    return parts;
}
} // namespace MissingFigure
