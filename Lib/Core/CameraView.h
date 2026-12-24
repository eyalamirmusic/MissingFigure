#pragma once

#include "Frame.h"

namespace MissingFigure
{
// Where a picture is taken from. Clip depth runs 0 (near) to 1 (far), y up.
struct CameraView
{
    Mat4 viewMatrix() const;
    Mat4 projectionMatrix(float aspect) const;
    Mat4 viewProjectionMatrix(float aspect) const;

    // How far the middle of the picture is above the view's axis, for each metre ahead.
    float middleRise() const;

    // The point `distance` metres ahead along the axis that is seen at a clip place.
    Vec3 pointAt(const Vec2& clip, float distance, float aspect) const;

    Frame frame;
    float verticalFov = radians(45.f);

    // Slides the picture up over the scene, in picture heights, without tilting the
    // camera: below zero a level camera sees more ground, and uprights stay plumb.
    float verticalShift = 0.f;

    float nearPlane = 0.05f;
    float farPlane = 200.f;
};
} // namespace MissingFigure
