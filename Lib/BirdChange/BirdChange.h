#pragma once

#include "BirdContours.h"
#include "RisingPose.h"

#include <Figures/FigureBody.h>

#include <optional>

namespace MissingFigure
{
// All that is particular to one instant of the change, in the person's own frame: its
// origin on the ground under them, up its up, -z ahead, in metres.
struct BirdStance
{
    FigurePose walk;
    BirdPose bird;

    // Where the bird is once the change is over.
    Frame birdFrame;
};

// Which part of a bird has its counterpart's inks: all beyond a plane. As it is made, a
// plane with nothing beyond it.
struct InkDivide
{
    static InkDivide everywhere() { return {{}, 1.f}; }
    static InkDivide beyond(const Vec3& point, const Vec3& direction)
    {
        return {direction, -dot(point, direction)};
    }

    bool isBeyond(const Vec3& point) const
    {
        return dot(point, direction) + offset > 0.f;
    }

    // The same plane from inside a frame.
    InkDivide seenFrom(const Frame& frame) const
    {
        return {frame.directionToLocal(direction),
                offset + dot(frame.position, direction)};
    }

    bool operator==(const InkDivide&) const = default;

    Vec3 direction;
    float offset = -1.f;
};

// A person becoming a bird as one closed skin. A plain function of its arguments: the
// same progress and stance always give the same mesh, whichever way they were come to.
// At 0 it lies exactly on the person and at 1 exactly on the bird.
class BirdChange
{
public:
    // Matching the two skins takes a while: make it as a place is opened.
    // Of the counterpart only the tones matter; without one it is the bird's own look.
    explicit BirdChange(const FigureLook& personLook = {},
                        const BirdLook& birdLook = BirdLook::dark(),
                        const std::optional<BirdLook>& counterpart = {});

    // Allocates nothing. `divide` is in the person's frame.
    const MeshData& update(float progress,
                           const BirdStance& stance,
                           const InkDivide& divide = {});

    const MeshData& data() const { return mesh; }

    // Someone standing still on level ground, whose shoulders rise a little.
    BirdStance standing() const;

    // Where the bird's own frame is on the way; the stance's at 1.
    Frame birdFrameAt(float progress, const BirdStance& stance) const;

    const FigureBody& person() const { return body; }
    const BirdModel& bird() const { return model; }

    // A point has several vertices where a seam of either body goes through it.
    int pointCount() const { return places.size(); }
    int pointOfVertex(int vertex) const { return corners[vertex].point; }

private:
    // A vertex of the skin: a point, and the vertices of each body round it, which
    // differ from side to side of a seam.
    struct Corner
    {
        int point = 0;
        Array<int, 3> onPerson;
        Array<int, 3> onBird;
    };

    struct Timing
    {
        // Of the progress: when the point starts to leave the person, when it is all
        // bird, and when it has half the bird's ink.
        float start = 0.f;
        float finish = 1.f;
        float inking = 0.5f;
    };

    void addCorners(const SurfaceMatch& match);
    void thin();
    void timePoints();

    RisingPose risingPose(float progress, const BirdStance& stance) const;
    void placeBird(const RisingPose& pose, const BirdPose& birdPose);
    void placePoints(float progress);
    void findNormals();
    void writeVertices(float progress, const InkDivide& divide);

    FigureBody body;
    BirdModel model;
    WeldedMesh welded;
    float birdLength = 3.f;

    // Of each point on both bodies, and three points for each triangle.
    Vector<MatchedPoint> places;
    Vector<Array<int, 3>> triangles;
    Vector<Corner> corners;
    Vector<Timing> timings;
    Vector<int> vertexOfBirdPoint;

    // Of the bird's vertices.
    Vector<float> counterpartTones;

    // Used anew in every update.
    MeshData personMesh;
    MeshData birdMesh;
    Vector<Vec3> personPoints;
    Vector<Vec3> birdPoints;
    Vector<Vec3> positions;
    Vector<Vec3> normals;
    Vector<float> amounts;

    MeshData mesh;
};
} // namespace MissingFigure
