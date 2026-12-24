#pragma once

#include "BirdPose.h"

#include <Core/MeshData.h>

namespace MissingFigure
{
enum class BirdDetail
{
    // With feathers and an eye.
    Near,

    // The outline and the wings' bend, for a flock in the distance.
    Far
};

struct BirdLook
{
    // The two birds of the print, in its two inks.
    static BirdLook dark(std::uint32_t objectId = 0);
    static BirdLook light(std::uint32_t objectId = 0);

    // From beak to tail. The print's lead birds are 3 m.
    float length = 3.f;

    float featherTone = 0.95f;

    // The wing line, and the gaps between the flight feathers.
    float cutTone = 0.05f;
    float beakTone = 0.72f;
    float eyeRingTone = 0.95f;
    float pupilTone = 0.02f;

    std::uint32_t objectId = 0;
    BirdDetail detail = BirdDetail::Near;
};

enum class BirdAnchor
{
    BeakTip,
    Head,
    NeckRoot,
    LeftShoulder,
    RightShoulder,
    LeftElbow,
    RightElbow,
    LeftWrist,
    RightWrist,
    LeftWingTip,
    RightWingTip,
    TailRoot,
    TailTip,

    // Tucked under the tail, inside the body.
    LeftFoot,
    RightFoot
};

constexpr int birdAnchorCount = (int) BirdAnchor::RightFoot + 1;

// The parts of the bird that never change: one closed skin over its points, and the
// vertices that skin is drawn with, of which a point has several where the marks,
// the tone or a sharp edge part.
struct BirdSkin
{
    struct Vertex
    {
        int point = 0;

        // The first vertex of those that share a normal.
        int normalOwner = 0;

        // Neighbouring points toward the leading edge or beak, and toward the
        // trailing edge or tail. The marks run from one to the other.
        int before = 0;
        int after = 0;

        Vec2 surface;
        float tone = 1.f;
    };

    Vector<Vec3> points;

    // Of each point: 1 where the wings' bend carries it, 0 on the body.
    Vector<float> wingShares;

    Vector<Vertex> vertices;

    // Of `vertices`.
    Vector<std::uint32_t> indices;

    // Points round the outline, counter-clockwise from above: beak, left wing, tail,
    // right wing. It parts the back from the belly.
    Vector<int> contour;
};

// One bird. In its own frame it faces forward from a middle between its shoulders;
// its wings lie to the left and right.
class BirdModel
{
public:
    explicit BirdModel(const BirdLook& look = {});

    // Lengths are the look's; bent by nothing.
    const BirdSkin& skin() const { return rest; }
    int triangleCount() const { return rest.indices.size() / 3; }

    // Allocates only when `mesh` did not hold a bird of this detail before.
    void deform(const BirdPose& pose, MeshData& mesh) const;
    MeshData meshAt(const BirdPose& pose) const;

    // Where one of the skin's points, or a place that moves with it, has gone.
    Vec3 pointAt(int point, const BirdPose& pose) const;

    // In the bird's frame.
    Vec3 anchor(BirdAnchor anchor, const BirdPose& pose = {}) const;

private:
    BirdLook appearance;
    BirdSkin rest;
};
} // namespace MissingFigure
