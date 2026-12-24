#include "FormsStages.h"

#include <Core/MeshShapes.h>

namespace MissingFigure
{
namespace
{
constexpr auto spacing = 1.45f;

// Level with the row and a little above it, for a wide picture.
CameraView rowView()
{
    auto view = CameraView {};
    view.frame.position = {0.f, 3.4f, 10.f};
    view.frame = view.frame.turnedAbout({1.f, 0.f, 0.f}, radians(-15.5f));
    view.verticalFov = radians(13.5f);
    return view;
}

NamedView rowOf(const std::string& name,
                const std::string& description,
                const Vector<float>& progress,
                float yaw)
{
    return {name,
            description,
            [=]
            { return OwningPointer<Place> {new FormsStagesPlace {progress, yaw}}; }};
}
} // namespace

FormsStagesPlace::FormsStagesPlace(const Vector<float>& progress,
                                   float yaw,
                                   Showing showing)
    : view(rowView())
{
    auto showsMarks = showing == Showing::PlayerMarks;

    if (showsMarks)
    {
        view.frame = Frame::at({0.f, 0.f, 1.3f});
        view.verticalFov = radians(14.f);
        view.nearPlane = 0.4f;

        // Nothing but the arm: the bodies in the row reach behind one another.
        view.farPlane = 1.36f;
    }
    else
        addQuad(
            placeMeshes.staticMesh, {}, 40.f, 40.f, {.tone = 0.9f, .objectId = 1});

    auto change = FormChange {{.hasCuffMark = true, .objectId = 900},
                              {.objectId = 900, .hasForkMark = true}};

    for (auto index = 0; index < progress.size(); ++index)
    {
        auto middle = (float) (progress.size() - 1) * 0.5f;
        auto place = Frame::at({((float) index - middle) * spacing, 0.f, 0.f});

        const auto& mesh = placeMeshes.dynamicMeshes.add(
            change.update(progress[index], change.standing(progress[index])));

        if (showsMarks)
        {
            // The mark in the middle of its part of the row, seen along the way out
            // of the skin it is on.
            auto middle = Vec3 {};
            auto count = mesh.vertices.size() - change.skinVertexCount();

            for (auto vertex = change.skinVertexCount();
                 vertex < mesh.vertices.size();
                 ++vertex)
                middle += mesh.vertices[vertex].position / (float) count;

            auto out = change.markNormal();
            auto turn = rotationBetween(out, {0.f, 0.f, 1.f});
            place = Frame::fromRotation(
                Vec3 {place.position.x * 0.24f, 0.f, 0.f} - turn * middle, turn);
        }
        else
            place = place.turnedAbout(place.up, yaw);

        shown.add({index, place});
    }
}

const Vector<NamedView>& formsStagesNamedViews()
{
    static const auto quarters = Vector<float> {0.f, 0.25f, 0.5f, 0.75f, 1.f};
    static const auto between = Vector<float> {0.4f, 0.6f, 0.7f, 0.85f, 0.93f};
    static const auto nearTheEnd = Vector<float> {0.3f, 0.92f, 1.f};
    constexpr auto toTheRight = radians(-90.f);
    constexpr auto awayToTheRight = radians(-40.f);

    static const auto views = Vector<NamedView> {
        rowOf("forms-stages-side",
              "Person to lizard in quarters, from the side",
              quarters,
              toTheRight),
        rowOf("forms-stages-behind",
              "The same from three-quarters behind",
              quarters,
              awayToTheRight),
        rowOf("forms-between-side",
              "Person to lizard between the quarters, from the side",
              between,
              toTheRight),
        rowOf("forms-between-behind",
              "The same from three-quarters behind",
              between,
              awayToTheRight),
        {"forms-marks",
         "The fork on the left cuff becoming the one on the left forefoot",
         []
         {
             return OwningPointer<Place> {new FormsStagesPlace {
                 nearTheEnd, 0.f, FormsStagesPlace::Showing::PlayerMarks}};
         }}};

    return views;
}
} // namespace MissingFigure
