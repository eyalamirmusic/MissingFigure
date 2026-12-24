#pragma once

#include "WorldSound.h"

#include <Core/CameraView.h>
#include <Core/MeshData.h>
#include <Core/SceneLight.h>

namespace MissingFigure
{
// Input held over a step, whatever device it came from.
struct PlayerInput
{
    // x right, y forward, each -1 to 1.
    Vec2 move;

    // Each true for as long as it is held.
    bool isStudying = false;
    bool shouldInteract = false;
    bool shouldRecentre = false;
    bool shouldRetreat = false;
};

// Geometry that never changes while a place is open.
struct PlaceMeshes
{
    MeshData staticMesh;

    // What MeshInstance::meshIndex picks from.
    Vector<MeshData> dynamicMeshes;
};

// One simulated print. Knows nothing of the GPU, the window or real time.
class Place
{
public:
    virtual ~Place() = default;

    virtual const PlaceMeshes& meshes() const = 0;

    // Once per fixed step.
    virtual void step(const PlayerInput& input, float seconds) = 0;

    // Once per drawn frame, so looking around never waits for a step. Radians;
    // positive x turns left, positive y tilts up.
    virtual void look(const Vec2& turnBy) = 0;

    // Above 1 moves away, below 1 moves closer.
    virtual void scaleDistance(float factor) = 0;

    // `blend` runs from the last step but one (0) to the last (1).
    virtual CameraView cameraView(float blend) const = 0;
    virtual Vector<MeshInstance> instances(float blend) const = 0;

    // Asked for once, when the place is opened.
    virtual SceneLight light() const { return {}; }

    // Brings the meshes that bend to where they are at `blend`, in meshes(), and
    // returns the indices of the dynamic ones that changed since the last call.
    virtual Vector<int> bendMeshes(float /*blend*/) { return {}; }

    // Where sounds are heard from: the camera, unless the place has a body in it.
    virtual Frame listener(float blend) const { return cameraView(blend).frame; }

    // Turns the horizon later and more slowly, and shortens what carries the player
    // round, for those it makes unwell.
    virtual void setReducedRoll(bool /*isReduced*/) {}

    // The sounds made by the steps since the last call, oldest first.
    virtual Vector<WorldSound> takeSounds() { return {}; }

    virtual Ambience ambience() const { return {}; }
};
} // namespace MissingFigure
