#pragma once

#include "FieldsLattice.h"

#include <BirdForm/BirdModel.h>

namespace MissingFigure
{
// How a tile of the lattice hangs before the reference eye, by the level its beak and
// tail are on.
struct FieldsTilePose
{
    static FieldsTilePose atLevel(int middleLevel);

    // Of its middle, along the view: from the land up to where a bird is 3 m long.
    float depth = 0.f;

    // From lying level toward facing the eye.
    float tilt = 0.f;
};

// The tiles that leave the fields, and the birds that have left the tiles.
//
// A tile is a solid cut out along the rays through its outline in the picture: how
// deep each point is along its ray is free, so a slab of field can thicken into a
// body and beat its wings while the picture stays closed.
class FieldsFlocks
{
public:
    FieldsFlocks();

    // The tiles in one mesh, then a mesh for each free bird.
    Vector<MeshData> meshes(float seconds) const;

    // `shares` is from sharesNear(); without it all are whole.
    void pose(float seconds,
              Vector<MeshData>& meshes,
              const Vector<float>& shares = {}) const;
    Vector<MeshInstance> instances(float seconds) const;

    // How large each tile, then each free bird, may be, 0 to 1, with someone in these
    // places: whatever is come near to dwindles, as if it flew off ahead, and none of
    // it is ever within `clearance` of them.
    Vector<float> sharesNear(const Vector<Vec3>& places) const;

    static constexpr auto clearance = 2.5f;

    static const Vector<FieldAddress>& tiles();

    struct FreeBird
    {
        bool isLight = false;
        Vec2 beakSeen;
        float depth = 0.f;

        // Degrees from lying level, showing its back.
        float bank = 0.f;

        // From beak to tail, in picture widths.
        float lengthSeen = 0.f;

        // How far through a wingbeat it starts.
        float beats = 0.f;
        float effort = 0.4f;
    };

    static const Vector<FreeBird>& freeBirds();

    // Its frame is where the beak is held in place.
    static Frame placeOf(const FreeBird& bird,
                         const BirdModel& model,
                         const BirdPose& pose);
    static BirdLook lookOf(const FreeBird& bird, std::uint32_t objectId);
    static BirdPose poseOf(const FreeBird& bird, float seconds);

    static constexpr auto firstObject = std::uint32_t {4000};

private:
    struct Joint
    {
        Vec3 ray;
        float depth = 0.f;

        // How far a full beat draws it toward the eye.
        float beat = 0.f;
        float phase = 0.f;
        int tile = 0;
    };

    // All that one of them takes up through a beat: a box about the point it dwindles
    // to, turned about x to lie as the tile does.
    struct Reach
    {
        Vec3 toLocal(const Vec3& world) const;
        void include(const Vec3& world);
        float shareNear(const Vec3& place) const;

        Vec3 centre;
        Vec3 outward {0.f, 1.f, 0.f};
        Vec3 low;
        Vec3 high;
    };

    class TileCutter;

    Vec3 jointAt(const Joint& joint, float beaten) const;
    void measureTiles();
    void measureBirds();

    Vec3 eye;
    MeshData tileMesh;
    Vector<Joint> joints;
    Vector<BirdModel> models;
    Vector<Reach> reaches;
};
} // namespace MissingFigure
