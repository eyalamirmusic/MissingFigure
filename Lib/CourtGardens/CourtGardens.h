#pragma once

#include "PanelledDoor.h"

#include <Court/CourtGravity.h>

#include <cstdint>
#include <string>
#include <string_view>

namespace MissingFigure
{
// The mesh is in its own frame: origin on the ground it stands on, +y its up.
struct CourtFurnishing
{
    std::string name;
    MeshData mesh;
    Frame placement;
    CourtGravity gravity = CourtGravity::A;
    std::uint32_t objectId = 0;
};

// Each keeps its number for good; saved games and routes may name it.
enum class CourtGroundId
{
    DinersGarden = 1,
    DinersPlatform = 2,
    CouplesGarden = 3,
    LeanersGarden = 4,
    TreeGarden = 5
};

// A flat convex polygon in the court's own space, counter-clockwise seen from above.
struct CourtGround
{
    CourtGroundId id = CourtGroundId::DinersGarden;
    CourtGravity gravity = CourtGravity::A;
    Vector<Vec3> corners;
};

// A solid box in the court's own space; `size` is along right, up and forward.
struct CourtBlocker
{
    std::string furnishing;
    CourtGravity gravity = CourtGravity::A;
    Frame centre;
    Vec3 size;
};

// The middle of a chair's seat, facing the table.
struct CourtSeat
{
    std::string name;
    Frame placement;
};

struct CourtDoor
{
    // Where the leaf is while it stands this far open.
    Frame leafPlacement(float openAngle) const;

    std::string name;
    MeshData leaf;

    // On the hinge line at the sill, with the leaf shut.
    Frame hinge;
    Vec3 leafSize;
    DoorHinge hingeSide = DoorHinge::Left;
    CourtGravity gravity = CourtGravity::A;
    std::uint32_t objectId = 0;

    // Radians from shut in the opening view; positive swings along hinge.forward.
    float restAngle = 0.f;
};

struct CourtGardensOptions
{
    std::uint32_t firstObjectId = 1;
    std::uint32_t seed = 1953;
};

struct CourtGardens
{
    const CourtFurnishing* findFurnishing(std::string_view name) const;
    const CourtDoor* findDoor(std::string_view name) const;
    int triangleCount() const;

    // Everything that never moves, door surrounds included.
    Vector<CourtFurnishing> furnishings;

    Vector<CourtDoor> doors;
    Vector<CourtGround> grounds;
    Vector<CourtBlocker> blockers;
    Vector<CourtSeat> seats;

    // Ids run from firstObjectId to one short of this.
    std::uint32_t nextObjectId = 0;
};

CourtGardens buildCourtGardens(const CourtGardensOptions& options = {});
} // namespace MissingFigure
