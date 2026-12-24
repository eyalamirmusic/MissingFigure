#pragma once

#include <Core/CameraView.h>

namespace MissingFigure
{
// Looks at a target from a distance, its horizon set by any up vector.
class OrbitCamera
{
public:
    CameraView toView() const;

    // Positive yaw turns the view left, positive pitch tilts it up.
    void turn(float yawBy, float pitchBy);

    // Hangs the orbit from a moving frame: its position is the target, its up the
    // horizon's, and its forward is faced at zero yaw. Yaw, pitch and distance stay.
    // The identity until set; setTarget and setUp move what was set here.
    void setBase(const Frame& newBase) { base = newBase; }

    // Carries the heading round by the shortest turn, so the picture does not spin.
    void setUp(const Vec3& newUp);
    const Vec3& up() const { return base.up; }

    void setTarget(const Vec3& newTarget) { base.position = newTarget; }
    const Vec3& target() const { return base.position; }

    void setDistance(float newDistance);
    float distance() const { return orbitDistance; }

    void setYawAndPitch(float newYaw, float newPitch);
    float yaw() const { return yawAngle; }
    float pitch() const { return pitchAngle; }

    // The target, with forward the view direction flattened across up.
    Frame heading() const;

    static constexpr float maximumPitch = radians(85.f);
    static constexpr float minimumDistance = 0.5f;
    static constexpr float maximumDistance = 60.f;

    float verticalFov = radians(45.f);

    // CameraView's: away from zero the target is not in the middle of the picture.
    float verticalShift = 0.f;

private:
    // The target, up, and the direction faced at zero yaw.
    Frame base;
    float yawAngle = 0.f;
    float pitchAngle = radians(-20.f);
    float orbitDistance = 6.f;
};
} // namespace MissingFigure
