#pragma once

#include "PlayerBody.h"
#include "Steering.h"

#include <Lizard/LizardMesh.h>

namespace MissingFigure
{
// A lizard on a network, in metres. The library remembers its feet in a space of
// its own units that must hold still under it; here that space is laid into the
// world so that feet stay put on the ground even as the animal changes size.
class SurfaceLizard
{
public:
    SurfaceLizard(const SurfaceNetwork& networkToUse, const LizardLook& look);

    // All four feet down, as large as this.
    void stand(const Steering::Place& place, float metresPerUnit);

    // After the body has moved, to where it is now.
    void advance(const Steering::Place& place,
                 const Steered& steered,
                 float metresPerUnit,
                 float seconds);

    // The mesh, in a space that bodySpace() brings into the walked frame.
    const MeshData& bend(const Steering::Place& place, const BodyFields& fields);
    const MeshData& data() const { return mesh.data(); }

    Frame bodySpace(const Frame& body) const { return body.inverse() * space; }
    float scale() const { return size; }

    const LizardGait& gait() const { return walk; }

    // In the world, on the sole, forward along the toes.
    Frame foot(LizardLimb limb) const;
    Vec3 plantPosition(const LizardFootPlant& plant) const;

    // How solid each part is where it stands.
    LizardEmergence emergenceAt(const Steering::Place& place,
                                const BodyFields& fields) const;

    // How many straight pieces the way over the ground is made of, to this far right
    // and ahead of the body in the library's units. What a step costs hangs on it.
    int legsTo(const Steering::Place& place, const Vec2& offset) const;

private:
    // What the library asks of the ground, about a body here.
    class Ground
    {
    public:
        Ground(const SurfaceLizard& ownerToUse, const Steering::Place& placeToUse);

        LizardGround operator()(const Vec2& offset) const;

        // The same place on the network.
        SurfacePoint pointAt(const Vec2& offset) const;
        int legsTo(const Vec2& offset) const;

    private:
        struct Reach;
        Reach reachTo(const Vec2& offset) const;

        const SurfaceLizard& owner;
        SurfacePoint point;
        Vec2 right;
        Vec2 forward;
    };

    const SurfaceNetwork* network;
    LizardGait walk;
    LizardMesh mesh;

    // World places are space.pointToWorld(library place * size).
    Frame space;
    float size = 1.f;

    // Of the ink over the paper: enough that the two never fight for the light.
    static constexpr auto inkHeight = 0.0015f;
};
} // namespace MissingFigure
