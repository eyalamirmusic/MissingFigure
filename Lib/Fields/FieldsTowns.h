#pragma once

#include "FieldsLayout.h"
#include "TownHouses.h"

namespace MissingFigure
{
// The walled town on its island, both bridges, the mill, the barn, the cottage by
// the road, the vessels and the trees, all on the night side.
TownMesh buildFieldsTown();

// Where the bridges come to land, on top of the dikes: the outer one's, then the
// inner one's.
Vector<Vec3> fieldsBridgeLandings();

// What stands on the fields: the middle of each building.
struct FieldsFarmstead
{
    TownPlot plot;
    TownFarm farm;
};

Vector<FieldsFarmstead> fieldsFarmsteads();

// By the canal at eye height, across the water from the quay.
CameraView fieldsTownCamera(bool isNight);

// Low over the canal toward the church, in the day.
CameraView fieldsTownFlightCamera();
} // namespace MissingFigure
