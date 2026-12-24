#pragma once

#include <Core/MeshData.h>
#include <Play/CameraObstacle.h>
#include <Traversal/Route.h>
#include <Traversal/Walker.h>

namespace MissingFigure
{
// The desk of Reptiles with the book passage leading onto it, as one place: metres,
// in the passage's own coordinates. All of it that never moves.
struct DeskSite
{
    // Where another place can be joined on: at the middle of a straight edge of the
    // patch, on the ground, facing out.
    struct Door
    {
        std::string patch;
        Frame frame;
    };

    // The still life and the passage; and the desk under them with the room, which
    // is drawn apart because shadows are fitted to the first.
    MeshData staticMesh;
    MeshData room;

    SurfaceNetwork network;
    Vector<CameraObstacle> obstacles;

    // On the landing at the court's end, facing the desk.
    WalkerPose start;

    Door courtDoor;

    // At the far end of the page's margin.
    Door marginDoor;

    // The closed books at the two doors, court first, without the overhang of their
    // covers. A vestibule at the door is wholly inside, and cuts its door open.
    Vector<CameraObstacle> housings;

    // From the start over the desk, once round with the animals, and to the margin's
    // end; and from there straight back to the start.
    Vector<RouteStop> walkOut;
    Vector<RouteStop> walkBack;
};

// Made at the first call.
const DeskSite& deskSite();

// How far someone here is a lizard, 0 to 1. For PlayerForms::change.
float deskForm(const Vec3& ground);

// How many times as fast as elsewhere someone here lives: the desk is wide for so small
// a lizard. Meant for the seconds given to PlayablePlace::step(), so that the paws and
// the camera keep up.
class DeskPace
{
public:
    // At most, with `body` on the ground under it: 1 in the passage, at the end of the
    // margin and wherever it climbs or is about to, and without steps on the way.
    static float at(const Frame& body);

    // `room` is DeskAnimals::roomLeft(): among them it is careful. Gains slowly, so
    // that the camera has settled again after a climb.
    void step(const Frame& body, float room, float seconds);
    float now() const { return pace; }

private:
    float pace = 1.f;
};

// Far enough to see the walls of the room.
constexpr auto deskFarPlane = 420.f;

// From the desk's own units to metres, in place.
void placeOnSite(MeshVertex& vertex);
Vec3 deskToSite(const Vec3& point);

// The same for a frame, and back.
Frame deskToSite(Frame frame);
Frame siteToDesk(const Frame& frame);
} // namespace MissingFigure
