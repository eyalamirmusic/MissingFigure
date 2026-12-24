#include <Canal/GardenBird.h>
#include <Canal/PlayableCanal.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace GardenBirdChecks
{
const Vec3 inTheRoom {3.5f, -0.79f, -7.4f};

float nearestObstacle(const Vector<CameraObstacle>& obstacles, const Vec3& point)
{
    auto least = 1.e6f;

    for (const auto& obstacle: obstacles)
        least = std::min(least, obstacle.distanceTo(point));

    return least;
}

// Whether the segment meets any triangle.
bool isBlocked(const MeshData& mesh, const Vec3& from, const Vec3& to)
{
    auto way = to - from;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]].position;
        auto ab = b - a;
        auto ac = c - a;
        auto over = cross(way, ac);
        auto size = dot(ab, over);

        if (std::abs(size) < 1.e-12f)
            continue;

        auto offset = from - a;
        auto u = dot(offset, over) / size;
        auto side = cross(offset, ab);
        auto v = dot(way, side) / size;
        auto t = dot(ac, side) / size;

        if (u >= 0.f && v >= 0.f && u + v <= 1.f && t >= 0.f && t <= 1.f)
            return true;
    }

    return false;
}

struct Visit
{
    bool isDone = false;
    bool wasBirdHomeUntilTheRoom = true;
    float clearance = 1.e6f;
    float mostMoved = 0.f;
    std::set<std::string> patches;
};

Visit visit(PlayableCanal& place, const Vector<RouteStop>& stops, int rate)
{
    auto result = Visit {};
    auto walk = GuidedWalk {stops};
    auto last = place.cameraView(1.f).frame.position;

    for (auto step = 0; step < 90 * rate && !walk.isDone(); ++step)
    {
        place.step({walk.move(place)}, 1.f / (float) rate);
        result.patches.insert(place.walker().patchId());

        if (place.gardenBird().isAway() && !result.patches.contains("under.garden"))
            result.wasBirdHomeUntilTheRoom = false;

        auto eye = place.cameraView(1.f).frame.position;
        auto clear = nearestObstacle(place.description().cameraObstacles, eye);

        if (clear <= 0.f && result.clearance > 0.f)
            std::cout << "in an obstacle at " << eye.x << " " << eye.y << " "
                      << eye.z << " from " << place.walker().patchId() << "\n";

        result.clearance = std::min(result.clearance, clear);
        result.mostMoved = std::max(result.mostMoved, distance(eye, last));
        last = eye;
    }

    result.isDone = walk.isDone();

    if (!result.isDone)
        std::cout << "stuck on " << place.walker().patchId() << "\n";

    return result;
}
} // namespace GardenBirdChecks

using namespace GardenBirdChecks;

auto tGardenWalk = test("Canal/theGardensUndersideIsVisitedOnFootAndLeft") = []
{
    for (auto rate: {30, 144})
    {
        auto place = makePlayableCanal(true);
        auto there = visit(*place, canalGardenTour(), rate);
        std::cout << rate << " Hz: clearance " << there.clearance << ", moved "
                  << there.mostMoved * (float) rate << " m/s\n";
        check(there.isDone);
        check(there.clearance > 0.f);
        check(there.mostMoved * (float) rate < 9.6f);
        check(there.wasBirdHomeUntilTheRoom);
        check(place->gardenBird().isAway());

        for (const auto* id: {"span.stair", "under.landing", "under.garden"})
            check(there.patches.contains(id));

        auto stops = canalGardenTour();
        std::reverse(stops.begin(), stops.end());
        auto back = visit(*place, stops, rate);
        check(back.isDone);
        check(back.clearance > 0.f);
        check(back.mostMoved * (float) rate < 9.6f);
        check(place->walker().patchId() == "towpath.west");
    }
};

auto tGardenClosed = test("Canal/theBirdStaysWhileThereIsNoWayToIt") = []
{
    auto place = makePlayableCanal(false);

    // Along the terrace over it, and down to the end of the stair.
    auto walk = GuidedWalk {canalTour(false)};

    for (auto step = 0; step < 150 * 60 && !walk.isDone(); ++step)
        place->step({walk.move(*place)}, 1.f / 60.f);

    check(walk.isDone());
    check(!place->gardenBird().isAway());

    auto above = GardenBird {};
    above.step({3.f, 3.06f, -9.f}, 1.f);
    check(!above.isAway());
};

auto tBirdHome = test("Canal/theBirdHangsInItsArchUntilItLeaves") = []
{
    const auto& layout = canalLayout();
    check(nearlyEqual(GardenBird::frameAt(0.f), layout.birdFrame));
    check(nearlyEqual(GardenBird::frameAt(0.02f), layout.birdFrame, 0.01f));

    auto still = GardenBird::meshAt(0.f);
    auto leaving = GardenBird::meshAt(0.02f);
    auto most = 0.f;

    for (auto index = 0; index < still.vertices.size(); ++index)
        most = std::max(most,
                        distance(still.vertices[index].position,
                                 leaving.vertices[index].position));

    check(most < 0.01f);
};

auto tBirdSmooth = test("Canal/theBirdFliesWithoutAJump") = []
{
    constexpr auto rate = 240;
    auto last = GardenBird::frameAt(0.f);
    auto fastest = 0.f;
    auto quickestTurn = 0.f;
    auto quickestChange = 0.f;
    auto lastWay = Vec3 {};

    for (auto step = 1; step <= (int) GardenBird::flight * rate; ++step)
    {
        auto frame = GardenBird::frameAt((float) step / (float) rate);
        check(nearlyEqual(frame, frame.orthonormalized()));

        auto shoulders = frame.pointAlong(0.f, 0.68f, 0.f);
        auto way = (shoulders - last.pointAlong(0.f, 0.68f, 0.f)) * (float) rate;
        auto turn = std::max(distance(frame.up, last.up),
                             distance(frame.forward, last.forward))
                    * (float) rate;
        fastest = std::max(fastest, length(way));
        quickestTurn = std::max(quickestTurn, turn);
        quickestChange = std::max(quickestChange, distance(way, lastWay));
        last = frame;
        lastWay = way;
    }

    std::cout << "Bird: " << fastest << " m/s, turns " << quickestTurn
              << " rad/s, speed changes by " << quickestChange << " m/s a step\n";
    check(fastest < 9.f);
    check(quickestTurn < 5.f);
    check(quickestChange < 0.12f);
};

auto tBirdClear = test("Canal/theBirdPassesThroughNoWall") = []
{
    // Every corner of it, from one moment to the next.
    auto solid = canalLayout().stone;
    solid.append(canalLayout().wheel, canalLayout().wheelFrame);
    solid.append(canalLayout().water);

    constexpr auto between = 0.1f;
    constexpr auto outside = 10.f;
    auto cornersAt = [](float seconds)
    {
        auto frame = GardenBird::frameAt(seconds);
        auto mesh = GardenBird::meshAt(seconds);
        auto corners = Vector<Vec3> {};

        // Off its flat underside, which starts on the wall's own plane.
        for (auto index = 0; index < 24; ++index)
            corners.add(frame.pointToWorld(mesh.vertices[index].position));

        return corners;
    };

    // Through the pier between two arches, and through the arch beside it.
    check(isBlocked(solid, {3.7f, 0.5f, -6.f}, {3.7f, 0.5f, -4.f}));
    check(!isBlocked(solid, {4.9f, 0.5f, -6.f}, {4.9f, 0.5f, -4.f}));

    auto last = cornersAt(0.f);
    auto blocked = 0;

    for (auto seconds = between; seconds < GardenBird::flight - 0.5f;
         seconds += seconds < outside ? between : 0.5f)
    {
        auto now = cornersAt(seconds);

        for (auto index = 0; index < now.size(); index += 2)
        {
            auto opposite = now[(index + 12) % now.size()];

            if (isBlocked(solid, last[index], now[index])
                || isBlocked(solid, now[index], opposite))
            {
                ++blocked;
                std::cout << "blocked at " << seconds << " s by " << now[index].x
                          << " " << now[index].y << " " << now[index].z << "\n";
                break;
            }
        }

        last = std::move(now);
    }

    check(blocked == 0);
};

auto tBirdGone = test("Canal/theBirdIsGoneAfterwardsAndItsArchStaysEmpty") = []
{
    auto shown = [](const Place& place)
    {
        auto count = 0;

        for (const auto& instance: place.instances(1.f))
            count += distance(instance.transform.position,
                              canalLayout().birdFrame.position)
                             < 1.e-3f
                         ? 1
                         : 0;

        return count;
    };

    auto place = makePlayableCanal(true);
    check(shown(*place) == 1);
    visit(*place, canalGardenTour(), 60);

    for (auto step = 0; step < 30 * 60; ++step)
    {
        place->step({}, 1.f / 60.f);
        place->bendMeshes(0.5f);
    }

    check(place->gardenBird().isGone());
    check(shown(*place) == 0);
    check(place->bendMeshes(1.f).size() < 6);

    auto left = GardenBird {};
    left.setGone();
    left.step(inTheRoom, 0.1f);
    check(left.isGone() && !left.isMoving() && left.mesh().isEmpty());
};
