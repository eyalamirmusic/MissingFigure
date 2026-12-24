#pragma once

#include "BirdModel.h"

#include <World/NamedViews.h>
#include <World/OrbitCamera.h>

namespace MissingFigure
{
// The two birds against each other's sky, each from above in one column and from the
// side in the next, with the wings up, on the way down, and gliding.
class BirdStudy final : public Place
{
public:
    explicit BirdStudy(BirdDetail detail = BirdDetail::Near);

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override;
    void scaleDistance(float factor) override;
    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    SceneLight light() const override;
    Vector<int> bendMeshes(float blend) override;

    void lookAt(const OrbitCamera& newCamera) { camera = newCamera; }

private:
    void bend(float seconds);

    Vector<BirdModel> birds;
    PlaceMeshes placeMeshes;
    Vector<MeshInstance> placed;
    OrbitCamera camera;

    float elapsed = 0.f;
    float elapsedBefore = 0.f;
    float bentAt = 0.f;
};

const Vector<NamedView>& birdformNamedViews();
} // namespace MissingFigure
