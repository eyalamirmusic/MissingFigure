#pragma once

#include <Play/CameraObstacle.h>
#include <Traversal/Route.h>
#include <Traversal/Walker.h>

namespace MissingFigure
{
// The desk as someone the size of its lizards walks it: the open desk top, the
// page, and the print's round over the book, the set square, the polyhedron and the
// vessel. All in desk space. Flat faces are walked where they are; between them are
// bends that a stiff body can take, and flat bridges over the gaps it stretches
// across, up to 0.9 off the things themselves at the vessel's waist.
struct DeskGround
{
    SurfaceNetwork network;
    Vector<CameraObstacle> obstacles;

    // On the open page, facing the way the print's animals go.
    WalkerPose start;

    // The whole round from there, closed, the way the animals go. Every stop is on
    // the patch of the one before or on one joined to it, and nothing is in between.
    Vector<RouteStop> round;
};

// For a place that has the desk in it. Lengths and points are in desk space but
// where it says otherwise.
struct DeskGroundOptions
{
    // Where the desk is in the place, once multiplied by the scale. The network, the
    // obstacles and the round are in the place's own coordinates.
    Frame placement;
    float scale = 1.f;

    // What a walker's middle keeps from a wall.
    float bodyRoom = 0.5f;

    // The radius of the bends on the page's sides: small for a small walker.
    float pageBend = 0.36f;

    // Of the page, convex, in which something else stands.
    Vector<Vector<Vec3>> pageHoles;

    // The same, of the desk top under and round the page.
    Vector<Vector<Vec3>> deskHoles;

    // Ground of the place's own, already in its coordinates. What meets the desk's
    // edge to edge is joined to it.
    SurfaceNetwork neighbour;

    // From its place in the print.
    Vec3 smallBookMovedBy;

    // DeskLayout::marginStrip() as the patch "margin", open to the page.
    bool hasMargin = false;
};

DeskGround makeDeskGround(const DeskGroundOptions& options);

// Made at the first call.
const DeskGround& deskGround();
} // namespace MissingFigure
