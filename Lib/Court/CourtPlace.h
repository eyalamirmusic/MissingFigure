#pragma once

#include "CourtLayout.h"

#include <World/NamedViews.h>

namespace MissingFigure
{
// The empty building seen by a still camera that can only turn its head.
class CourtPlace final : public Place
{
public:
    explicit CourtPlace(const CameraView& viewToUse = courtReferenceView());

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput&, float) override {}
    void look(const Vec2& turnBy) override;
    void scaleDistance(float) override {}
    CameraView cameraView(float) const override { return view; }
    Vector<MeshInstance> instances(float) const override { return {}; }
    SceneLight light() const override { return courtLight(); }

private:
    PlaceMeshes placeMeshes;
    CameraView view;
};

OwningPointer<Place>
    makeCourtPlace(const CameraView& view = courtReferenceView());

// "relativity", seen as the print is, and three that look at the building's other
// sides. A picture narrower than the print needs courtReferenceView(aspect).
const Vector<NamedView>& courtNamedViews();
} // namespace MissingFigure
