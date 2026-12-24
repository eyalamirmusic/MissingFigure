#include "BodyFraming.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// The camera takes no distance outside of these shares of its first one.
constexpr auto leastScale = 0.4f;
constexpr auto mostScale = 2.5f;

// Longer than the camera takes to come back from a study.
constexpr auto studyOver = 1.5f;

// Nearer the ground than this the view would start inside the steps of a stair.
constexpr auto lowestFocus = 0.3f;

// Of the logarithm of the distance, a second: more than any walk asks for.
constexpr auto fastestScaling = 1.f;
} // namespace

BodyFraming::BodyFraming(const CameraHints& hints)
    : startDistance(hints.distance)
{
}

float BodyFraming::distanceFor(const CameraHints& hints, float personDistance)
{
    return personDistance * hints.distance / CameraHints {}.distance;
}

Frame BodyFraming::seen(const Frame& body, const CameraHints& hints)
{
    auto height = std::max(hints.focusHeight, lowestFocus);
    return body.movedTo(body.position
                        + body.up * (height - FollowCamera::focusHeight));
}

void BodyFraming::step(FollowCamera& camera,
                       const CameraHints& hints,
                       const PlayerInput& input,
                       float seconds)
{
    sinceStudy = input.isStudying ? 0.f : sinceStudy + seconds;

    auto wanted = hints.distance / startDistance;
    auto most = std::exp(fastestScaling * seconds);

    if (sinceStudy < studyOver || wanted == bodyScale)
        return;

    bodyScale = std::clamp(wanted, bodyScale / most, bodyScale * most);
    apply(camera);
}

void BodyFraming::scaleDistance(FollowCamera& camera, float factor)
{
    if (sinceStudy < studyOver)
    {
        camera.scaleDistance(factor);
        return;
    }

    ownScale = std::clamp(ownScale * factor, leastScale, mostScale);
    apply(camera);
}

void BodyFraming::apply(FollowCamera& camera)
{
    auto wanted = std::clamp(bodyScale * ownScale, leastScale, mostScale);

    if (wanted == applied)
        return;

    camera.scaleDistance(wanted / applied);
    applied = wanted;
}
} // namespace MissingFigure
