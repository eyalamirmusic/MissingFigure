#include "MapCamera.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Metres: how far the eye backs through the world, and how close to the paper it is
// when that takes over.
constexpr auto pullBack = 0.3f;
constexpr auto closest = 0.08f;
constexpr auto nearestPlane = 0.02f;
constexpr auto roomAround = 1.06f;
} // namespace

MapCamera::MapCamera(const CameraView& presentView,
                     const Vec2& playerToUse,
                     float aspect)
    : present(presentView)
    , player(playerToUse)
{
    const auto& eye = present.frame;
    auto markAt = eye.pointAlong(0.f, 0.f, closest - pullBack);

    sheetFrame.up = -eye.forward;
    sheetFrame.forward = eye.up;
    sheetFrame.position = markAt - eye.right() * player.x - eye.up * player.y;

    auto half = std::max(mapSheetSize.y, mapSheetSize.x / aspect) * 0.5f;
    farthest = half * roomAround / std::tan(present.verticalFov * 0.5f);
}

CameraView MapCamera::viewAt(float progress) const
{
    if (progress <= 0.f)
        return present;

    auto view = present;

    if (!isOnSheet(progress))
    {
        auto share = progress / passing;
        view.frame.position =
            present.frame.pointAlong(0.f, 0.f, -pullBack * share * share);
        return view;
    }

    // Each moment widens the picture by the same share, slowing at the end.
    auto share = std::min((progress - passing) / (1.f - passing), 1.f);
    auto eased = 1.f - (1.f - share) * (1.f - share);
    auto away = closest * std::pow(farthest / closest, eased);
    auto centred = (away - closest) / (farthest - closest);

    view.nearPlane = std::min(present.nearPlane, nearestPlane);
    view.frame.position = sheetFrame.pointAlong(
        player.x * (1.f - centred), away, player.y * (1.f - centred));
    return view;
}
} // namespace MissingFigure
