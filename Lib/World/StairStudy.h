#pragma once

#include "OrbitCamera.h"
#include "Place.h"

namespace MissingFigure
{
// The bring-up scene: a stair up to an arch, and a block turning on a landing.
class StairStudy final : public Place
{
public:
    explicit StairStudy(const OrbitCamera& cameraToUse = defaultCamera());

    static OrbitCamera defaultCamera();

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override;
    void scaleDistance(float factor) override;
    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    Vector<WorldSound> takeSounds() override;
    Ambience ambience() const override;

private:
    void addFootsteps(float distanceWalked);

    struct State
    {
        Vec3 target;
        Frame block;
    };

    PlaceMeshes placeMeshes;
    OrbitCamera camera;
    State previous;
    State current;

    Vector<WorldSound> sounds;
    float distanceSinceFootstep = 0.f;
    bool isLeftFootNext = true;
};
} // namespace MissingFigure
