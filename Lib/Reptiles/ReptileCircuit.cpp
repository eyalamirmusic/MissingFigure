#include "ReptileCircuit.h"

#include <Lizard/TileOutline.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto up = Vec3 {0.f, 1.f, 0.f};

// Off the page, between its gray and the construction lines over it.
constexpr auto drawingLift = 0.007f;

// The line the body's middle takes, near the ground. From the tile on the left of
// the page down its pattern, round at the near edge, up the book's spine, over its
// cover, the set square and the polyhedron, along the light box and the packet in
// the vessel and over the rim.
Vector<Vec3> routePoints()
{
    return {
        {-4.36f, 0.18f, -1.57f}, {-4.28f, 0.18f, -0.75f}, {-3.85f, 0.18f, 0.35f},
        {-2.95f, 0.18f, 1.45f},  {-2.15f, 0.18f, 2.60f},  {-1.84f, 0.18f, 3.73f},
        {-1.80f, 0.18f, 4.40f},  {-1.60f, 0.18f, 4.98f},  {-1.10f, 0.18f, 5.08f},
        {-0.68f, 0.18f, 4.58f},  {-0.16f, 0.18f, 3.84f},  {0.38f, 0.18f, 3.38f},
        {1.05f, 0.18f, 3.14f},   {1.68f, 0.35f, 3.02f},   {1.88f, 0.75f, 2.98f},
        {2.35f, 1.07f, 2.86f},   {3.10f, 1.07f, 2.50f},   {3.72f, 1.07f, 2.22f},
        {4.05f, 1.07f, 1.62f},   {3.86f, 1.10f, 0.82f},   {3.38f, 1.30f, 0.12f},
        {2.75f, 1.65f, -0.45f},  {2.20f, 1.95f, -0.95f},  {1.57f, 2.31f, -1.50f},
        {0.80f, 2.75f, -2.22f},  {0.10f, 3.10f, -2.80f},  {-0.50f, 3.35f, -3.13f},
        {-1.17f, 3.12f, -3.39f}, {-1.80f, 3.12f, -3.55f}, {-2.40f, 3.30f, -3.66f},
        {-2.90f, 3.42f, -3.70f}, {-3.50f, 3.10f, -3.72f}, {-4.00f, 3.20f, -3.74f},
        {-4.46f, 3.56f, -3.66f}, {-4.90f, 3.18f, -3.36f}, {-5.20f, 2.65f, -3.02f},
        {-5.27f, 2.36f, -2.60f}, {-5.18f, 1.75f, -2.52f}, {-5.05f, 1.05f, -2.50f},
        {-4.90f, 0.45f, -2.32f}, {-4.62f, 0.18f, -1.98f}};
}

// How far to the nearest gap that a body stretches over: from the polyhedron to the
// light box, and from there up to the packet.
float toCrossing(const Vec3& point)
{
    auto toBox = length(point - Vec3 {-2.50f, 3.45f, -3.68f});
    auto toPacket = length(point - Vec3 {-4.05f, 3.30f, -3.66f});
    return std::min(toBox, toPacket);
}

// Where the tiles of the round lie, and how far before a tile's middle an animal
// that is all in it counts as being: the print's animals have come this far out.
struct StationPlace
{
    Vec3 middle;
    float before = 0.f;

    // The print's tails lie nearer the bodies than their tiles' do.
    float tailSwing = 0.f;
    float tailSize = 1.f;
};

Vector<StationPlace> stationPlaces()
{
    return {{{-4.36f, 0.18f, -1.57f}, -0.30f},
            {{-1.84f, 0.18f, 3.73f}, 0.15f, radians(75.f), 0.5f},
            {{-0.16f, 0.18f, 3.84f}, 0.75f, radians(38.f), 0.55f}};
}

float smoothBetween(float from, float to, float value)
{
    auto amount = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

Vec3 curveBetween(const Vec3& before,
                  const Vec3& from,
                  const Vec3& to,
                  const Vec3& after,
                  float amount)
{
    auto square = amount * amount;
    auto cube = square * amount;
    return (before * (2.f * square - cube - amount)
            + from * (2.f - 5.f * square + 3.f * cube)
            + to * (amount + 4.f * square - 3.f * cube) + after * (cube - square))
           * 0.5f;
}

// Every point becomes the weighted mean of itself and its neighbours on the loop.
void soften(Vector<Vec3>& loop)
{
    auto count = loop.size();
    auto first = loop.front();
    auto before = loop.back();

    for (auto index = 0; index < count; ++index)
    {
        const auto& after = index + 1 < count ? loop[index + 1] : first;
        auto here = loop[index];
        loop[index] = here * 0.5f + (before + after) * 0.25f;
        before = here;
    }
}

double lengthOf(const Vector<Vec3>& loop)
{
    auto result = 0.0;

    for (auto index = 0; index < loop.size(); ++index)
        result += (double) length(loop[(index + 1) % loop.size()] - loop[index]);

    return result;
}

Vector<Vec3> evenlySpaced(const Vector<Vec3>& loop, int count)
{
    auto result = Vector<Vec3> {};
    result.reserve(count);

    auto spacing = lengthOf(loop) / (double) count;
    auto passed = 0.0;

    for (auto index = 0; index < loop.size(); ++index)
    {
        const auto& from = loop[index];
        const auto& to = loop[(index + 1) % loop.size()];
        auto piece = (double) length(to - from);

        while (result.size() < count
               && (double) result.size() * spacing <= passed + piece)
        {
            auto amount = ((double) result.size() * spacing - passed) / piece;
            result.add(lerp(from, to, (float) amount));
        }

        passed += piece;
    }

    while (result.size() < count)
        result.add(loop.front());

    return result;
}

Vec2 inside(const Plan& plan, const Vec2& point)
{
    if (contains(plan, point))
        return point;

    auto nearest = plan[0];
    auto nearestSquare = 1.e12f;

    for (auto index = 0; index < plan.size(); ++index)
    {
        const auto& from = plan[index];
        auto edge = plan[(index + 1) % plan.size()] - from;
        auto amount = dot(point - from, edge) / lengthSquared(edge);
        auto candidate = from + edge * std::clamp(amount, 0.f, 1.f);
        auto square = lengthSquared(candidate - point);

        if (square < nearestSquare)
        {
            nearestSquare = square;
            nearest = candidate;
        }
    }

    return nearest;
}

// Sooner than the rest of the body by `lead`, but whole and flat with it.
float ahead(float progress, float lead)
{
    return std::clamp(progress + lead * 4.f * progress * (1.f - progress), 0.f, 1.f);
}

// The print's animals come out with the legs on their right first, and go back in
// with those last: the left side is the one in the pattern.
constexpr auto legLeads =
    Array<float, lizardLimbCount> {-0.2f, 0.42f, -0.2f, 0.26f};

LizardEmergence emerged(float amount, bool isSinking)
{
    auto at = [&](float outBy)
    {
        return isSinking ? LizardEmergence::sinkingHeadFirst(1.f - outBy)
                         : LizardEmergence::risingHeadFirst(outBy);
    };

    auto result = at(amount);

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
        result.limbs[limb] = at(ahead(amount, legLeads[limb])).limbs[limb];

    return result;
}
} // namespace

LizardGround CircuitStation::drawnAt(const Vec2& offset) const
{
    static const auto& region = drawnRegion();
    auto place = inside(region, middle + right * offset.x + ahead * offset.y);
    return {{place.x, DeskLayout::pageHeight + drawingLift, place.y}, up};
}

ReptileCircuit::ReptileCircuit(const DeskSurface& surfaceToUse)
    : surface(surfaceToUse)
{
    lay();
    addStations();
    summitDistance = nearestDistance({-1.12f, 3.12f, -3.36f});
}

void ReptileCircuit::lay()
{
    constexpr auto stepsPerPoint = 20;
    constexpr auto passes = 90;
    constexpr auto ride = bodyRounding.edge;
    constexpr auto spacing = 0.02;

    auto points = routePoints();
    auto loop = Vector<Vec3> {};

    for (auto index = 0; index < points.size(); ++index)
    {
        auto at = [&](int offset)
        {
            auto count = points.size();
            return points[(index + offset + count) % count] + up * ride;
        };

        for (auto step = 0; step < stepsPerPoint; ++step)
            loop.add(curveBetween(at(-1),
                                  at(0),
                                  at(1),
                                  at(2),
                                  (float) step / (float) stepsPerPoint));
    }

    loop = evenlySpaced(loop, loop.size());

    // Lies on the ground where that is near and crosses a gap without going down
    // into it, always clear of everything.
    for (auto pass = 0; pass < passes; ++pass)
    {
        soften(loop);

        for (auto& point: loop)
        {
            auto here = surface.reach(point, bodyRounding.corner);
            auto off = here.distance - ride;
            auto isInside = off < 0.f;
            auto pull = isInside
                            ? 1.f
                            : 0.25f * (1.f - smoothBetween(0.1f, 0.4f, off))
                                  * smoothBetween(0.25f, 0.6f, toCrossing(point));
            point -= here.normal * (off * pull);
        }
    }

    for (auto pass = 0; pass < 6; ++pass)
        soften(loop);

    loop = evenlySpaced(loop, (int) std::ceil(lengthOf(loop) / spacing));
    total = lengthOf(loop);

    auto ups = Vector<Vec3> {};

    for (const auto& point: loop)
        ups.add(surface.reach(point, bodyRounding.corner).normal);

    for (auto pass = 0; pass < 100; ++pass)
        soften(ups);

    for (auto index = 0; index < loop.size(); ++index)
    {
        auto count = loop.size();
        auto forward = loop[(index + 1) % count] - loop[(index + count - 1) % count];
        auto alongRoute = normalize(forward);
        auto away =
            normalize(ups[index] - alongRoute * dot(ups[index], alongRoute));
        samples.add({loop[index] - away * ride, away});
    }
}

void ReptileCircuit::addStations()
{
    const auto& unit = tileOutline();

    for (const auto& place: stationPlaces())
    {
        const auto& tile = nearestTile(place.middle);
        auto station = CircuitStation {};
        station.tile = tile.index;
        station.gray = tile.gray;
        station.tone = tile.tone;
        station.toMiddle = (double) place.before;
        station.tailSwing = place.tailSwing;
        station.tailSize = place.tailSize;
        station.distance =
            wrapped(nearestDistance(tile.centre) - station.toMiddle);

        // The one linear map that takes the drawing's outline to the page's.
        auto planOf = [&](int corner)
        { return Vec2 {tile.outline[corner].x, tile.outline[corner].z}; };

        constexpr auto third = tileCornerCount / 3;
        auto one = unit[third] - unit[0];
        auto other = unit[2 * third] - unit[0];
        auto oneDrawn = planOf(third) - planOf(0);
        auto otherDrawn = planOf(2 * third) - planOf(0);
        auto size = cross2(one, other);

        station.right = (oneDrawn * other.y - otherDrawn * one.y) / size;
        station.ahead = (otherDrawn * one.x - oneDrawn * other.x) / size;
        station.middle =
            planOf(0) - station.right * unit[0].x - station.ahead * unit[0].y;
        allStations.add(station);
    }
}

double ReptileCircuit::wrapped(double distance) const
{
    auto rest = distance - total * std::floor(distance / total);
    return rest < total ? rest : 0.0;
}

ReptileCircuit::Sample ReptileCircuit::sampleAt(double distance) const
{
    auto place = wrapped(distance) / total * (double) samples.size();
    auto index = std::min((int) place, samples.size() - 1);
    auto amount = (float) (place - (double) index);
    const auto& from = samples[index];
    const auto& to = samples[(index + 1) % samples.size()];
    return {lerp(from.position, to.position, amount),
            normalize(lerp(from.up, to.up, amount))};
}

Frame ReptileCircuit::bodyAt(double distance) const
{
    constexpr auto reach = 0.03;
    auto here = sampleAt(distance);
    auto height = bodyRounding.edge;
    auto before = sampleAt(distance - reach);
    auto after = sampleAt(distance + reach);
    return Frame::fromUpAndForward(here.position,
                                   here.up,
                                   after.position + after.up * height
                                       - before.position - before.up * height);
}

LizardSurface ReptileCircuit::bodyGround(double distance) const
{
    return [this, distance](const Vec2& offset) -> LizardGround
    {
        auto there = bodyAt(distance + (double) offset.y);
        return {there.pointAlong(offset.x, 0.f, 0.f), there.up};
    };
}

LizardSurface ReptileCircuit::footGround(double distance) const
{
    return [this, distance](const Vec2& offset) -> LizardGround
    {
        // Feels for the ground from a little above the body's own.
        constexpr auto feel = 0.06f;

        // Keeps two places beyond one edge from being the very same.
        constexpr auto give = 0.02f;

        auto there = bodyAt(distance + (double) offset.y);
        auto from = there.pointAlong(offset.x, feel, 0.f);
        auto ground = surface.nearest(from);
        ground.position =
            lerp(ground.position, from - there.up * feel, give);
        return ground;
    };
}

double ReptileCircuit::nearestDistance(const Vec3& point) const
{
    auto nearest = 0;

    for (auto index = 0; index < samples.size(); ++index)
        if (lengthSquared(samples[index].position - point)
            < lengthSquared(samples[nearest].position - point))
            nearest = index;

    return total * (double) nearest / (double) samples.size();
}

double ReptileCircuit::sinceLeaving(double distance,
                                    const CircuitErrand& errand) const
{
    return errand.from < 0 ? total
                           : onwards(allStations[errand.from].distance, distance);
}

double ReptileCircuit::untilEntering(double distance,
                                     const CircuitErrand& errand) const
{
    return errand.to < 0 ? total
                         : onwards(distance, allStations[errand.to].distance);
}

float ReptileCircuit::emergence(double distance, const CircuitErrand& errand) const
{
    auto nearest =
        std::min(sinceLeaving(distance, errand), untilEntering(distance, errand));
    return (float) std::min(1.0, nearest / emergenceLength);
}

int ReptileCircuit::stationUnder(double distance, const CircuitErrand& errand) const
{
    if (untilEntering(distance, errand) < emergenceLength)
        return errand.to;

    return sinceLeaving(distance, errand) < emergenceLength ? errand.from : -1;
}

LizardPose ReptileCircuit::poseAt(double distance, const CircuitErrand& errand) const
{
    auto pose = LizardPose {};
    pose.emergence = emerged(emergence(distance, errand),
                             untilEntering(distance, errand) < emergenceLength);

    if (auto index = stationUnder(distance, errand); index >= 0)
    {
        const auto& station = allStations[index];
        auto stirred = smoothBetween(0.f, 0.22f, emergence(distance, errand));
        pose.tailSwing = station.tailSwing * stirred;
        pose.tailSize = 1.f + (station.tailSize - 1.f) * stirred;
        pose.tailEvened = stirred;
    }

    auto fromSummit = std::remainder(distance - summitDistance, total);
    auto resting = 1.f - smoothBetween(0.15f, 1.f, (float) std::abs(fromSummit));
    auto around = (float) (wrapped(distance) / total) * twoPi;

    // Looks about a little on the way, always in the same places.
    pose.headTurn = 0.16f * std::sin(around * 5.f) * (1.f - resting);
    pose.headLift = 0.12f + 0.1f * std::sin(around * 7.f + 1.f);
    pose.headLift += (1.f - pose.headLift) * resting;
    pose.crouch = 0.6f * resting;
    return pose;
}

const ReptileCircuit& deskCircuit()
{
    static const auto circuit = ReptileCircuit {deskSurface()};
    return circuit;
}
} // namespace MissingFigure
