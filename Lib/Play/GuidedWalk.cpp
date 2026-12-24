#include "GuidedWalk.h"

#include <Traversal/Turn.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace MissingFigure
{
GuidedWalk::GuidedWalk(const Vector<RouteStop>& stopsToReach)
    : stops(stopsToReach)
{
}

Vec2 GuidedWalk::move(const PlayablePlace& place)
{
    constexpr auto passedWithin = 0.15f;
    constexpr auto reachedWithin = 0.01f;
    constexpr auto braking = 2.2f;

    const auto& network = place.description().network;
    const auto& here = place.walker().surfacePoint();

    while (!isDone())
    {
        const auto& stop = stops[next];
        auto target = SurfacePoint {network.find(stop.patch), stop.position};
        auto way = target.position - here.position;
        auto left = length(way);

        if (target.patch != here.patch)
        {
            auto crossing = network.cross(here, target);

            if (!crossing)
                break;

            way = crossing->leaving.position - here.position;
            left = crossing->distance;

            // Through the join and not just up to it.
            if (length(way) < passedWithin)
            {
                auto back = Vec2 {crossing->turned.x, -crossing->turned.y};
                way += turnedBy(target.position - crossing->entering.position, back);
            }
        }

        auto isLast = next == stops.size() - 1;

        if (left <= (isLast ? reachedWithin : passedWithin))
        {
            ++next;
            continue;
        }

        auto axes = network.axesAt(here);
        auto heading = normalize(way);
        auto wish = axes.right() * heading.x + axes.forward * heading.y;
        auto strength =
            isLast ? std::min(1.f, std::sqrt(2.f * braking * left) / 1.3f) : 1.f;

        const auto& view = place.heading();
        return Vec2 {dot(wish, view.right()), dot(wish, view.forward)} * strength;
    }

    return {};
}

GuidedPlace::GuidedPlace(PlayableSetup setupToUse, const Vector<RouteStop>& stops)
    : PlayablePlace(std::move(setupToUse))
    , walk(stops)
{
}

void GuidedPlace::step(const PlayerInput& input, float seconds)
{
    auto guided = input;

    if (input.move == Vec2 {})
        guided.move = walk.move(*this);

    PlayablePlace::step(guided, seconds);
}
} // namespace MissingFigure
