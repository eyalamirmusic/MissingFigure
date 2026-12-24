#pragma once

#include "BirdChange.h"

#include <World/NamedViews.h>
#include <World/OrbitCamera.h>

namespace MissingFigure
{
// Someone becoming the dark bird in seven stages: from the side in the first row, and
// from the front and above in the two under it.
class BirdChangeStudy final : public Place
{
public:
    // Even stages of the progress between these two.
    BirdChangeStudy(float from, float to);

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput&, float) override {}
    void look(const Vec2& turnBy) override;
    void scaleDistance(float factor) override;
    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    SceneLight light() const override;

private:
    PlaceMeshes placeMeshes;
    Vector<MeshInstance> placed;
    OrbitCamera camera;
};

const Vector<NamedView>& birdchangeNamedViews();
} // namespace MissingFigure
