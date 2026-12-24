#pragma once

#include "FieldsCrossing.h"
#include "FieldsGround.h"

namespace MissingFigure
{
// What the sky between the two joined flights becomes. Its edge comes down out of the
// air, the way out turning into one bank of the stream and the way back into the
// other, and narrows until it lies along streamCourse(), whose banks then come up
// under it. The flights shape how it comes; what is there in the end is the same for
// all.
//
// Only what is seen, and which ground belongs to it: whoever owns the walker exchanges
// that for them.
class Tributary
{
public:
    // The sky as just enclosed. Nothing once begun.
    void begin(const EnclosedSky& sky);

    // At once as it is in the end, for a place that opens with it there.
    void finish();

    // Before the banks rise it waits for `isCourseClear`: nobody on foot on the
    // course, and the ground they walk on that of FieldsStream::Rising.
    void step(float seconds, bool isCourseClear);

    // What may be walked on by now.
    FieldsStream ground() const;

    bool hasBegun() const { return isBegun; }
    bool isThere() const { return now >= wholeSeconds; }

    // The stream and what comes down to it, placed in the world. False when they are
    // as they were at the last call, and nothing was written.
    static constexpr auto partCount = 2;
    bool bend(float blend, Vector<MeshData>& meshes);

    static constexpr auto riseSeconds = 7.f;
    static constexpr auto wholeSeconds = 13.f;

private:
    MeshData skyAt(float seconds) const;

    bool isBegun = false;
    float before = 0.f;
    float now = 0.f;
    float bentAt = -1.f;

    // From above the ridge to where dark became light, as many places on each way.
    Vector<Vec2> out;
    Vector<Vec2> back;
};

// The stream as it is in the end.
MeshData tributaryMesh();

// The ground, obstacles, airspace and take-offs of the fields with this much of the
// stream.
GroundChange fieldsGroundWith(FieldsStream stream);

// Where one looks down on the whole of the stream, on the ridge.
Frame fieldsStreamOutlook();

// Walked over the stream: from the mill gate by the bridge to the dike's crest, back
// along the bank to the ridge, and by the bridge to the gate.
Vector<RouteStop> fieldsStreamWalk();

// For fieldsRoute(), once it is there: from beside its head up onto the bank, along it,
// and by the bridge to the mill gate.
Vector<Vec3> fieldsWayByTheBank();
} // namespace MissingFigure
