#pragma once

#include "FieldsInk.h"
#include "FieldsLayout.h"

namespace MissingFigure
{
// Ids are shared by all that is of one kind: the borders between fields are drawn as
// ditches, and the renderer only outlines land against water, dikes and roads.
enum FieldsObject : std::uint32_t
{
    skyObject = 1,
    landObject,
    waterObject,
    dikeObject,
    roadObject,
    firstBuildingObject = 16
};

// The fields and roads out to the sky on both sides, with the rivers between them.
void addFieldsLand(MeshData& mesh);

// The water, its dikes, and a sheet under all the land.
void addFieldsRivers(MeshData& mesh);

void addFieldsSky(MeshData& mesh);

// Both towns, mills and their bridges, as plain masses.
void addFieldsBuildings(MeshData& mesh);
} // namespace MissingFigure
