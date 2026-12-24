#pragma once

#include "FieldsLayout.h"
#include "TributaryCourse.h"

#include <Play/PlayableSetup.h>

namespace MissingFigure
{
// Where one may walk: the land between the two inner dikes, from the roads' apex to
// behind the ridge, and the crests of both dikes by the river. Fences, the steep banks
// of the dikes and closed gates are its edges. The day side is x below 0.
//
// One floor a little over the land, between it and what is drawn on it.
constexpr auto fieldsGroundLift = 0.03f;

// Of the walked crests, in the waterside's z.
constexpr auto fieldsCrestSouth = -150.f;
constexpr auto fieldsCrestNorth = -300.f;

// With the stream, patches are added and nothing that was there loses its number. No
// one can land on its course, stream or none: it may come while they are in the air.
const SurfaceNetwork& fieldsNetwork(FieldsStream stream = FieldsStream::None);

// Fences, gates and the stairs up the dikes. The gate at fieldsArrival() stands open
// only for the game, whose way there comes through it.
void addFieldsWalkworks(MeshData& mesh, bool isArrivalOpen = false);

// Brings the roads and furrows, which are drawn clear of the land to be told from it
// at a bird's distance, down to where feet can be on both.
void settleFieldsMarks(MeshData& mesh);

Vector<CameraObstacle> fieldsObstacles(FieldsStream stream = FieldsStream::None);

// Named places on the ground, facing the way one goes on from them.

// A few steps inside the gate before the day barn, where the path from the mill yard
// comes out.
Frame fieldsArrival();

// The middle of the ridge's level top, facing the day.
Frame fieldsTakeOff();

// In a front field of the day, level for tens of metres around.
Frame fieldsLanding();

// On the crest of a dike where it is level, facing north along the river.
Frame fieldsDikeWalk(bool isNight);

WalkerPose fieldsPose(const Frame& spot, FieldsStream stream = FieldsStream::None);

// Stops on every patch along straight lines from one point to the next. The points
// may be off the ground by a metre.
Vector<RouteStop> fieldsRoute(const Vector<Vec3>& points,
                              FieldsStream stream = FieldsStream::None);

// From the arrival point up the day dike and along it, over the land and the ridge,
// along the night dike, and back between the front fields. The stream, once there, is
// crossed by its bridge.
Vector<RouteStop> fieldsTour(FieldsStream stream = FieldsStream::None);
} // namespace MissingFigure
