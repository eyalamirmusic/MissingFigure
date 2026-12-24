#pragma once

#include <Core/MeshData.h>

namespace MissingFigure
{
enum class DoorHinge
{
    Left,
    Right
};

struct DoorShape
{
    // The clear hole in the wall, before the surround goes in.
    float openingWidth = 0.8f;
    float openingHeight = 2.1f;

    // How far the crown stands above the springing; 0 is a flat lintel.
    float archRise = 0.f;

    // Two leaves meet in the middle; only for a flat lintel.
    int leafCount = 1;
    float handleHeight = 1.f;
};

// Origin mid-sill on the wall's near face, forward through the hole.
void addDoorSurround(MeshData& mesh,
                     const DoorShape& shape,
                     const SurfaceStyle& style);

// Origin on the hinge line at the sill. The leaf runs along right from a left
// hinge, along left from a right one, and is panelled on both faces.
void addDoorLeaf(MeshData& mesh,
                 const DoorShape& shape,
                 DoorHinge hinge,
                 const SurfaceStyle& style);

// Along right, up and forward.
Vec3 doorLeafSize(const DoorShape& shape);

// The hinge line in the surround's frame.
Frame doorHinge(const DoorShape& shape, DoorHinge hinge);

// Turns a leaf about its hinge; positive opens along the hinge's forward.
Frame openedDoor(const Frame& hingeLine, DoorHinge hinge, float openAngle);
} // namespace MissingFigure
