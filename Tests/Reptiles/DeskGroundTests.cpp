#include <Desk/DeskLayout.h>
#include <Reptiles/DeskGround.h>
#include <Reptiles/ReptileCircuit.h>
#include <Traversal/Turn.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>

using namespace nano;
using namespace MissingFigure;

namespace GroundChecks
{
constexpr auto speed = 1.6f;

// The sharpest bend of the ground, a little under the smallest radius in it.
constexpr auto sharpest = 0.24f;

// Nothing on the desk may reach further than this through the ground.
constexpr auto touching = 0.03f;

// Into the solid the lizards know and the things they do not climb; the desk's own
// slab, first among the obstacles, is part of the former.
float clearanceAt(const Vec3& point)
{
    auto result = deskSurface().reach(point).distance;
    const auto& obstacles = deskGround().obstacles;

    // The bottle, glass, pot, matchbook and small book.
    for (auto index = 6; index < 11; ++index)
        result = std::min(result, obstacles[index].distanceTo(point));

    return result;
}

bool isInHole(const SurfacePatch& patch, const Vec2& place)
{
    for (auto blocker = 0; blocker < patch.blockerCount(); ++blocker)
    {
        auto inside = patch.insideBlocker(blocker, place, {1.f, 0.f});

        if (inside.start < 0.f && inside.end > 0.f)
            return true;
    }

    return false;
}

struct Watched
{
    explicit Watched(float rate)
        : seconds(1.f / rate)
        , walker(deskGround().network)
    {
        walker.place(deskGround().start);
        last = walker.frame();
    }

    Travel step(const Vec3& wish)
    {
        auto travel = walker.advance(wish, speed, seconds);
        auto now = walker.frame();
        auto moved = distance(now.position, last.position);
        auto turned = distance(now.up, last.up);
        auto reach = speed * seconds;

        isContinuous = isContinuous && moved <= reach * 1.01f + 1.e-3f
                       && turned <= reach / sharpest + 1.e-3f;
        lowest = std::min(lowest, clearanceAt(now.position));
        last = now;
        return travel;
    }

    // Straight for the stop, over the join if it is on the next patch.
    bool reach(const RouteStop& stop)
    {
        const auto& network = deskGround().network;
        auto target = SurfacePoint {network.find(stop.patch), stop.position};

        for (auto count = 0; count < (int) (20.f / seconds); ++count)
        {
            const auto& here = walker.surfacePoint();
            auto way = target.position - here.position;
            auto left = length(way);

            if (here.patch != target.patch)
            {
                auto crossing = network.cross(here, target);

                if (!crossing)
                    return false;

                auto back = Vec2 {crossing->turned.x, -crossing->turned.y};
                way = crossing->leaving.position - here.position;
                left = crossing->distance;

                if (length(way) < 0.1f)
                    way += turnedBy(target.position - crossing->entering.position,
                                    back);
            }

            if (left <= speed * seconds)
                return true;

            auto axes = network.axesAt(here);
            auto heading = normalize(way);
            step(axes.right() * heading.x + axes.forward * heading.y);
        }

        return false;
    }

    float seconds;
    Walker walker;
    Frame last;
    bool isContinuous = true;
    float lowest = 1.e6f;
};

void walkRound(float rate, bool isBackward)
{
    auto stops = deskGround().round;

    if (isBackward)
        std::reverse(stops.begin() + 1, stops.end());

    stops.add(RouteStop {stops[0]});

    auto watched = Watched {rate};
    auto highest = 0.f;
    auto isRound = true;

    for (const auto& stop: stops)
    {
        if (!watched.reach(stop))
        {
            std::printf("did not reach %s from %s\n",
                        stop.patch.c_str(),
                        watched.walker.patchId().c_str());
            isRound = false;
            break;
        }

        highest = std::max(highest, watched.last.position.y);
    }

    check(isRound);
    check(watched.isContinuous);
    check(watched.lowest > -touching);
    check(highest > 3.3f);
}
} // namespace GroundChecks

using namespace GroundChecks;

auto tGroundRoute = test("DeskGround/roundIsOneClosedWay") = []
{
    const auto& ground = deskGround();
    auto route = Route {ground.network, ground.round, RouteKind::Loop};

    check(route.isValid());
    check(route.length() > 25.f && route.length() < 40.f);
};

auto tGroundPrint = test("DeskGround/roundIsTheLizardsOwn") = []
{
    const auto& ground = deskGround();
    auto walker = Walker {ground.network};
    check(walker.place(ground.start));

    const auto& circuit = deskCircuit();
    auto here = circuit.bodyAt(circuit.nearestDistance(walker.frame().position));
    check(dot(here.forward, walker.frame().forward) > 0.8f);

    // Half a lizard. Most is at the vessel's waist, which the ground goes straight
    // past and the print's animals press into.
    constexpr auto allowed = 1.1f;
    auto furthest = 0.f;

    for (const auto& stop: ground.round)
    {
        auto point = SurfacePoint {ground.network.find(stop.patch), stop.position};
        auto place = ground.network.axesAt(point).position;
        auto nearest = circuit.bodyAt(circuit.nearestDistance(place)).position;
        furthest = std::max(furthest, distance(place, nearest));
    }

    check(furthest < allowed);
};

auto tGroundOn30 = test("DeskGround/wholeRoundAt30") = []
{ walkRound(30.f, false); };
auto tGroundOn144 = test("DeskGround/wholeRoundAt144") = []
{ walkRound(144.f, false); };
auto tGroundBack30 = test("DeskGround/wholeRoundBackAt30") = []
{ walkRound(30.f, true); };
auto tGroundBack144 = test("DeskGround/wholeRoundBackAt144") = []
{ walkRound(144.f, true); };

auto tGroundOutside = test("DeskGround/nothingComesThroughIt") = []
{
    constexpr auto spacing = 0.07f;
    auto isClear = true;

    for (const auto& patch: deskGround().network.patches())
    {
        auto smallest = patch.edges[0].from;
        auto largest = smallest;
        auto lowest = 1.e6f;
        auto lowestAt = Vec3 {};

        for (auto edge = 0; edge < patch.edgeCount(-1); ++edge)
        {
            smallest = min(smallest, patch.edges[edge].from);
            largest = max(largest, patch.edges[edge].from);
        }

        for (auto x = smallest.x; x <= largest.x; x += spacing)
            for (auto y = smallest.y; y <= largest.y; y += spacing)
            {
                if (!patch.isInside({x, y}, 0.f) || isInHole(patch, {x, y}))
                    continue;

                auto point = patch.axesAt({x, y}).position;
                auto clearance = clearanceAt(point);

                if (clearance < lowest)
                {
                    lowest = clearance;
                    lowestAt = point;
                }
            }

        if (lowest < -touching)
        {
            std::printf("%s is %.3f deep at %.2f %.2f %.2f\n",
                        patch.id.c_str(),
                        -lowest,
                        lowestAt.x,
                        lowestAt.y,
                        lowestAt.z);
            isClear = false;
        }
    }

    check(isClear);
};

auto tGroundWander = test("DeskGround/wandersWithoutFallingOrPassingThrough") = []
{
    for (auto rate: {30.f, 144.f})
    {
        auto random = std::mt19937 {7};
        auto angles = std::uniform_real_distribution<float> {0.f, twoPi};
        auto watched = Watched {rate};
        auto smallest = Vec3 {};
        auto largest = Vec3 {};
        auto deskSteps = 0;

        for (auto leg = 0; leg < 400; ++leg)
        {
            auto angle = angles(random);
            auto ahead = Vec2 {std::cos(angle), std::sin(angle)};

            for (auto count = 0; count < (int) (4.f * rate); ++count)
            {
                auto axes =
                    deskGround().network.axesAt(watched.walker.surfacePoint());
                auto travel =
                    watched.step(axes.right() * ahead.x + axes.forward * ahead.y);
                ahead = turnedBy(ahead, travel.turned);
                deskSteps += watched.walker.patchId() == "desk" ? 1 : 0;
                smallest = min(smallest, watched.last.position);
                largest = max(largest, watched.last.position);
            }
        }

        check(watched.isContinuous);
        check(watched.lowest > -touching);
        check(deskSteps > 0);

        // It gets about, and stays on the table.
        check(smallest.x > -15.f && largest.x < 15.f);
        check(smallest.z > -13.f && largest.z < 11.f);
        check(largest.x - smallest.x > 15.f && largest.z - smallest.z > 12.f);
        check(smallest.y > -1.e-3f);
    }
};

auto tGroundEdge = test("DeskGround/stopsAtTheTablesEdge") = []
{
    struct Edge
    {
        Vec3 from;
        Vec3 towards;
        float at = 0.f;
    };

    const auto edges =
        Array<Edge, 4> {Edge {{10.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, 15.f},
                        Edge {{-10.f, 0.f, 0.f}, {-1.f, 0.f, 0.f}, 15.f},
                        Edge {{9.f, 0.f, 5.f}, {0.f, 0.f, 1.f}, 11.f},
                        Edge {{9.f, 0.f, -8.f}, {0.f, 0.f, -1.f}, 13.f}};

    for (auto rate: {30.f, 144.f})
        for (const auto& edge: edges)
        {
            auto watched = Watched {rate};
            check(watched.walker.placeNear(
                Frame::fromUpAndForward(edge.from, {0.f, 1.f, 0.f}, edge.towards)));
            watched.last = watched.walker.frame();

            for (auto count = 0; count < (int) (8.f * rate); ++count)
                watched.step(edge.towards);

            auto stopped = watched.last.position;
            auto along = dot(stopped, edge.towards);
            check(along < edge.at && along > edge.at - 1.f);

            check(watched.step(edge.towards).touchedWall);
            check(distance(watched.last.position, stopped) < 1.e-3f);
            check(watched.isContinuous);
        }
};

auto tGroundPage = test("DeskGround/pageIsWalkedOntoFromTheTable") = []
{
    for (auto rate: {30.f, 144.f})
    {
        auto watched = Watched {rate};
        auto down = Vec3 {-0.61f, 0.f, 0.79f};
        check(watched.walker.placeNear(
            Frame::fromUpAndForward({0.f, 0.18f, 5.f}, {0.f, 1.f, 0.f}, down)));
        watched.last = watched.walker.frame();
        check(watched.walker.patchId() == "page");

        for (auto count = 0; count < (int) (2.5f * rate); ++count)
            watched.step(down);

        check(watched.walker.patchId() == "desk");

        for (auto count = 0; count < (int) (2.5f * rate); ++count)
            watched.step(-down);

        check(watched.walker.patchId() == "page");
        check(watched.isContinuous);
    }
};
