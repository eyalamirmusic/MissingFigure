#include <Core/Frame.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace FrameChecks
{
constexpr auto allowed = 1.e-4f;

Frame tilted()
{
    return Frame::fromUpAndForward(
        {3.f, -2.f, 5.f}, {0.4f, 0.8f, -0.3f}, {1.f, 0.2f, -0.7f});
}

Frame onTheWall()
{
    return Frame::fromUpAndForward(
        {-1.f, 4.f, 0.5f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f});
}
} // namespace FrameChecks

auto tFrameDefault = test("Frame/defaultIsTheIdentity") = []
{
    auto point = Vec3 {1.f, 2.f, 3.f};

    check(Frame {}.pointToWorld(point) == point);
    check(nearlyEqual(Frame {}.right(), Vec3 {1.f, 0.f, 0.f}));
    check(nearlyEqual(Frame {}.toMatrix(), Mat4 {}));
};

auto tFrameOrthonormal = test("Frame/makerKeepsUpAndOrthonormalizes") = []
{
    auto frame = FrameChecks::tilted();

    check(nearlyEqual(frame.up, normalize(Vec3 {0.4f, 0.8f, -0.3f})));
    check(std::abs(dot(frame.up, frame.forward)) < 1.e-5f);
    check(std::abs(length(frame.forward) - 1.f) < 1.e-5f);
    check(nearlyEqual(cross(frame.right(), frame.up), -frame.forward));
};

auto tFrameParallel = test("Frame/survivesForwardAlongUp") = []
{
    auto frame = Frame::fromUpAndForward({}, {0.f, 1.f, 0.f}, {0.f, 3.f, 0.f});

    check(std::abs(length(frame.forward) - 1.f) < 1.e-5f);
    check(std::abs(dot(frame.up, frame.forward)) < 1.e-5f);
};

auto tFramePoints = test("Frame/pointsAndDirectionsRoundTrip") = []
{
    auto frame = FrameChecks::tilted();
    auto value = Vec3 {0.7f, -1.3f, 2.2f};

    check(nearlyEqual(
        frame.pointToLocal(frame.pointToWorld(value)), value, FrameChecks::allowed));
    check(nearlyEqual(frame.directionToLocal(frame.directionToWorld(value)),
                      value,
                      FrameChecks::allowed));
};

auto tFrameInverse = test("Frame/inverseUndoesTheFrame") = []
{
    auto frame = FrameChecks::tilted();
    auto point = Vec3 {4.f, 1.f, -6.f};

    check(nearlyEqual(frame * frame.inverse(), Frame {}));
    check(nearlyEqual(frame.inverse() * frame, Frame {}));
    check(nearlyEqual(frame.inverse().pointToWorld(point),
                      frame.pointToLocal(point),
                      FrameChecks::allowed));
};

auto tFrameCompose = test("Frame/compositionMatchesNestingAndMatrices") = []
{
    auto parent = FrameChecks::tilted();
    auto child = FrameChecks::onTheWall();
    auto point = Vec3 {0.5f, 2.f, -1.f};
    auto nested = parent.pointToWorld(child.pointToWorld(point));

    check(nearlyEqual(
        (parent * child).pointToWorld(point), nested, FrameChecks::allowed));
    check(nearlyEqual(transformPoint(parent.toMatrix() * child.toMatrix(), point),
                      nested,
                      FrameChecks::allowed));
};

auto tFrameRotation = test("Frame/rotationRoundTrips") = []
{
    for (const auto& frame: {FrameChecks::tilted(), FrameChecks::onTheWall()})
        check(nearlyEqual(Frame::fromRotation(frame.position, frame.rotation()),
                          frame));
};

auto tFrameInterpolate = test("Frame/interpolationMeetsBothEnds") = []
{
    auto from = FrameChecks::tilted();
    auto to = FrameChecks::onTheWall();

    check(nearlyEqual(interpolate(from, to, 0.f), from));
    check(nearlyEqual(interpolate(from, to, 1.f), to));
};

auto tFrameBetween = test("Frame/rotationBetweenOppositesIsAHalfTurn") = []
{
    auto up = Vec3 {0.f, 1.f, 0.f};

    check(nearlyEqual(rotationBetween(up, -up) * up, -up, FrameChecks::allowed));
};
