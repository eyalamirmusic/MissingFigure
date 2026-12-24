#pragma once

#include "FieldTile.h"

#include <Core/Frame.h>
#include <Core/MeshData.h>

namespace MissingFigure
{
// Where day meets night on the land south of the roads, out of the print's picture and
// off the ground that is walked: a few fields of the print's own tiling, full birds.
// The dark one is a way down into the black under the land, and the light one beside
// it, which shares an edge with it, the way up.
struct FieldsGap
{
    // A tile lying on the land: its frame is between the bird's shoulders, forward to
    // its beak. The outline is x and z in the world.
    struct Opening
    {
        FieldTile tile;
        Frame frame;
        Vector<Vec2> outline;
    };

    FieldsGap();

    Opening dark;
    Opening light;

    // The fields round both, which close the land up to their edges.
    Vector<Opening> around;

    // What is cut from the land under all of them: convex, x and z, counter-clockwise
    // from above.
    Vector<Vec2> hole;

    // Of the fields over the land. What is lower is under it.
    static constexpr auto surface = 0.3f;
};

const FieldsGap& fieldsGap();

// Cuts the land open, and adds the fields around and the black below. Last of all that
// is put on the land.
void addFieldsGap(MeshData& land);

// What closes one of the two openings, seen from both sides, in the opening's frame.
MeshData fieldsGapLid(const FieldsGap::Opening& opening, std::uint32_t objectId);
} // namespace MissingFigure
