#include "BirdFormPlace.h"

#include <Core/MeshShapes.h>

namespace MissingFigure
{
namespace
{
constexpr auto cellWidth = 4.3f;
constexpr auto glideHeight = -3.2f;

struct ShownPose
{
    // Into a beat.
    float beats = 0.f;
    float effort = 0.f;

    // In the picture.
    float height = 0.f;
};

constexpr ShownPose shownPoses[] = {
    {0.12f, 0.8f, 3.4f}, {0.7f, 1.f, 0.7f}, {0.f, 0.f, glideHeight}};
constexpr auto poseCount = 3;

// A bird flying to the right, or its mirror image; `turn` brings it round toward the
// camera and `lean` shows its back.
Frame flying(float side, const Vec3& place, float turn, float lean)
{
    auto frame = Frame::fromUpAndForward({}, {0.f, 1.f, 0.f}, {side, 0.f, 0.f});
    frame = frame.turnedAbout({0.f, 1.f, 0.f}, -side * turn);
    return frame.turnedAbout({1.f, 0.f, 0.f}, lean).movedTo(place);
}

OrbitCamera studyCamera(const Vec3& target, float distance)
{
    auto camera = OrbitCamera {};
    camera.verticalFov = radians(24.f);
    camera.setTarget(target);
    camera.setYawAndPitch(0.f, 0.f);
    camera.setDistance(distance);
    return camera;
}
} // namespace

BirdStudy::BirdStudy(BirdDetail detail)
    : camera(studyCamera({0.f, 0.f, 0.f}, 25.5f))
{
    constexpr auto behind = -4.f;

    for (auto side: {-1.f, 1.f})
    {
        auto isLight = side > 0.f;
        auto objectId = isLight ? 2u : 1u;

        addPolygon(placeMeshes.staticMesh,
                   {{isLight ? 0.f : -30.f, -20.f, behind},
                    {isLight ? 30.f : 0.f, -20.f, behind},
                    {isLight ? 30.f : 0.f, 20.f, behind},
                    {isLight ? 0.f : -30.f, 20.f, behind}},
                   {{0.f, 0.f, behind}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {}},
                   {.tone = isLight ? 0.f : 1.f,
                    .medium = Medium::Woodcut,
                    .objectId = isLight ? 4u : 3u});

        auto look = isLight ? BirdLook::light(objectId) : BirdLook::dark(objectId);
        look.detail = detail;
        birds.add(BirdModel {look});

        for (auto pose = 0; pose < poseCount; ++pose)
        {
            auto mesh = placeMeshes.dynamicMeshes.size();
            placeMeshes.dynamicMeshes.create();

            auto height = shownPoses[pose].height;
            auto outer = Vec3 {side * cellWidth * 1.5f, height, 0.f};
            auto inner = Vec3 {side * cellWidth * 0.5f, height, 0.f};
            placed.add({mesh, flying(side, outer, 0.45f, 0.6f)});
            placed.add({mesh, flying(side, inner, 0.f, 0.f)});
        }
    }

    bend(0.f);
}

void BirdStudy::bend(float seconds)
{
    bentAt = seconds;

    for (auto bird = 0; bird < birds.size(); ++bird)
        for (auto index = 0; index < poseCount; ++index)
        {
            const auto& shown = shownPoses[index];
            auto time = shown.beats * birdBeatSeconds + seconds;
            birds[bird].deform(
                birdPoseAt(time, shown.effort),
                placeMeshes.dynamicMeshes[bird * poseCount + index]);
        }
}

void BirdStudy::step(const PlayerInput&, float seconds)
{
    elapsedBefore = elapsed;
    elapsed += seconds;
}

void BirdStudy::look(const Vec2& turnBy)
{
    camera.turn(turnBy.x, turnBy.y);
}

void BirdStudy::scaleDistance(float factor)
{
    camera.setDistance(camera.distance() * factor);
}

CameraView BirdStudy::cameraView(float) const
{
    return camera.toView();
}

Vector<MeshInstance> BirdStudy::instances(float) const
{
    return placed;
}

SceneLight BirdStudy::light() const
{
    auto light = SceneLight {};
    light.towardLight = normalize(Vec3 {-0.2f, 0.85f, 0.5f});
    light.shadowStrength = 0.f;

    // The print's inks are flat: a form is told by its cuts, hardly by its shade.
    light.shadowLevel = 0.6f;
    return light;
}

Vector<int> BirdStudy::bendMeshes(float blend)
{
    auto seconds = elapsedBefore + (elapsed - elapsedBefore) * blend;
    auto changed = Vector<int> {};

    if (seconds == bentAt)
        return changed;

    bend(seconds);

    for (auto index = 0; index < placeMeshes.dynamicMeshes.size(); ++index)
        changed.add(index);

    return changed;
}

const Vector<NamedView>& birdformNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"bird-study",
         "The dark and the light bird of Day and Night, from above and from the side",
         [] { return OwningPointer<Place> {new BirdStudy {}}; }},
        {"bird-study-close",
         "The same, close to the light one that glides",
         []
         {
             auto* study = new BirdStudy {};
             study->lookAt(studyCamera({cellWidth * 1.45f, glideHeight, 0.f}, 9.f));
             return OwningPointer<Place> {study};
         }},
        {"bird-study-far",
         "The same as bird-study, in the form for distant flocks",
         [] { return OwningPointer<Place> {new BirdStudy {BirdDetail::Far}}; }}};

    return views;
}
} // namespace MissingFigure
