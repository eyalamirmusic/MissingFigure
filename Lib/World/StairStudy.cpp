#include "StairStudy.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto walkSpeed = 2.4f;
constexpr auto footstepSpacing = 0.7f;
constexpr auto footVariation = 0.15f;
constexpr auto blockTurnSpeed = 0.6f;
constexpr auto landingDepth = 1.8f;
constexpr auto landingThickness = 0.16f;

StairFlight studyFlight()
{
    auto stair = StairFlight {};
    stair.stepCount = 9;
    stair.width = 1.4f;
    return stair;
}

Vec3 landingCentre()
{
    auto stair = studyFlight();
    return {0.f, stair.totalRise(), -stair.totalRun() - landingDepth * 0.5f};
}

PlaceMeshes buildStairStudy()
{
    auto result = PlaceMeshes {};
    auto& mesh = result.staticMesh;
    auto stair = studyFlight();
    auto landing = landingCentre();

    addBox(mesh,
           Frame::at({0.f, -0.1f, -1.5f}),
           {9.f, 0.2f, 9.f},
           {.tone = 0.72f, .objectId = 1});

    addStairFlight(mesh, {}, stair, {.tone = 0.92f, .objectId = 2});

    addBox(mesh,
           Frame::at(landing - Vec3 {0.f, landingThickness * 0.5f, 0.f}),
           {2.6f, landingThickness, landingDepth},
           {.tone = 0.88f, .objectId = 3});

    addArchedWall(mesh,
                  Frame::at(landing + Vec3 {0.f, 0.f, -0.6f}),
                  {.width = 2.6f,
                   .height = 2.7f,
                   .depth = 0.4f,
                   .openingWidth = 1.2f,
                   .springHeight = 1.5f},
                  {.tone = 0.85f, .objectId = 4});

    for (auto side: {-1.f, 1.f})
        addCylinder(mesh,
                    Frame::at({side * 1.1f, 0.f, landing.z}),
                    0.14f,
                    landing.y - landingThickness,
                    32,
                    {.tone = 0.8f, .objectId = 5});

    auto railHeight = 0.85f;
    auto railSide = stair.width * 0.5f - 0.05f;
    auto railFoot = Vec3 {railSide, stair.rise, -stair.run * 0.5f};
    auto railHead =
        Vec3 {railSide, landing.y, landing.z + landingDepth * 0.5f - 0.1f};
    auto lift = Vec3 {0.f, railHeight, 0.f};

    addTube(mesh,
            {railFoot, railFoot + lift, railHead + lift, railHead},
            0.03f,
            12,
            {.tone = 0.35f, .medium = Medium::Wood, .objectId = 6});

    result.dynamicMeshes.create();
    addBox(result.dynamicMeshes.back(),
           {},
           {0.3f, 0.3f, 0.3f},
           {.tone = 0.6f, .medium = Medium::Wood, .objectId = 7});

    return result;
}
} // namespace

StairStudy::StairStudy(const OrbitCamera& cameraToUse)
    : placeMeshes(buildStairStudy())
    , camera(cameraToUse)
{
    current.target = camera.target();
    current.block = Frame::at(landingCentre() + Vec3 {0.75f, 0.15f, 0.45f});
    previous = current;
}

OrbitCamera StairStudy::defaultCamera()
{
    auto result = OrbitCamera {};
    result.setTarget({0.f, 1.3f, -1.9f});
    result.setYawAndPitch(radians(38.f), radians(-16.f));
    result.setDistance(8.f);
    return result;
}

void StairStudy::step(const PlayerInput& input, float seconds)
{
    previous = current;

    auto heading = camera.heading();
    auto move = input.move / std::max(1.f, length(input.move));

    current.target += (heading.right() * move.x + heading.forward * move.y)
                      * (walkSpeed * seconds);
    current.block =
        current.block.turnedAbout({0.f, 1.f, 0.f}, blockTurnSpeed * seconds);

    addFootsteps(length(move) * walkSpeed * seconds);
}

void StairStudy::addFootsteps(float distanceWalked)
{
    distanceSinceFootstep += distanceWalked;

    while (distanceSinceFootstep >= footstepSpacing)
    {
        distanceSinceFootstep -= footstepSpacing;

        sounds.add({.kind = Audio::SoundKind::FootstepStone,
                    .position = current.target,
                    .variation = isLeftFootNext ? -footVariation : footVariation});

        isLeftFootNext = !isLeftFootNext;
    }
}

Vector<WorldSound> StairStudy::takeSounds()
{
    return std::exchange(sounds, {});
}

Ambience StairStudy::ambience() const
{
    return {.room = 0.35f};
}

void StairStudy::look(const Vec2& turnBy)
{
    camera.turn(turnBy.x, turnBy.y);
}

void StairStudy::scaleDistance(float factor)
{
    camera.setDistance(camera.distance() * factor);
}

CameraView StairStudy::cameraView(float blend) const
{
    auto blended = camera;
    blended.setTarget(lerp(previous.target, current.target, blend));
    return blended.toView();
}

Vector<MeshInstance> StairStudy::instances(float blend) const
{
    return {{0, interpolate(previous.block, current.block, blend)}};
}
} // namespace MissingFigure
