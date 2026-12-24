#pragma once

#include "FieldsGround.h"

namespace MissingFigure
{
// Where the way from the canal comes out: a door in the long wall of the day barn,
// facing the land across a small yard and through the gate at fieldsArrival(). The
// barn holds the whole passage behind it. Only the game has these; elsewhere the wall
// is whole and the gate shut.

// On the ground in the doorway, facing out. A little over the barn's floor.
Frame fieldsBarnDoor();

// The post and lintel round it.
void addFieldsBarnDoor(MeshData& mesh);

// The ground between the barn and the land, joined to the land.
constexpr auto fieldsYard = "fields.yard.day";

// False when it does not meet the land.
bool addFieldsYard(SurfaceNetwork& network);
} // namespace MissingFigure
