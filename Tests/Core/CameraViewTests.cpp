#include <Core/CameraView.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace CameraChecks
{
CameraView askewCamera()
{
    auto camera = CameraView {};
    camera.frame = Frame::fromUpAndForward(
        {2.f, 1.f, 4.f}, {1.f, 0.2f, 0.f}, {0.f, 0.3f, -1.f});
    return camera;
}
} // namespace CameraChecks

auto tCameraCentre = test("Camera/pointAheadLandsInTheMiddle") = []
{
    auto camera = CameraChecks::askewCamera();
    auto clip = transformPoint(camera.viewProjectionMatrix(1.6f),
                               camera.frame.pointAlong(0.f, 0.f, 5.f));

    check(std::abs(clip.x) < 1.e-4f && std::abs(clip.y) < 1.e-4f);
    check(clip.z > 0.f && clip.z < 1.f);
};

auto tCameraEdges = test("Camera/fieldOfViewReachesTheEdges") = []
{
    auto camera = CameraChecks::askewCamera();
    auto aspect = 1.6f;
    auto halfHeight = 5.f * std::tan(camera.verticalFov * 0.5f);
    auto clip = transformPoint(
        camera.viewProjectionMatrix(aspect),
        camera.frame.pointAlong(halfHeight * aspect, halfHeight, 5.f));

    check(std::abs(clip.x - 1.f) < 1.e-3f && std::abs(clip.y - 1.f) < 1.e-3f);
};

auto tCameraDepth = test("Camera/depthRunsFromNearToFar") = []
{
    auto camera = CameraChecks::askewCamera();
    auto matrix = camera.viewProjectionMatrix(1.f);
    auto depthAt = [&](float distance)
    {
        return transformPoint(matrix, camera.frame.pointAlong(0.f, 0.f, distance)).z;
    };

    check(std::abs(depthAt(camera.nearPlane)) < 1.e-3f);
    check(std::abs(depthAt(camera.farPlane) - 1.f) < 1.e-3f);
    check(depthAt(2.f) < depthAt(3.f));
};

auto tCameraNoShift = test("Camera/noShiftIsThePlainPerspective") = []
{
    auto camera = CameraChecks::askewCamera();
    auto plain = Mat4::perspective(
        1.6f, camera.verticalFov, camera.nearPlane, camera.farPlane);
    auto matrix = camera.projectionMatrix(1.6f);

    for (auto column = 0; column < 4; ++column)
        for (auto row = 0; row < 4; ++row)
            check(matrix.at(column, row) == plain.at(column, row));

    check(camera.middleRise() == 0.f);
    check(camera.pointAt({}, 9.f, 1.6f) == camera.frame.pointAlong(0.f, 0.f, 9.f));
};

auto tCameraShift = test("Camera/shiftSlidesThePictureInHeights") = []
{
    auto camera = CameraChecks::askewCamera();
    auto point = camera.frame.pointAlong(1.f, -0.6f, 5.f);
    auto plain = transformPoint(camera.viewProjectionMatrix(1.6f), point);

    // Clip space is two units to a picture height.
    camera.verticalShift = -0.25f;
    auto shifted = transformPoint(camera.viewProjectionMatrix(1.6f), point);

    check(std::abs(shifted.x - plain.x) < 1.e-5f);
    check(std::abs(shifted.y - plain.y - 0.5f) < 1.e-5f);
    check(std::abs(shifted.z - plain.z) < 1.e-6f);
};

auto tCameraPlumb = test("Camera/uprightsStayPlumbUnderAShiftedLevelCamera") = []
{
    auto leanOf = [](const CameraView& camera)
    {
        auto matrix = camera.viewProjectionMatrix(1.742f);
        auto foot = transformPoint(matrix, {40.f, 0.f, -90.f});
        auto tip = transformPoint(matrix, {40.f, 30.f, -90.f});
        check(tip.y > foot.y + 0.1f);
        return std::abs(tip.x - foot.x);
    };

    auto level = CameraView {};
    level.frame = Frame::at({0.f, 109.7f, 45.f});
    level.verticalFov = radians(55.9f);
    level.verticalShift = -0.387f;
    check(leanOf(level) < 1.e-5f);

    auto pitched = CameraView {};
    pitched.frame = Frame::at({0.f, 100.f, 0.f})
                        .turnedAbout({1.f, 0.f, 0.f}, radians(-24.2f));
    check(leanOf(pitched) > 0.01f);
};

auto tCameraRoundTrip = test("Camera/pointsProjectBackToWhereTheyWereSeen") = []
{
    for (auto shift: {-0.387f, 0.f, 0.6f})
    {
        auto camera = CameraChecks::askewCamera();
        camera.verticalShift = shift;
        auto matrix = camera.viewProjectionMatrix(1.6f);

        for (auto x: {-0.9f, 0.f, 0.7f})
            for (auto y: {-0.8f, 0.f, 1.f})
                for (auto distance: {0.5f, 6.f, 80.f})
                {
                    auto point = camera.pointAt({x, y}, distance, 1.6f);
                    auto clip = transformPoint(matrix, point);
                    check(std::abs(clip.x - x) < 1.e-4f);
                    check(std::abs(clip.y - y) < 1.e-4f);
                    check(std::abs(-camera.frame.pointToLocal(point).z - distance)
                          < distance * 1.e-4f);
                }
    }
};
