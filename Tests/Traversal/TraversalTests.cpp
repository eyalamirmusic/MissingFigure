#include <Traversal/FollowFrame.h>
#include <Traversal/Route.h>
#include <Traversal/Turn.h>
#include <Traversal/Walker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace TraversalTests
{
const auto north = Vec3 {0.f, 0.f, -1.f};
const auto south = Vec3 {0.f, 0.f, 1.f};
const auto east = Vec3 {1.f, 0.f, 0.f};
const auto worldUp = Vec3 {0.f, 1.f, 0.f};

FloorPatch
    floorPatch(const std::string& id, const Frame& centre, float width, float depth)
{
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame = centre;
    floor.corners = FloorPatch::rectangle(width, depth);
    return floor;
}

StairPatch stairPatch()
{
    auto stair = StairPatch {};
    stair.id = "stair";
    stair.foot.position = {1.f, 0.f, -3.f};
    stair.stair.width = 1.2f;
    stair.stair.stepCount = 10;
    return stair;
}

// A 6 x 6 floor about the origin. North of it a stair climbs to a landing; east of
// it a cove bends up into a wall whose up is west.
SurfaceNetwork house()
{
    auto network = SurfaceNetwork {};
    network.add(floorPatch("floor", {}, 6.f, 6.f));

    auto stair = stairPatch();
    network.add(stair);

    auto top = stair.foot.pointAlong(
        0.f, stair.stair.totalRise(), stair.stair.totalRun() + 1.f);
    network.add(floorPatch("landing", Frame::at(top), 4.f, 2.f));

    auto cove = CurvedPatch {};
    cove.id = "cove";
    cove.start = {{3.f, 0.f, 0.f}, worldUp, east};
    cove.width = 6.f;
    network.add(cove);

    network.add(
        floorPatch("wall", {{4.f, 3.f, 0.f}, {-1.f, 0.f, 0.f}, worldUp}, 6.f, 4.f));

    network.joinMatchingEdges();
    return network;
}

Walker walkerAt(const SurfaceNetwork& network,
                const std::string& patch,
                const Vec2& position)
{
    auto walker = Walker {network};
    check(walker.place({patch, position}));
    return walker;
}

bool isNear(const Vec3& a, const Vec3& b, float allowed = 1.e-3f)
{
    return distance(a, b) <= allowed;
}

bool isOrthonormal(const Frame& frame)
{
    return std::abs(length(frame.up) - 1.f) < 1.e-5f
           && std::abs(length(frame.forward) - 1.f) < 1.e-5f
           && std::abs(dot(frame.up, frame.forward)) < 1.e-5f;
}

// Holds a stick direction, read against a camera that follows.
struct Player
{
    explicit Player(const Walker& walkerToUse)
        : walker(walkerToUse)
    {
        camera.reset(Frame::fromUpAndForward(
            walker.frame().position, walker.frame().up, north));
    }

    Travel hold(const Vec2& stick, float speed, float seconds)
    {
        const auto& view = camera.steady();
        auto wish = wishDirection(stick, view, view.up);
        auto travel = walker.advance(wish, speed, seconds);
        camera.follow(travel, walker.frame(), seconds);
        return travel;
    }

    Walker walker;
    FollowFrame camera;
};
} // namespace TraversalTests

using namespace TraversalTests;

auto tTravFlat = test("Traversal/flatWalkingCoversSpeedTimesTime") = []
{
    auto network = house();
    auto walker = walkerAt(network, "floor", {0.f, 0.f});
    auto travel = walker.advance(normalize(north + east), 1.5f, 1.f);

    check(std::abs(travel.distance - 1.5f) < 1.e-5f);
    check(!travel.touchedWall);
    check(isNear(walker.frame().position, normalize(north + east) * 1.5f));
    check(isNear(walker.frame().forward, normalize(north + east)));

    walker.advance(north * 0.5f, 1.f, 1.f);
    check(isNear(walker.frame().position,
                 normalize(north + east) * 1.5f + north * 0.5f));
};

auto tTravSlide = test("Traversal/wallsAreSlidAlongAndCornersStop") = []
{
    auto network = house();
    auto walker = walkerAt(network, "floor", {-2.f, 0.f});
    auto wish = normalize(Vec3 {-1.f, 0.f, 1.f});
    auto travel = walker.advance(wish, 1.f, 2.f);

    check(travel.touchedWall);
    check(isNear(walker.frame().position, {-3.f, 0.f, std::sqrt(2.f)}));

    walker.advance(wish, 1.f, 50.f);
    check(isNear(walker.frame().position, {-3.f, 0.f, 3.f}));

    travel = walker.advance(wish, 1.f, 1.f);
    check(travel.distance < 1.e-3f);

    walker.advance(-wish, 1.f, 1.f);
    check(isNear(walker.frame().position, Vec3 {-3.f, 0.f, 3.f} - wish));
};

auto tTravDoor = test("Traversal/slidingAlongAWallFindsTheOpening") = []
{
    auto network = house();
    auto walker = walkerAt(network, "floor", {-1.f, 2.5f});

    // Along the north wall, then into the stair's foot, 0.4 to 1.6.
    walker.advance(normalize(north * 2.f + east), 1.f, 5.f);
    check(walker.patchId() == "stair");
};

auto tTravBlock = test("Traversal/blockersAreRoundedAndNeverTunnelled") = []
{
    auto network = SurfaceNetwork {};
    auto floor = floorPatch("floor", {}, 10.f, 10.f);
    floor.blockers.add(Blocker::box({0.f, 0.f}, {2.f, 0.02f}));
    floor.blockers.add({{{2.f, 2.f}, {3.f, 3.f}, {2.f, 4.f}, {1.f, 3.f}}});
    network.add(floor);

    auto walker = walkerAt(network, "floor", {0.f, -4.f});
    walker.advance(north, 1000.f, 1.f);
    check(std::abs(walker.surfacePoint().position.y + 0.01f) < 1.e-3f);

    // Slides off the end and goes on at the full speed.
    walker = walkerAt(network, "floor", {-1.f, -1.01f});
    auto wish = normalize(north + east);
    auto travel = walker.advance(wish, 1.f, 5.f);
    auto expected = Vec2 {1.f, -0.01f};
    expected += normalize(Vec2 {1.f, 1.f}) * (5.f - 2.f * std::sqrt(2.f));

    check(travel.touchedWall);
    check(distance(walker.surfacePoint().position, expected) < 1.e-2f);

    // From every side of the diamond, small and large steps stay out of it.
    for (auto i = 0; i < 64; ++i)
    {
        auto turn = turnOf(twoPi * (float) i / 64.f);
        auto start = Vec2 {2.f, 3.f} + turn * 1.6f;

        for (auto stepCount: {1, 97})
        {
            walker = walkerAt(network, "floor", start);

            for (auto step = 0; step < stepCount; ++step)
                walker.advance({-turn.x, 0.f, turn.y}, 3.f, 1.f / (float) stepCount);

            auto offset = walker.surfacePoint().position - Vec2 {2.f, 3.f};
            check(std::abs(offset.x) + std::abs(offset.y) > 0.999f);
        }
    }
};

auto tTravStair = test("Traversal/stairsAreClimbedAndDescended") = []
{
    auto network = house();
    auto walker = walkerAt(network, "floor", {1.f, 2.f});
    auto slope = stairPatch().slopeLength();

    walker.advance(north, 1.f, 1.f + slope * 0.5f);
    check(walker.patchId() == "stair");
    check(isNear(walker.frame().position, {1.f, 0.9f, -4.5f}));
    check(isNear(walker.frame().up, worldUp));
    check(isNear(walker.frame().forward, north));

    walker.advance(north, 1.f, 0.5f + slope * 0.5f);
    check(walker.patchId() == "landing");
    check(isNear(walker.frame().position, {1.f, 1.8f, -6.5f}));

    walker.advance(south, 1.f, 1.5f + slope);
    check(walker.patchId() == "floor");
    check(isNear(walker.frame().position, {1.f, 0.f, -2.f}));
};

auto tTravTread = test("Traversal/feetLandOnTreadTops") = []
{
    auto network = house();
    auto stair = network.find("stair");
    const auto& flight = stairPatch().stair;

    for (auto step = 0; step < flight.stepCount; ++step)
    {
        auto along = ((float) step + 0.5f) / (float) flight.stepCount;
        auto tread = network.treadPointAt(
            {stair, {0.2f, along * stairPatch().slopeLength()}});

        check(isNear(tread,
                     {1.2f,
                      flight.rise * (float) (step + 1),
                      -3.f - flight.run * ((float) step + 0.5f)},
                     1.e-5f));
    }

    // A foot ahead of someone still on the floor.
    auto walker = walkerAt(network, "floor", {1.f, 2.9f});
    auto foot = walker.footFrame(0.1f, 0.3f);
    check(std::abs(foot.position.y - flight.rise) < 1.e-5f);
    check(isNear(foot.up, worldUp));
};

auto tTravRisers = test("Traversal/oneStairServesTwoGravities") = []
{
    auto stair = stairPatch();
    auto other = stair.throughRisers("other");

    check(isNear(other.foot.up, south));
    check(nearlyEqual(other.throughRisers("stair").foot, stair.foot, 1.e-5f));

    auto network = SurfaceNetwork {};
    auto a = network.add(stair);
    auto b = network.add(other);
    auto length = stair.slopeLength();

    for (auto i = 0; i <= 10; ++i)
    {
        auto along = length * (float) i / 10.f;
        check(isNear(network.axesAt({a, {0.3f, along}}).position,
                     network.axesAt({b, {-0.3f, length - along}}).position));
    }

    // The other's first tread is this one's top riser.
    auto tread = network.treadPointAt({b, {0.f, 0.01f}});
    check(std::abs(tread.z - (-3.f - 9.f * 0.3f)) < 1.e-4f);

    // Same place, told apart by up; the two do not join by themselves.
    check(network.joinMatchingEdges() == 0);
    check(network.closestTo(other.foot, 0.1f)->patch == b);
};

auto tTravCove = test("Traversal/coveTurnsGravityAndBringsItBack") = []
{
    auto network = house();
    auto player = Player {walkerAt(network, "floor", {2.f, 0.f})};
    player.camera.turn(-halfPi);

    auto start = player.walker.frame();
    auto view = player.camera.steady();
    auto metres = 2.f + halfPi;

    for (auto i = 0; i < 200; ++i)
        player.hold({0.f, 1.f}, metres, 1.f / 200.f);

    check(player.walker.patchId() == "wall");
    check(isNear(player.walker.frame().up, {-1.f, 0.f, 0.f}));
    check(isNear(player.walker.frame().forward, worldUp));
    check(isNear(player.walker.frame().position, {4.f, 2.f, 0.f}));
    check(isNear(player.camera.steady().forward, worldUp));

    for (auto i = 0; i < 200; ++i)
        player.hold({0.f, -1.f}, metres, 1.f / 200.f);

    check(player.walker.patchId() == "floor");
    check(isNear(player.walker.frame().position, start.position));
    check(isNear(player.walker.frame().up, worldUp));
    check(nearlyEqual(player.camera.steady(), view, 1.e-3f));
};

auto tTravRolled = test("Traversal/rolledEdgeLeadsDownOverTheSide") = []
{
    auto network = SurfaceNetwork {};
    network.add(floorPatch("floor", {}, 2.f, 2.f));

    auto edge = CurvedPatch {};
    edge.id = "edge";
    edge.start.position = {0.f, 0.f, -1.f};
    edge.radius = 0.5f;
    edge.angle = -halfPi;
    network.add(edge);

    check(network.joinMatchingEdges() == 1);

    auto walker = walkerAt(network, "floor", {0.f, 0.f});
    walker.advance(north, 1.f, 1.f + edge.arcLength());
    check(isNear(walker.frame().position, {0.f, -0.5f, -1.5f}));
    check(isNear(walker.frame().up, north));
    check(isNear(walker.frame().forward, -worldUp));
};

auto tTravRate = test("Traversal/frameRateDoesNotMatter") = []
{
    auto network = house();

    // Up the cove on a slant, and up the stair after sliding to it.
    auto end = [&](const Vec2& from, const Vec2& stick, int rate)
    {
        auto player = Player {walkerAt(network, "floor", from)};

        for (auto i = 0; i < rate * 3; ++i)
            player.hold(stick, 1.4f, 1.f / (float) rate);

        return player.walker.frame();
    };

    for (const auto& from: {Vec2 {1.f, -2.f}, Vec2 {-0.5f, 2.f}})
    {
        for (const auto& stick: {normalize(Vec2 {2.f, 1.f}), Vec2 {0.6f, 0.8f}})
        {
            auto at30 = end(from, stick, 30);
            check(nearlyEqual(end(from, stick, 60), at30, 2.e-3f));
            check(nearlyEqual(end(from, stick, 144), at30, 2.e-3f));
        }
    }
};

auto tTravHuge = test("Traversal/oneHugeStepEqualsManySmall") = []
{
    auto network = house();

    for (auto i = 0; i < 48; ++i)
    {
        auto turn = turnOf(twoPi * ((float) i + 0.3f) / 48.f);
        auto once = Player {walkerAt(network, "floor", {0.5f, 1.f})};
        auto often = Player {walkerAt(network, "floor", {0.5f, 1.f})};

        once.hold(turn, 7.f, 1.f);

        for (auto step = 0; step < 1000; ++step)
            often.hold(turn, 7.f, 0.001f);

        check(once.walker.patchId() == often.walker.patchId());
        check(nearlyEqual(once.walker.frame(), often.walker.frame(), 5.e-3f));
        check(nearlyEqual(once.camera.steady(), often.camera.steady(), 5.e-3f));
    }
};

auto tTravReverse = test("Traversal/reversingRetracesFromAnywhere") = []
{
    auto network = house();

    for (const auto& stick: {Vec2 {0.f, 1.f}, normalize(Vec2 {3.f, 1.f})})
    {
        for (auto steps = 1; steps <= 90; steps += 3)
        {
            auto player = Player {walkerAt(network, "floor", {1.f, 0.f})};
            auto start = player.walker.frame();
            auto touched = false;

            for (auto i = 0; i < steps; ++i)
                touched |= player.hold(stick, 5.f, 1.f / 90.f).touchedWall;

            check(!touched);

            for (auto i = 0; i < steps; ++i)
                player.hold(-stick, 5.f, 1.f / 90.f);

            check(isNear(player.walker.frame().position, start.position));
            check(isNear(player.walker.frame().up, start.up));
        }
    }
};

auto tTravHeading = test("Traversal/headingIsContinuousOverJoins") = []
{
    auto network = house();

    for (const auto& stick: {normalize(Vec2 {3.f, 1.f}), Vec2 {0.f, 1.f}})
    {
        auto player = Player {walkerAt(network, "floor", {1.f, 0.f})};
        player.walker.turnSpeed = 0.f;
        player.hold(stick, 2.f, 0.005f);
        auto before = player.walker.frame();

        for (auto i = 0; i < 500; ++i)
        {
            player.hold(stick, 2.f, 0.005f);
            auto now = player.walker.frame();

            // A centimetre of a metre's radius turns 0.01 radians.
            check(distance(now.forward, before.forward) < 0.0105f);
            check(distance(now.up, before.up) < 0.0105f);
            check(distance(now.position, before.position) < 0.0101f);
            before = now;
        }
    }
};

auto tTravLong = test("Traversal/framesStayOrthonormalAfterManySteps") = []
{
    auto network = house();
    auto player = Player {walkerAt(network, "floor", {0.f, 0.f})};
    auto patchesSeen = Vector<std::string> {};
    auto good = true;
    auto walked = 0.f;

    for (auto i = 0; i < 100000; ++i)
    {
        player.camera.turn(0.003f + 0.03f * std::sin((float) i * 0.0037f));
        walked += player.hold({0.3f, 1.f}, 3.f, 1.f / 120.f).distance;
        good = good && isOrthonormal(player.walker.frame())
               && isOrthonormal(player.camera.steady())
               && isOrthonormal(player.camera.eased())
               && network.patch(player.walker.surfacePoint().patch)
                      .isInside(player.walker.surfacePoint().position, 1.e-3f);
        patchesSeen.addIfNotThere(player.walker.patchId());
    }

    check(good);
    check(walked > 1000.f);
    check(patchesSeen.size() == 5);
};

auto tTravMapped = test("Traversal/mappedJoinCarriesAndInverts") = []
{
    auto network = SurfaceNetwork {};
    network.add(floorPatch("here", {}, 4.f, 4.f));

    // Far off and on its side: up is east, and its forward is down.
    auto there = Frame {{50.f, 20.f, 0.f}, east, -worldUp};
    network.add(floorPatch("there", there, 4.f, 4.f));

    // As if it lay just north of the first.
    auto mapping = there * Frame::at({0.f, 0.f, -4.f}).inverse();

    check(network.joinMatchingEdges() == 0);
    check(!network.join({"here", EndEdge}, {"there", StartEdge}));
    check(network.join({"here", EndEdge}, {"there", StartEdge}, mapping));
    check(!network.join({"here", EndEdge}, {"there", StartEdge}, mapping));

    auto player = Player {walkerAt(network, "here", {0.5f, 1.f})};
    auto start = player.walker.frame();
    auto travel = player.hold({0.f, 1.f}, 2.f, 1.f);

    check(player.walker.patchId() == "there");
    check(nearlyEqual(
        player.walker.frame(), mapping * start.movedTo({0.5f, 0.f, -3.f}), 1.e-3f));
    check(nearlyEqual(travel.mapped, mapping, 1.e-4f));

    // The picture goes along with the world: nothing is left to ease.
    check(std::abs(player.camera.rollLeft()) < 1.e-3f);

    travel = player.hold({0.f, -1.f}, 2.f, 1.f);
    check(player.walker.patchId() == "here");
    check(isNear(player.walker.frame().position, start.position));
    check(nearlyEqual(travel.mapped, mapping.inverse(), 1.e-4f));
};

auto tTravClosed = test("Traversal/blockersCloseOrOpenJoins") = []
{
    auto network = SurfaceNetwork {};
    network.add(floorPatch("south", {}, 4.f, 4.f));

    // Across the west half of the shared edge.
    auto north4 = floorPatch("north", Frame::at({0.f, 0.f, -4.f}), 4.f, 4.f);
    north4.blockers.add(Blocker::box({-1.f, -2.f}, {2.f, 1.f}));

    // A sunken floor's outline, with a stage's edge on it.
    north4.blockers.add(Blocker::box({1.f, 1.f}, {1.f, 1.f}));
    network.add(north4);
    network.add(floorPatch("inset", Frame::at({1.f, 0.f, -5.f}), 1.f, 1.f));
    network.joinMatchingEdges();

    auto walker = walkerAt(network, "south", {-1.f, 0.f});
    walker.advance(north, 1.f, 5.f);
    check(isNear(walker.frame().position, {-1.f, 0.f, -2.f}));

    walker = walkerAt(network, "south", {1.f, 0.f});
    walker.advance(north, 1.f, 5.f);
    check(walker.patchId() == "inset");
    check(isNear(walker.frame().position, {1.f, 0.f, -5.f}));

    walker.advance(north, 1.f, 0.8f);
    check(walker.patchId() == "north");
    check(isNear(walker.frame().position, {1.f, 0.f, -5.8f}));
};

auto tTravWish = test("Traversal/wishDoesNotFlipLookingAlongUp") = []
{
    // Pitching down past the pole.
    for (auto degrees = 0; degrees <= 100; ++degrees)
    {
        auto view = Frame {}.turnedAbout(east, radians(-(float) degrees));
        check(isNear(wishDirection({0.f, 1.f}, view, worldUp), north));
        check(isNear(wishDirection({1.f, 0.f}, view, worldUp), east));
    }

    check(length(wishDirection({1.f, 1.f}, {}, worldUp)) < 1.0001f);
    check(std::abs(length(wishDirection({0.f, 0.3f}, {}, worldUp)) - 0.3f) < 1.e-5f);
};

auto tTravRoll = test("Traversal/rollIsEasedApartFromTheCarry") = []
{
    auto network = house();

    // Facing north and stepping sideways up the cove: all of the turn is roll.
    auto quick = Player {walkerAt(network, "floor", {2.9f, 0.f})};
    auto gentle = quick;
    gentle.camera.reducedRoll = true;

    auto mostTurned = 0.f;
    auto before = gentle.camera.eased();

    for (auto i = 0; i < 120; ++i)
    {
        quick.hold({1.f, 0.f}, 2.f, 1.f / 120.f);
        gentle.hold({1.f, 0.f}, 2.f, 1.f / 120.f);
        auto now = gentle.camera.eased();
        mostTurned = std::max(mostTurned, distance(now.up, before.up));
        before = now;
    }

    check(quick.walker.patchId() == "wall");
    check(isNear(quick.camera.steady().up, {-1.f, 0.f, 0.f}));
    check(isNear(quick.camera.steady().forward, north));
    check(std::abs(gentle.camera.rollLeft()) > std::abs(quick.camera.rollLeft()));

    // The horizon leans no further than the walker's, and lags it.
    check(dot(gentle.camera.eased().up, worldUp) > 0.f);
    check(mostTurned <= FollowFrame::reducedRollSpeed / 120.f + 1.e-4f);

    for (auto i = 0; i < 2000; ++i)
        gentle.hold({}, 0.f, 1.f / 120.f);

    check(nearlyEqual(gentle.camera.eased(), gentle.camera.steady(), 1.e-3f));

    // Walking straight at it is all pitch, and carried at once.
    auto ahead = Player {walkerAt(network, "floor", {2.9f, 0.f})};
    ahead.camera.turn(-halfPi);
    ahead.hold({0.f, 1.f}, 2.f, 0.5f);
    check(std::abs(ahead.camera.rollLeft()) < 1.e-3f);
};

auto tTravRoute = test("Traversal/routesLoopAndComeBack") = []
{
    auto network = house();

    auto loop = Route {network,
                       {{"floor", {-2.f, -2.f}},
                        {"floor", {2.f, -2.f}},
                        {"floor", {2.f, 2.f}},
                        {"floor", {-2.f, 2.f}}},
                       RouteKind::Loop};

    check(loop.isValid());
    check(std::abs(loop.length() - 16.f) < 1.e-4f);
    check(isNear(loop.frameAt(6.0).position, {2.f, 0.f, 0.f}));
    check(isNear(loop.frameAt(6.0).forward, north));
    check(nearlyEqual(loop.frameAt(6.0), loop.frameAt(6.0 + 16.0 * 1000.0), 1.e-3f));
    check(nearlyEqual(loop.frameAt(-10.0), loop.frameAt(6.0), 1.e-3f));

    auto climb = Route {
        network,
        {{"floor", {0.f, 0.f}}, {"stair", {0.f, 1.f}}, {"landing", {0.f, 0.f}}},
        RouteKind::ThereAndBack};

    check(climb.isValid());
    check(isNear(climb.frameAt(climb.length() * 0.5).position, {1.f, 1.8f, -7.f}));
    check(isNear(climb.frameAtTime(3.0, 1.2f).position,
                 climb.frameAtTime(-3.0, 1.2f).position));

    for (const auto* route: {&loop, &climb})
    {
        for (auto metres = 0.0; metres < 20.0; metres += 0.01)
        {
            auto now = route->frameAt(metres);
            auto next = route->frameAt(metres + 0.01);
            check(isOrthonormal(now));
            check(distance(now.position, next.position) < 0.0105f);
            check(distance(now.forward, next.forward) < 0.08f);
        }
    }

    // The stair is not joined to the wall, and there is no attic.
    check(!Route(network, {{"stair", {}}, {"wall", {}}}, RouteKind::Loop).isValid());
    check(
        !Route(network, {{"stair", {}}, {"attic", {}}}, RouteKind::Loop).isValid());
};

auto tTravSave = test("Traversal/posesSurviveARebuiltNetwork") = []
{
    auto network = house();
    auto walker = walkerAt(network, "floor", {2.f, 0.3f});
    walker.advance(east, 1.f, 1.7f);
    check(walker.patchId() == "cove");

    auto rebuilt = SurfaceNetwork {};
    rebuilt.add(floorPatch("newcomer", Frame::at({90.f, 0.f, 0.f}), 1.f, 1.f));

    auto cove = CurvedPatch {};
    cove.id = "cove";
    cove.start = {{3.f, 0.f, 0.f}, worldUp, east};
    cove.width = 6.f;
    rebuilt.add(cove);

    auto restored = Walker {rebuilt};
    check(!restored.place({"gone", {}}));
    check(!restored.isPlaced());
    check(restored.place(walker.pose()));
    check(restored.pose() == walker.pose());
    check(nearlyEqual(restored.frame(), walker.frame(), 1.e-6f));
};

auto tTravSafe = test("Traversal/safePoseIsOffTheCurves") = []
{
    auto network = house();
    auto walker = walkerAt(network, "floor", {2.f, 0.f});

    for (auto i = 0; i < 170; ++i)
        walker.advance(
            walker.patchId() == "floor" ? east : walker.frame().forward, 1.f, 0.01f);

    check(walker.patchId() == "cove");
    check(walker.safePose().patch == "floor");
    check(walker.safePose().position.x > 2.98f);
    check(walker.returnToSafePose());
    check(isNear(walker.frame().up, worldUp));
};

auto tTravSlope = test("Traversal/aHillsideIsClimbedUpright") = []
{
    constexpr auto slope = radians(12.f);

    auto network = SurfaceNetwork {};
    network.add(floorPatch("foot", Frame::at({0.f, 0.f, 2.f}), 4.f, 4.f));

    auto hill = floorPatch("hill", Frame::at({}), 4.f, 0.f);
    hill.corners = {{-2.f, 0.f}, {2.f, 0.f}, {2.f, 5.f}, {-2.f, 5.f}};
    hill.slope = slope;
    network.add(hill);
    check(network.joinMatchingEdges() == 1);

    auto travel = network.walk({0, {0.5f, 0.f}}, {0.f, 1.f}, 6.f);
    auto axes = network.axesAt(travel.end);
    check(travel.end.patch == 1);
    check(isNear(axes.up, worldUp));
    check(isNear(axes.forward, north));
    check(isNear(axes.position,
                 {0.5f, 4.f * std::sin(slope), -4.f * std::cos(slope)}));

    auto back = network.closestTo(axes, 0.01f);
    check(back && back->patch == 1);
};

auto tTravNear = test("Traversal/nearestSurfaceAgreesWithUp") = []
{
    auto network = house();
    auto walker = Walker {network};

    check(walker.placeNear({{3.9f, 2.f, 1.f}, {-1.f, 0.f, 0.f}, worldUp}));
    check(walker.patchId() == "wall");
    check(isNear(walker.frame().position, {4.f, 2.f, 1.f}));
    check(isNear(walker.frame().forward, worldUp));
    check(!walker.placeNear({{3.9f, 2.f, 1.f}, worldUp, north}));

    auto cove = network.axesAt({network.find("cove"), {0.7f, 0.5f}});
    check(walker.placeNear(cove, 0.01f));
    check(isNear(walker.frame().position, cove.position));
};
