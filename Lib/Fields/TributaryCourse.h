#pragma once

#include "FieldsInk.h"

#include <string>

namespace MissingFigure
{
// Of the stream on the day side that comes of the two joined flights.
enum class FieldsStream
{
    None,

    // Its course is closed to feet, and there is no way over it yet.
    Rising,
    There
};

// One place along the stream, whose right bank is the one toward the ridge and the
// river's dike.
struct StreamStation
{
    // On the ground, so far to the right of the middle.
    Vec2 aside(float metres) const { return centre + right * metres; }
    Vec3 aside(float metres, float height) const;

    Vec2 centre;
    Vec2 flow;
    Vec2 right;

    // From the head.
    float metres = 0.f;

    float water = 0.f;
    float bank = 0.f;
    float toe = 0.f;
};

struct StreamFloor
{
    std::string id;
    Vector<Vec3> corners;
};

// From the foot of the ridge round behind the cottage, under the fence and over the
// river's low dike: carried above the fields between two banks, as the land lies no
// higher than the river. The right bank is a level walk from the ridge to the end of
// the dike's crest, which led nowhere before, and a bridge goes from it to the side of
// the mill gate.
struct StreamCourse
{
    Vector<StreamStation> stations;

    // Pieces, by the station they start from.
    int ridgeRamp = 0;
    int bridge = 0;
    int link = 0;
    int walkedEnd = 0;

    // Of the walked end of the dike's crest, on its side to the land.
    Vec3 crestEnd;
    Vec3 crestOnward;

    // Walked on, joined where they touch, by the feet of the ramps to the land, and by
    // the link to the dike.
    Vector<StreamFloor> floors;

    // Convex pieces of all it stands on. The ramps' feet are on their edges.
    Vector<GroundOutline> footprint;

    // From the bridge to the mill gate, over the fields.
    Vector<Vec2> path;

    static constexpr auto waterHeight = 0.68f;
    static constexpr auto bankHeight = 0.86f;
    static constexpr auto bridgeHeight = 1.25f;

    // From the middle.
    static constexpr auto waterReach = 1.6f;
    static constexpr auto crestNear = 2.f;
    static constexpr auto walkNear = 2.1f;
    static constexpr auto crestFar = 3.4f;
    static constexpr auto toeReach = 4.8f;
    static constexpr auto rampReach = 5.9f;
};

const StreamCourse& streamCourse();

// Whether a place is on the stream's course or less than this from it.
bool isInStreamCourse(const Vec3& place, float margin);
} // namespace MissingFigure
