#include "BirdChangePlace.h"

#include <Core/MeshShapes.h>

namespace MissingFigure
{
namespace
{
constexpr auto stageCount = 7;

// Placed by the middle between the shoulders, about where the bird's middle is.
constexpr auto standingShoulders = 1.4f;

Vec3 sidePlace(int stage)
{
    return {(float) stage * 3.15f - 9.9f, 4.2f, 0.f};
}

struct FrontPlace
{
    float x = 0.f;
    float y = 0.f;

    // Toward the camera, to be seen from above: further once the body lies level.
    float lean = 0.f;
};

// The first four stages are narrow enough to share a row.
constexpr FrontPlace frontPlaces[stageCount] = {{-9.6f, 1.1f, 42.f},
                                                {-6.2f, 1.1f, 42.f},
                                                {-1.4f, 1.1f, 42.f},
                                                {6.f, 1.1f, 42.f},
                                                {-7.2f, -3.2f, 72.f},
                                                {0.f, -3.2f, 60.f},
                                                {7.2f, -3.2f, 60.f}};

Frame standingAt(const Vec3& shoulders, const Vec3& forward, float lean)
{
    auto frame = Frame::fromUpAndForward({}, {0.f, 1.f, 0.f}, forward)
                     .turnedAbout({1.f, 0.f, 0.f}, lean);
    return frame.movedTo(shoulders - frame.up * standingShoulders);
}
} // namespace

BirdChangeStudy::BirdChangeStudy(float from, float to)
{
    camera.verticalFov = radians(12.f);
    camera.setTarget({0.f, 0.f, 0.f});
    camera.setYawAndPitch(0.f, 0.f);
    camera.setDistance(58.f);

    constexpr auto behind = -6.f;
    addPolygon(placeMeshes.staticMesh,
               {{-40.f, -25.f, behind},
                {40.f, -25.f, behind},
                {40.f, 25.f, behind},
                {-40.f, 25.f, behind}},
               {{0.f, 0.f, behind}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {}},
               {.tone = 1.f, .medium = Medium::Paper, .objectId = 2});

    auto change = BirdChange {{.objectId = 1}, BirdLook::dark(1)};

    for (auto stage = 0; stage < stageCount; ++stage)
    {
        auto share = (float) stage / (float) (stageCount - 1);
        placeMeshes.dynamicMeshes.add(
            change.update(from + (to - from) * share, change.standing()));

        const auto& front = frontPlaces[stage];
        placed.add({stage, standingAt(sidePlace(stage), {1.f, 0.f, 0.f}, 0.f)});
        placed.add({stage,
                    standingAt({front.x, front.y, 0.f},
                               {0.45f, 0.f, 1.f},
                               radians(front.lean))});
    }
}

void BirdChangeStudy::look(const Vec2& turnBy)
{
    camera.turn(turnBy.x, turnBy.y);
}

void BirdChangeStudy::scaleDistance(float factor)
{
    camera.setDistance(camera.distance() * factor);
}

CameraView BirdChangeStudy::cameraView(float) const
{
    return camera.toView();
}

Vector<MeshInstance> BirdChangeStudy::instances(float) const
{
    return placed;
}

SceneLight BirdChangeStudy::light() const
{
    auto light = SceneLight {};
    light.towardLight = normalize(Vec3 {-0.2f, 0.85f, 0.5f});
    light.shadowStrength = 0.f;
    light.shadowLevel = 0.6f;
    return light;
}

const Vector<NamedView>& birdchangeNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"bird-change",
         "A person becoming the dark bird in seven stages, from the side and in front",
         [] { return OwningPointer<Place> {new BirdChangeStudy {0.f, 1.f}}; }},
        {"bird-change-middle",
         "The same, seven stages of the middle of the change",
         [] { return OwningPointer<Place> {new BirdChangeStudy {0.4f, 0.88f}}; }}};

    return views;
}
} // namespace MissingFigure
