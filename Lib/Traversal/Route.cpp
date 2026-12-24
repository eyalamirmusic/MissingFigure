#include "Route.h"

#include "Turn.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
Route::Route(const SurfaceNetwork& networkToUse,
             const Vector<RouteStop>& stops,
             RouteKind kind,
             float turnDistance)
    : network(&networkToUse)
{
    auto points = Vector<SurfacePoint> {};

    for (const auto& stop: stops)
    {
        auto patch = network->find(stop.patch);

        if (patch < 0)
            return;

        points.add({patch, stop.position});
    }

    if (points.size() < 2)
        return;

    if (kind == RouteKind::Loop)
        points.add(SurfacePoint {points.front()});
    else
        for (auto i = points.size() - 2; i >= 0; --i)
            points.add(SurfacePoint {points[i]});

    // From the last leg made, over joins that made none themselves.
    auto turned = Vec2 {1.f, 0.f};

    for (auto i = 1; i < points.size(); ++i)
    {
        if (!addWay(points[i - 1], points[i], turned))
        {
            legs.clear();
            return;
        }
    }

    if (legs.empty())
        return;

    legs[0].turned = turnedBy(turned, legs[0].turned);
    measure(turnDistance);
}

bool Route::addWay(const SurfacePoint& from, const SurfacePoint& to, Vec2& turned)
{
    if (from.patch == to.patch)
    {
        addLeg(from, to.position, turned);
        return true;
    }

    auto crossing = network->cross(from, to);

    if (!crossing)
        return false;

    addLeg(from, crossing->leaving.position, turned);
    turned = turnedBy(turned, crossing->turned);
    addLeg(crossing->entering, to.position, turned);
    return true;
}

void Route::addLeg(const SurfacePoint& from, const Vec2& to, Vec2& turned)
{
    auto way = to - from.position;
    auto wayLength = distance(from.position, to);

    if (wayLength <= SurfacePatch::skin)
        return;

    auto leg = Leg {};
    leg.patch = from.patch;
    leg.from = from.position;
    leg.heading = normalize(way);
    leg.length = wayLength;
    leg.turned = turned;
    legs.add(leg);

    turned = {1.f, 0.f};
}

void Route::measure(float turnDistance)
{
    for (auto i = 0; i < legs.size(); ++i)
    {
        const auto& before = legs[(i + legs.size() - 1) % legs.size()];
        auto& leg = legs[i];
        auto arriving = turnedBy(before.heading, leg.turned);

        leg.corner = angleOf(turnBetween(arriving, leg.heading));
        leg.cornerLength = std::min({turnDistance, before.length, leg.length});
        leg.start = roundLength;
        roundLength += (double) leg.length;
    }
}

Route::Place Route::find(double metresWalked) const
{
    assert(isValid());

    auto metres = std::fmod(metresWalked, roundLength);

    if (metres < 0.0)
        metres += roundLength;

    auto index = legs.size() - 1;

    while (index > 0 && legs[index].start > metres)
        --index;

    auto along = (float) (metres - legs[index].start);
    return {index, std::clamp(along, 0.f, legs[index].length)};
}

SurfacePoint Route::pointAt(double metresWalked) const
{
    auto place = find(metresWalked);
    const auto& leg = legs[place.leg];

    return {leg.patch, leg.from + leg.heading * place.along};
}

Frame Route::frameAt(double metresWalked) const
{
    auto place = find(metresWalked);
    const auto& leg = legs[place.leg];
    const auto& next = legs[(place.leg + 1) % legs.size()];

    // Half of each corner is turned before it and half after.
    auto unturned = [](const Leg& cornerOf, float away)
    {
        if (away >= cornerOf.cornerLength * 0.5f)
            return 0.f;

        return cornerOf.corner * (0.5f - away / cornerOf.cornerLength);
    };

    auto angle =
        unturned(next, leg.length - place.along) - unturned(leg, place.along);
    auto heading = turnedBy(leg.heading, turnOf(angle));
    auto axes = network->axesAt({leg.patch, leg.from + leg.heading * place.along});

    return Frame::fromUpAndForward(
        axes.position, axes.up, axes.right() * heading.x + axes.forward * heading.y);
}

Frame Route::frameAtTime(double seconds, float speed, double startMetres) const
{
    return frameAt(startMetres + seconds * (double) speed);
}
} // namespace MissingFigure
