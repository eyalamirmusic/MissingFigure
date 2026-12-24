#include "OrbitCamera.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
CameraView OrbitCamera::toView() const
{
    auto level = heading();
    auto view = CameraView {};

    view.frame = level.turnedAbout(level.right(), pitchAngle);
    view.frame.position = target() - view.frame.forward * orbitDistance;
    view.verticalFov = verticalFov;
    view.verticalShift = verticalShift;

    return view;
}

void OrbitCamera::turn(float yawBy, float pitchBy)
{
    setYawAndPitch(yawAngle + yawBy, pitchAngle + pitchBy);
}

void OrbitCamera::setUp(const Vec3& newUp)
{
    auto unitUp = normalize(newUp);
    auto turn = rotationBetween(base.up, unitUp);
    base = Frame::fromUpAndForward(base.position, unitUp, turn * base.forward);
}

void OrbitCamera::setDistance(float newDistance)
{
    orbitDistance = std::clamp(newDistance, minimumDistance, maximumDistance);
}

void OrbitCamera::setYawAndPitch(float newYaw, float newPitch)
{
    yawAngle = std::remainder(newYaw, twoPi);
    pitchAngle = std::clamp(newPitch, -maximumPitch, maximumPitch);
}

Frame OrbitCamera::heading() const
{
    return base.turnedAbout(base.up, yawAngle);
}
} // namespace MissingFigure
