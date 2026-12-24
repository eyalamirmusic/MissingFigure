#pragma once

#include <Core/MeshData.h>
#include <Court/CourtGravity.h>

#include <cstdint>
#include <string>

namespace MissingFigure
{
// Never moves. The mesh is in its own frame, +y its up.
struct GardenPiece
{
    std::string name;
    MeshData mesh;
    Frame placement;
    std::uint32_t objectId = 0;
};

struct RelativityDoor
{
    std::string name;
    std::uint32_t objectId = 0;
    MeshData leaf;

    // On the hinge line at the sill, with the leaf shut.
    Frame hinge;

    // As the picture opens.
    Frame placement;
};

// A solid box; `size` is along right, up and forward.
struct RelativityBlocker
{
    std::string object;
    CourtGravity gravity;
    Frame centre;
    Vec3 size;
};

// The middle of a seat, facing the way its sitter does.
struct RelativitySeat
{
    std::string name;
    Frame placement;
};

// Flat and convex, counter-clockwise seen from its own up.
struct RelativityGround
{
    std::string name;
    CourtGravity gravity;
    Vector<Vec3> corners;
};

struct GardenParts
{
    Vector<GardenPiece> pieces;
    Vector<RelativityDoor> doors;
    Vector<RelativityBlocker> blockers;
    Vector<RelativitySeat> seats;
    Vector<RelativityGround> grounds;
};

// Set to the court's own floors, without what the court has already.
GardenParts gardenParts(std::uint32_t firstObjectId);
} // namespace MissingFigure
