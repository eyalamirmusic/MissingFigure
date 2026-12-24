#pragma once

#include "RelativityScene.h"

#include <World/NamedViews.h>

namespace MissingFigure
{
// The opening instant, held, before a camera that can only turn its head.
class RelativityPlace final : public Place
{
public:
    explicit RelativityPlace(const CameraView& viewToUse = courtReferenceView());

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput&, float) override {}
    void look(const Vec2& turnBy) override;
    void scaleDistance(float) override {}
    CameraView cameraView(float) const override { return view; }
    Vector<MeshInstance> instances(float) const override { return shown; }
    SceneLight light() const override { return courtLight(); }

private:
    void addDrawn(const MeshData& mesh, const Frame& frame);

    PlaceMeshes placeMeshes;
    Vector<MeshInstance> shown;
    CameraView view;
};

OwningPointer<Place>
    makeRelativityPlace(const CameraView& view = courtReferenceView());

// "relativity" is the game's opening, to be played; the others hold still, but for
// those that walk by themselves.
const Vector<NamedView>& relativityNamedViews();
} // namespace MissingFigure
