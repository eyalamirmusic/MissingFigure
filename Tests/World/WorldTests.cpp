#include <World/FixedTimestep.h>
#include <World/NamedViews.h>
#include <World/OrbitCamera.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

using namespace nano;
using namespace MissingFigure;

auto tOrbitLooks = test("Orbit/looksAtTheTargetFromItsDistance") = []
{
    for (const auto& up:
         {Vec3 {0.f, 1.f, 0.f}, Vec3 {1.f, 0.f, 0.f}, Vec3 {0.f, -1.f, 0.f}})
    {
        auto camera = OrbitCamera {};
        camera.setTarget({1.f, 2.f, 3.f});
        camera.setDistance(4.f);
        camera.setUp(up);
        camera.setYawAndPitch(0.7f, -0.5f);

        auto frame = camera.toView().frame;

        check(nearlyEqual(frame.pointAlong(0.f, 0.f, 4.f), camera.target(), 1.e-4f));
        check(std::abs(dot(frame.right(), up)) < 1.e-4f);
        check(dot(frame.up, up) > 0.f);
    }
};

auto tOrbitAbove = test("Orbit/negativePitchLooksDownFromAbove") = []
{
    auto camera = OrbitCamera {};
    camera.setYawAndPitch(0.f, -0.5f);
    check(camera.toView().frame.position.y > camera.target().y);
};

auto tOrbitShift = test("Orbit/shiftReachesTheViewAndMovesNothing") = []
{
    auto camera = OrbitCamera {};
    auto plain = camera.toView();
    camera.verticalShift = -0.3f;

    check(plain.verticalShift == 0.f);
    check(camera.toView().verticalShift == -0.3f);
    check(camera.toView().frame == plain.frame);
};

auto tOrbitPitch =test("Orbit/pitchStopsShortOfThePole") = []
{
    auto camera = OrbitCamera {};
    camera.turn(0.f, 100.f);
    check(camera.pitch() == OrbitCamera::maximumPitch);
};

auto tOrbitBase = test("Orbit/hangsRigidlyFromItsBase") = []
{
    auto camera = OrbitCamera {};
    camera.setYawAndPitch(0.7f, -0.5f);
    camera.setDistance(4.f);

    auto fromIdentity = camera.toView().frame;

    camera.setBase({});
    check(camera.toView().frame == fromIdentity);

    for (auto roll: {0.4f, 1.6f, 3.f})
    {
        auto base = Frame::fromUpAndForward(
                        {1.f, 2.f, 3.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, -1.f})
                        .turnedAbout({0.f, 0.f, 1.f}, roll);

        camera.setBase(base);

        check(nearlyEqual(camera.toView().frame, base * fromIdentity, 1.e-4f));
        check(camera.up() == base.up);
        check(camera.target() == base.position);
        check(camera.yaw() == 0.7f && camera.pitch() == -0.5f);
    }
};

auto tStepCount = test("Timestep/stepsAddUpToElapsedTime") = []
{
    auto timestep = FixedTimestep {};
    auto steps = 0;

    for (auto frame = 0; frame < 600; ++frame)
    {
        steps += timestep.advance(1.0 / 60.0);
        check(timestep.blend() >= 0.f && timestep.blend() <= 1.f);
    }

    check(std::abs(steps - 1200) <= 1);
};

auto tStepStall = test("Timestep/longStallIsDropped") = []
{
    auto timestep = FixedTimestep {};
    check(timestep.advance(30.0) <= 13);
};

auto tPlaceMoves = test("StairStudy/walkingMovesTheCameraAlongItsHeading") = []
{
    auto place = stairStudyNamedViews().front().open();
    auto before = place->cameraView(1.f).frame;

    for (auto step = 0; step < 120; ++step)
        place->step({{0.f, 1.f}}, 1.f / 120.f);

    auto moved = place->cameraView(1.f).frame.position - before.position;

    check(std::abs(length(moved) - 2.4f) < 0.01f);
    check(dot(moved, before.forward) > 0.f);
    check(std::abs(moved.y) < 1.e-4f);
};
