#pragma once

#include "PassageProfile.h"

#include <Forms/PlayerBody.h>
#include <Play/CameraObstacle.h>
#include <Traversal/Route.h>

#include <string>
#include <string_view>

namespace MissingFigure
{
// The way between the court and the desk: a flight of stone stairs that has become
// the edge of a thick book by the time one has walked round it. Nothing moves; the
// change is in the shape, so it is the same going back.

// Where another place joins on.
struct PassageEnd
{
    bool contains(const Vec3& feet) const;

    // The middle of the edge the neighbour's ground joins, size.x wide, facing out.
    Frame joint() const;

    // "passage.court" or "passage.desk".
    std::string name;

    // On the ground in the middle of the trigger area, facing out of the passage.
    Frame frame;

    // Along right, up and forward; the area stands on the frame's ground.
    Vec3 size;

    // Metres of the passage to one of the neighbour's own units.
    float scale = 1.f;
};

// One closed solid's stretch of the mesh.
struct PassageSolid
{
    std::string name;
    int firstIndex = 0;
    int indexCount = 0;
};

struct BookPassage
{
    const PassageEnd* findEnd(std::string_view name) const;

    MeshData mesh;
    Vector<PassageSolid> solids;

    // "passage.landing", then "passage.way.0" to "passage.way.9" to the desk.
    SurfaceNetwork network;
    Vector<CameraObstacle> cameraObstacles;
    Vector<PassageEnd> ends;
};

// Built once, on first use.
const BookPassage& bookPassage();

// Takes DeskLayout's points, once scaled by passageDeskScale, to where the desk is
// from here: its big book goes on from the passage's without a seam.
Frame passageDesk();

// How far along the way a point of the ground is.
float passageAlong(const Vec3& feet);

// PlayerBody's change field. 0, a person, up to the last strides; it goes on rising
// for as far past the end, on the desk, and is 1 at passageChangeEnd.
float passageChange(float along);

constexpr auto passageChangeStart = passageLength - 1.6f;
constexpr auto passageChangeEnd = passageLength + 4.4f;

// For PlayerBody, over bookPassage().network.
BodyFields passageBodyFields();

// Walks its middle, from the landing to the desk.
const Vector<RouteStop>& passageWalk();
} // namespace MissingFigure
