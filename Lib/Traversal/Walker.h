#pragma once

#include "SurfaceNetwork.h"

namespace MissingFigure
{
// Survives a save: patches are named, not numbered.
struct WalkerPose
{
    bool operator==(const WalkerPose&) const = default;

    std::string patch;
    Vec2 position;

    // Unit, in patch coordinates.
    Vec2 heading {0.f, 1.f};
};

// Someone standing on a network, which must outlive them.
class Walker
{
public:
    explicit Walker(const SurfaceNetwork& networkToUse);

    // False, changing nothing, when there is no such patch. A position outside the
    // patch is moved to its edge.
    bool place(const WalkerPose& pose);

    // Onto the nearest surface whose up agrees, facing as the frame does.
    bool placeNear(const Frame& world, float within = 0.5f);

    bool isPlaced() const { return point.patch >= 0; }

    // The wish is flattened into the walker's plane; its length, up to 1, scales
    // the speed. Moves speed * seconds along the surface, less what walls take.
    Travel advance(const Vec3& wishDirectionWorld, float speed, float seconds);

    // On the walked surface: on a stair, the slope and not the tread. Up is the
    // local up and forward the heading, level on a stair.
    Frame frame() const;

    // Where a foot this far to the right and ahead lands, on tread tops and over
    // joins, facing as the walker does there.
    Frame footFrame(float alongRight, float alongForward) const;

    const SurfacePoint& surfacePoint() const { return point; }
    const std::string& patchId() const;

    WalkerPose pose() const;

    // The last pose on a patch that is not transitional.
    const WalkerPose& safePose() const { return safe; }
    bool returnToSafePose();

    // Radians per second the heading turns towards the wish. 0 turns at once.
    float turnSpeed = 12.f;

private:
    void rememberIfSafe();

    const SurfaceNetwork* network;
    SurfacePoint point;
    Vec2 heading {0.f, 1.f};
    WalkerPose safe;
};
} // namespace MissingFigure
