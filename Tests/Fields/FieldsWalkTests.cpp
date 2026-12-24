#include "DrawnGround.h"

#include <Fields/PlayableFields.h>
#include <Flight/LandingGround.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace FieldsWalkChecks
{
struct Walked
{
    bool isDone = false;
    float clearance = 1.e6f;
    float mostMoved = 0.f;
    float mostTurned = 0.f;
    float lowestEye = 1.e6f;
    float mostOff = 0.f;
    float metres = 0.f;
    std::set<std::string> patches;
};

float nearestObstacle(const PlayablePlace& place, const Vec3& point)
{
    auto least = 1.e6f;

    for (const auto& obstacle: place.description().cameraObstacles)
        least = std::min(least, obstacle.distanceTo(point));

    return least;
}

// How far the feet are from what is drawn under them. A stair's walk runs through the
// inner corners of its steps, so there the tread counts.
float offTheGround(const Vec3& feet, const DrawnGround& ground)
{
    auto least = 1.e6f;

    // Right at a riser either step will do.
    for (auto aside: {-0.02f, 0.f, 0.02f})
    {
        auto point = feet + Vec3 {aside, 0.f, 0.f};
        least =
            std::min(least, std::abs(feet.y - ground.below(point, feet.y + 0.3f)));
    }

    return least;
}

Walked walkAll(PlayablePlace& place, const Vector<RouteStop>& stops, int rate)
{
    auto result = Walked {};
    auto walk = GuidedWalk {stops};
    auto ground = DrawnGround {place.description().staticMesh};
    auto lastEye = place.cameraView(1.f).frame;
    auto lastFeet = place.walker().frame().position;
    auto seconds = 1.f / (float) rate;
    auto jump = 9.6f * seconds;

    for (auto step = 0; step < 1200 * rate && !walk.isDone(); ++step)
    {
        place.step({walk.move(place)}, seconds);
        result.patches.insert(place.walker().patchId());

        auto feet = place.walker().frame().position;
        auto eye = place.cameraView(1.f).frame;
        auto off = offTheGround(
            place.description().network.treadPointAt(place.walker().surfacePoint()),
            ground);

        if (off > result.mostOff + 0.01f)
            std::cout << "off " << off << " at " << feet.x << " " << feet.y << " "
                      << feet.z << " on " << place.walker().patchId() << "\n";

        auto clear = nearestObstacle(place, eye.position);

        if (clear <= 0.f && result.clearance > 0.f)
            std::cout << "camera inside at " << eye.position.x << " "
                      << eye.position.y << " " << eye.position.z << "\n";

        if (distance(eye.position, lastEye.position) > jump)
            std::cout << "camera moved " << distance(eye.position, lastEye.position)
                      << " at " << eye.position.x << " " << eye.position.y << " "
                      << eye.position.z << " from " << feet.x << " " << feet.y << " "
                      << feet.z << " on " << place.walker().patchId() << "\n";

        auto over =
            eye.position.y - ground.below(eye.position, eye.position.y + 3.f);
        result.clearance = std::min(result.clearance, clear);
        result.lowestEye = std::min(result.lowestEye, over);
        result.mostOff = std::max(result.mostOff, off);
        result.metres += distance(feet, lastFeet);
        result.mostMoved = std::max(
            result.mostMoved, distance(eye.position, lastEye.position) / seconds);
        result.mostTurned = std::max(
            result.mostTurned, distance(eye.forward, lastEye.forward) / seconds);
        lastEye = eye;
        lastFeet = feet;
    }

    result.isDone = walk.isDone();

    if (!result.isDone)
        std::cout << "stuck on " << place.walker().patchId() << "\n";

    std::cout << rate << " Hz: " << result.metres << " m, feet off "
              << result.mostOff << ", camera clear " << result.clearance
              << ", over ground " << result.lowestEye << ", fastest "
              << result.mostMoved << " m/s, " << result.mostTurned << " rad/s\n";

    return result;
}

void checkTour(int rate)
{
    auto place = PlayableFields {fieldsPlayableSetup(fieldsArrival())};
    auto start = place.walker().frame().position;
    auto walked = walkAll(place, fieldsTour(), rate);

    check(walked.isDone);
    check(walked.mostOff < 0.08f);
    check(walked.clearance > 0.f);
    check(walked.lowestEye > 0.1f);
    check(walked.mostMoved < 9.6f);
    check(distance(place.walker().frame().position, start) < 0.1f);

    for (const auto* id: {"fields.south",
                          "fields.front",
                          "fields.stairs.south.day",
                          "fields.stairs.north.day",
                          "fields.stairs.south.night",
                          "fields.stairs.north.night",
                          "fields.ridge.10.13"})
    {
        if (!walked.patches.contains(id))
            std::cout << "never on " << id << "\n";

        check(walked.patches.contains(id));
    }
}
} // namespace FieldsWalkChecks

using namespace FieldsWalkChecks;

auto tFieldsWalkSlow =
    test("Fields/theLandIsWalkedRoundAtThirtyStepsASecond") = [] { checkTour(30); };

auto tFieldsWalkFast =
    test("Fields/theLandIsWalkedRoundAtOneHundredAndFortyFour") = []
{ checkTour(144); };

// Held one way for a minute from many places, whatever is met.
auto tFieldsWalkEdges = test("Fields/nobodyWalksOffTheLandOrIntoWalls") = []
{
    constexpr auto ways = 16;
    constexpr auto steps = 1500;
    constexpr auto stride = 0.1f;

    auto setup = fieldsPlayableSetup(fieldsArrival());
    auto ground = DrawnGround {setup.staticMesh};
    const auto& network = setup.network;
    auto worst = 0.f;
    auto furthest = -1.e6f;

    for (const auto& spot: {fieldsArrival(),
                            fieldsTakeOff(),
                            fieldsLanding(),
                            fieldsDikeWalk(false),
                            fieldsDikeWalk(true),
                            Frame::at({70.f, 0.03f, -165.f}),
                            Frame::at({-90.f, 0.03f, -157.f})})
    {
        for (auto way = 0; way < ways; ++way)
        {
            auto angle = twoPi * (float) way / (float) ways;
            auto wish = Vec3 {std::cos(angle), 0.f, std::sin(angle)};
            auto point = *network.closestTo(spot, 1.f);

            for (auto step = 0; step < steps; ++step)
            {
                auto axes = network.axesAt(point);
                auto along = Vec2 {dot(wish, axes.right()), dot(wish, axes.forward)};
                point = network.walk(point, normalize(along), stride).end;

                auto feet = network.treadPointAt(point);
                auto off = offTheGround(feet, ground);
                auto bank = fieldsLayout().innerBank.xAt(feet.z);

                if (off > worst + 0.01f)
                    std::cout << "off " << off << " at " << feet.x << " " << feet.y
                              << " " << feet.z << " on "
                              << network.patch(point.patch).id << "\n";

                worst = std::max(worst, off);
                furthest = std::max(furthest, std::abs(feet.x) - bank);

                auto mill = Vec2 {std::abs(feet.x), feet.z} - FieldsLayout::mill;

                if (length(mill) < FieldsLayout::millRadius + 0.3f)
                    check(false);

                // Nor is there a wall or a roof over anybody.
                if (ground.below(feet, 50.f) > feet.y + 0.3f)
                {
                    std::cout << "under something at " << feet.x << " " << feet.z
                              << "\n";
                    check(false);
                    step = steps;
                }
            }
        }
    }

    std::cout << "edges: feet off " << worst << ", bank " << furthest << "\n";
    check(worst < 0.08f);
    check(furthest < 0.f);
};

auto tFieldsWalkSeams = test("Fields/theFloorHasNoGapsBetweenTheDikes") = []
{
    const auto& network = fieldsNetwork();
    auto ground = Vec2 {};

    // Straight over, off every seam's own direction, without touching a wall.
    for (auto z: {-150.f, -172.3f, -190.7f, -208.f, -231.9f, -243.f})
    {
        auto point = *network.closestTo(Frame::at({-76.f, 0.f, z}), 1.f);

        for (auto step = 0; step < 1500; ++step)
        {
            auto axes = network.axesAt(point);
            auto wish = Vec3 {1.f, 0.f, 0.f};
            auto along = Vec2 {dot(wish, axes.right()), dot(wish, axes.forward)};
            auto travel = network.walk(point, normalize(along), 0.1f);

            if (travel.touchedWall)
                std::cout << "wall at " << axes.position.x << " " << axes.position.z
                          << "\n";

            check(!travel.touchedWall);
            point = travel.end;
        }

        ground.x = network.axesAt(point).position.x;
        check(ground.x > 72.f);
    }
};

auto tFieldsSpots = test("Fields/theNamedSpotsAreLevelGroundToLandOn") = []
{
    const auto& network = fieldsNetwork();

    for (const auto& spot: {fieldsArrival(),
                            fieldsTakeOff(),
                            fieldsLanding(),
                            fieldsDikeWalk(false),
                            fieldsDikeWalk(true)})
    {
        auto on = network.closestTo(spot, 0.02f);
        check(on.has_value());

        if (!on)
            continue;

        check(network.axesAt(*on).up.y > 0.99999f);

        auto place = Vec2 {spot.position.x, spot.position.z};
        auto air = Airspace {};
        air.from = place - Vec2 {3.f, 0.f};
        air.to = place + Vec2 {3.f, 0.f};
        air.radius = 4.f;

        auto landing = LandingGround {network, air};
        auto isNear = [&](const Vec3& point)
        { return distance(point, spot.position) < 4.f; };
        check(std::any_of(landing.spots().begin(), landing.spots().end(), isNear));
    }

    check(fieldsTakeOff().position.y > 4.9f);
};
