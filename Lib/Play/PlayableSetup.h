#pragma once

#include "CameraObstacle.h"
#include "PlayerForms.h"
#include "PlayerWings.h"

#include <Figures/Figure.h>
#include <Traversal/Route.h>
#include <Traversal/Walker.h>
#include <World/OrbitCamera.h>
#include <World/WorldSound.h>

#include <optional>

namespace MissingFigure
{
// Someone who lives in a place. Give every look an objectId of its own.
struct Inhabitant
{
    FigureLook look;

    // Also decides what is in the hands: a tray, basket, sack or book.
    Activity activity = Activity::Free;

    // Walked over and over; up is whatever the surface's is. With no route they stay
    // at `spot`, on the ground right under the seat.
    Vector<RouteStop> route;
    RouteKind routeKind = RouteKind::ThereAndBack;
    Frame spot;

    // Where on the route they are as the place opens, and their speed on a floor.
    float startMetres = 0.f;
    float speed = 1.05f;

    // How far into an activity that repeats, so two diners do not eat as one.
    float startSeconds = 0.f;

    // The seat, table or rail used.
    Furniture furniture;

    // The index of someone earlier in the list to walk beside, on the side and at
    // the distance of that one's `companion`; the route and speed are then theirs.
    int walksBeside = -1;
    Companion companion;

    // Keeps still where the place opens until PlayablePlace::setWaiting() says
    // otherwise, in this pose if there is one.
    bool startsWaiting = false;
    std::optional<FigurePose> heldPose;
};

// Something other than a person that is drawn apart from the static mesh: it turns, is
// moved or changes its shape while the place is open.
struct MovingPart
{
    // May be empty, to be given a shape later.
    MeshData mesh;
    Frame placement;

    // Radians a second about the placement's right, for a wheel.
    float turnSpeed = 0.f;
};

// All that tells one playable place from another.
struct PlayableSetup
{
    // Without the people and what they carry. Never changes; what may is a part.
    MeshData staticMesh;
    Vector<MovingPart> movingParts;

    SurfaceNetwork network;
    Vector<CameraObstacle> cameraObstacles;

    FigureLook playerLook {.hasCuffMark = true, .objectId = 900};
    WalkerPose start;

    // For a player who is a lizard, or becomes one. A person throughout without it.
    std::optional<PlayerForms> playerForms;

    // For a player who can fly off as a bird, here or on ground still to come. With
    // `playerForms` only from where they are wholly a person.
    std::optional<PlayerWings> wings;

    // The composed view the place opens on. Its up must be the player's; aim it at
    // the middle of what matters, with a clear line back to the camera.
    OrbitCamera openingCamera;

    // Turns that view about the way it looks, in radians, clockwise positive.
    float openingRoll = 0.f;

    // Behind the player once under way, and while a person: it goes nearer to a
    // lizard, in proportion.
    float followDistance = 3.6f;

    // Whether the view comes round after a player who does not look round.
    bool followsAutomatically = true;

    // Instead of standing, until the player first moves. Not with `playerForms`.
    std::optional<FigurePose> playerPose;

    Vector<Inhabitant> inhabitants;

    Ambience ambience;
    Audio::SoundKind footstep = Audio::SoundKind::FootstepStone;
};

struct NewRoute
{
    // Whose, as an index into the setup's.
    int inhabitant = 0;
    Vector<RouteStop> stops;
    RouteKind kind = RouteKind::ThereAndBack;
};

// New ground for a place with people already on it. Patches may be renumbered; those
// that stay keep their ids and where they lie.
struct GroundChange
{
    SurfaceNetwork network;
    Vector<CameraObstacle> cameraObstacles;

    // Taken up where a new route first runs along the old one, the same way, so that
    // nobody jumps. Until then, and if it never does, the old one is walked on.
    Vector<NewRoute> routes;

    // As in PlayerWings, which the setup must have had. Nobody flies without a
    // take-off, and the airspace then means nothing.
    Airspace airspace {};
    Vector<TakeOffSpot> takeOffs {};
    std::shared_ptr<const Flight> madeAhead {};
};
} // namespace MissingFigure
