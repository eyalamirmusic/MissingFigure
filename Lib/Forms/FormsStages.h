#pragma once

#include "FormChange.h"

#include <World/NamedViews.h>

namespace MissingFigure
{
// The change laid out in a row on a floor, from the person to the lizard, for
// judging it. At no yaw they all face away.
class FormsStagesPlace final : public Place
{
public:
    enum class Showing
    {
        Bodies,

        // Close by, from over the left arm.
        PlayerMarks
    };

    FormsStagesPlace(const Vector<float>& progress,
                     float yaw,
                     Showing showing = Showing::Bodies);

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput&, float) override {}
    void look(const Vec2&) override {}
    void scaleDistance(float) override {}
    CameraView cameraView(float) const override { return view; }
    Vector<MeshInstance> instances(float) const override { return shown; }

private:
    PlaceMeshes placeMeshes;
    Vector<MeshInstance> shown;
    CameraView view;
};

const Vector<NamedView>& formsStagesNamedViews();
} // namespace MissingFigure
