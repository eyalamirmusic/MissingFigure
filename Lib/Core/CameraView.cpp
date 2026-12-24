#include "CameraView.h"

#include <cmath>

namespace MissingFigure
{
Mat4 CameraView::viewMatrix() const
{
    return frame.inverse().toMatrix();
}

Mat4 CameraView::projectionMatrix(float aspect) const
{
    auto result = Mat4::perspective(aspect, verticalFov, nearPlane, farPlane);

    // Depth ahead is -z, so this lowers clip space evenly after the divide.
    result.at(2, 1) = 2.f * verticalShift;
    return result;
}

Mat4 CameraView::viewProjectionMatrix(float aspect) const
{
    return projectionMatrix(aspect) * viewMatrix();
}

float CameraView::middleRise() const
{
    return 2.f * verticalShift * std::tan(verticalFov * 0.5f);
}

Vec3 CameraView::pointAt(const Vec2& clip, float distance, float aspect) const
{
    auto halfHeight = std::tan(verticalFov * 0.5f);
    return frame.pointAlong(clip.x * halfHeight * aspect * distance,
                            (clip.y * halfHeight + middleRise()) * distance,
                            distance);
}
} // namespace MissingFigure
