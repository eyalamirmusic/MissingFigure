#include <Flight/Flight.h>
#include <Traversal/Walker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <random>

using namespace nano;
using namespace MissingFigure;

namespace FlightTests
{
const auto worldUp = Vec3 {0.f, 1.f, 0.f};
const auto rates = Array<int, 2> {30, 144};

Frame facing(const Vec3& position, float degreesLeft)
{
    return Frame::at(position).turnedAbout(worldUp, radians(degreesLeft));
}

FloorPatch
    floorPatch(const std::string& id, const Vec3& centre, float width, float depth)
{
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame = Frame::at(centre);
    floor.corners = FloorPatch::rectangle(width, depth);
    return floor;
}

// Two fields either side of a river, one with a barn on it, a dike along the bank,
// a stair up to it and a bridge over the water.
SurfaceNetwork fields()
{
    auto network = SurfaceNetwork {};

    auto barnField = floorPatch("west", {-45.f, 0.f, 0.f}, 70.f, 120.f);
    barnField.blockers.add(Blocker::box({5.f, 10.f}, {14.f, 9.f}));
    network.add(barnField);
    network.add(floorPatch("east", {45.f, 0.f, 0.f}, 60.f, 120.f));
    network.add(floorPatch("dike", {13.f, 1.8f, 0.f}, 1.6f, 120.f));

    auto stair = StairPatch {};
    stair.id = "stair";
    stair.foot = Frame {{16.5f, 0.f, 20.f}, worldUp, {-1.f, 0.f, 0.f}};
    stair.stair.stepCount = 10;
    network.add(stair);

    auto bridge = floorPatch("bridge", {0.f, 3.f, -30.f}, 40.f, 3.f);
    bridge.transitional = true;
    network.add(bridge);

    network.joinMatchingEdges();
    return network;
}

SurfaceNetwork islandAt(const Vec3& centre)
{
    auto network = SurfaceNetwork {};
    network.add(floorPatch("island", centre, 3.f, 3.f));
    return network;
}

Airspace strip()
{
    auto airspace = Airspace {};
    airspace.from = {0.f, -80.f};
    airspace.to = {0.f, 80.f};
    airspace.radius = 70.f;
    return airspace;
}

bool isUnit(const Vec3& v)
{
    return std::abs(length(v) - 1.f) < 1.e-4f;
}

// Flies in whole steps and checks after each that nothing jumped.
struct Pilot
{
    Pilot(Flight& flightToUse, int rateToUse)
        : flight(flightToUse)
        , rate(rateToUse)
        , before(flight.frame())
        , bankBefore(flight.bank())
        , climbBefore(flight.climbRate())
        , speedBefore(flight.speed())
    {
    }

    void step(const FlightInput& input = {})
    {
        auto seconds = 1.f / (float) rate;
        flight.step(input, seconds);

        auto now = flight.frame();
        auto moved = distance(now.position, before.position);
        auto turned = distance(now.forward, before.forward);

        smooth = smooth && isUnit(now.up) && isUnit(now.forward);
        mostSpeed = std::max(mostSpeed, moved / seconds);
        mostTurn = std::max(mostTurn, turned / seconds);
        mostBankChange =
            std::max(mostBankChange, std::abs(flight.bank() - bankBefore) / seconds);
        mostClimbChange = std::max(
            mostClimbChange, std::abs(flight.climbRate() - climbBefore) / seconds);
        mostSpeedChange = std::max(mostSpeedChange,
                                   std::abs(flight.speed() - speedBefore) / seconds);
        fastestDescent =
            std::max(fastestDescent, (before.position.y - now.position.y) / seconds);

        before = now;
        bankBefore = flight.bank();
        climbBefore = flight.climbRate();
        speedBefore = flight.speed();
    }

    void run(float seconds, const FlightInput& input = {})
    {
        for (auto i = 0; i < (int) std::lround(seconds * (float) rate); ++i)
            step(input);
    }

    bool land(float longest)
    {
        for (auto i = 0; i < (int) (longest * (float) rate); ++i)
        {
            if (flight.phase() == FlightPhase::Landed)
                return true;

            step();
        }

        return flight.phase() == FlightPhase::Landed;
    }

    void checkSmooth() const
    {
        check(smooth);
        check(mostSpeed < 11.5f);
        check(mostTurn < 0.85f);
        check(mostBankChange < 1.5f);
        check(mostClimbChange < 5.5f);
        check(mostSpeedChange < 5.5f);
    }

    Flight& flight;
    int rate;
    Frame before;
    float bankBefore;
    float climbBefore;
    float speedBefore;

    bool smooth = true;
    float mostSpeed = 0.f;
    float mostTurn = 0.f;
    float mostBankChange = 0.f;
    float mostClimbChange = 0.f;
    float mostSpeedChange = 0.f;
    float fastestDescent = 0.f;
};

// Input that changes at moments both rates have a step on.
struct RandomHand
{
    explicit RandomHand(int seed)
        : random((unsigned) seed)
    {
    }

    float between(float low, float high)
    {
        return low + (high - low) * (float) (random() % 10001) / 10000.f;
    }

    FlightInput next()
    {
        // Often held right over, which is the hardest to keep inside.
        return {std::clamp(between(-2.f, 2.f), -1.f, 1.f),
                std::clamp(between(-2.f, 2.f), -1.f, 1.f)};
    }

    float seconds() { return (float) (1 + random() % 18) / 6.f; }

    std::mt19937 random;
};

// Standing where one could walk on from.
void checkLanded(const Flight& flight, const SurfaceNetwork& network)
{
    check(flight.phase() == FlightPhase::Landed);
    check(flight.landingSpot().has_value());

    auto frame = flight.frame();
    check(nearlyEqual(frame.up, worldUp, 1.e-4f));
    check(frame.position == *flight.landingSpot());
    check(flight.speed() < 1.e-3f);
    check(std::abs(flight.climbRate()) < 1.e-3f);

    auto walker = Walker {network};
    check(walker.placeNear(frame, 0.01f));
    check(!network.patch(walker.surfacePoint().patch).transitional);
    check(walker.patchId() != "stair");
    check(nearlyEqual(walker.frame(), frame, 0.002f));

    const auto& patch = network.patch(walker.surfacePoint().patch);
    auto position = walker.surfacePoint().position;
    check(patch.isInside(position, -0.3f));

    for (auto i = 0; i < patch.blockerCount(); ++i)
    {
        auto blocked = patch.insideBlocker(i, position, {1.f, 0.f});
        check(blocked.length() <= 0.f || blocked.start > 0.f || blocked.end < 0.f);
    }
}

auto tGlides = test("Flight/glidesStraightOnByItself") = []
{
    auto network = SurfaceNetwork {};

    for (auto rate: rates)
    {
        auto flight = Flight {network, strip()};
        flight.start(facing({0.f, 20.f, 60.f}, 0.f), 9.f);
        Pilot {flight, rate}.run(10.f);

        check(nearlyEqual(flight.frame().position, {0.f, 20.f, -30.f}, 0.01f));
        check(flight.bank() == 0.f);
        check(flight.wingEffort() < 0.01f);
        check(flight.phase() == FlightPhase::Flying);
    }
};

auto tSteers = test("Flight/steersWithBankWithinItsLimit") = []
{
    auto network = SurfaceNetwork {};

    for (auto rate: rates)
    {
        auto flight = Flight {network, strip()};
        flight.start(facing({0.f, 20.f, 0.f}, 0.f), 9.f);

        auto pilot = Pilot {flight, rate};
        pilot.run(2.f, {1.f, 0.f});

        // To the right, leaning right.
        check(flight.frame().forward.x > 0.5f);
        check(flight.bank() > radians(20.f) && flight.bank() < radians(35.f));
        check(flight.frame().right().y < -0.3f);

        pilot.run(2.5f, {0.f, 0.f});
        check(std::abs(flight.bank()) < radians(1.f));

        pilot.run(2.f, {-1.f, 0.f});
        check(flight.bank() < -radians(20.f));
        check(pilot.mostTurn <= FlightLimits {}.turnRate + 0.01f);
        pilot.checkSmooth();
    }
};

auto tHeights = test("Flight/climbsAndDivesSoftlyToItsHeights") = []
{
    auto network = SurfaceNetwork {};
    auto airspace = strip();
    auto limits = FlightLimits {};

    for (auto rate: rates)
    {
        auto flight = Flight {network, airspace};
        flight.start(facing({0.f, 20.f, 0.f}, 0.f), 9.f);

        auto pilot = Pilot {flight, rate};
        auto highest = 0.f;
        auto lowest = 100.f;

        pilot.run(4.f, {0.f, 1.f});
        check(std::abs(flight.climbRate() - limits.climbRate) < 0.05f);
        check(flight.wingEffort() > 0.8f);
        check(flight.frame().forward.y > 0.1f);

        for (auto i = 0; i < 40 * rate; ++i)
        {
            pilot.step({0.3f, 1.f});
            highest = std::max(highest, flight.frame().position.y);
        }

        check(highest <= airspace.highest + 0.001f);
        check(highest > airspace.highest - 0.05f);

        for (auto i = 0; i < 40 * rate; ++i)
        {
            pilot.step({0.3f, -1.f});
            lowest = std::min(lowest, flight.frame().position.y);
        }

        check(lowest >= airspace.lowest - 0.001f);
        check(lowest < airspace.lowest + 0.05f);
        check(pilot.fastestDescent <= limits.diveRate + 0.01f);
        check(flight.wingEffort() < 0.05f);
        pilot.checkSmooth();
    }
};

auto tInside = test("Flight/neverLeavesItsAirspace") = []
{
    auto network = SurfaceNetwork {};

    for (auto rate: rates)
    {
        for (auto seed = 0; seed < 40; ++seed)
        {
            auto airspace = seed % 2 == 0 ? strip() : Airspace {};
            auto flight = Flight {network, airspace};
            auto hand = RandomHand {seed};
            auto start = Vec3 {hand.between(-20.f, 20.f),
                               hand.between(10.f, 38.f),
                               hand.between(-20.f, 20.f)};
            flight.start(facing(start, hand.between(-180.f, 180.f)), 9.f);

            auto pilot = Pilot {flight, rate};
            auto inside = true;

            for (auto time = 0.f; time < 240.f;)
            {
                auto input = hand.next();
                auto seconds = hand.seconds();
                time += seconds;

                for (auto i = 0; i < (int) std::lround(seconds * (float) rate); ++i)
                {
                    pilot.step(input);
                    inside =
                        inside && airspace.contains(flight.frame().position, 0.001f);
                }
            }

            check(inside);
            pilot.checkSmooth();
        }
    }
};

auto tOutward = test("Flight/turnsBackWhoeverSteersOut") = []
{
    auto network = SurfaceNetwork {};
    auto airspace = strip();

    for (auto rate: rates)
    {
        for (auto heading = 0; heading < 360; heading += 15)
        {
            auto flight = Flight {network, airspace};
            flight.start(facing({10.f, 20.f, 5.f}, (float) heading), 9.f);

            auto pilot = Pilot {flight, rate};
            auto inside = true;

            for (auto i = 0; i < 90 * rate; ++i)
            {
                // Always towards the nearest way out.
                auto frame = flight.frame();
                auto here = levelOf(frame.position);
                auto out = here - airspace.nearestOnLine(here);
                auto right = levelOf(frame.right());
                pilot.step({dot(out, right) > 0.f ? 1.f : -1.f, 0.f});
                inside = inside && airspace.contains(flight.frame().position);
            }

            check(inside);
            pilot.checkSmooth();
        }
    }
};

auto tReturns = test("Flight/comesInFromOutside") = []
{
    auto network = SurfaceNetwork {};
    auto airspace = strip();

    for (auto rate: rates)
    {
        for (auto heading = 0; heading < 360; heading += 30)
        {
            // A ridge beside the region and below its lowest height.
            auto flight = Flight {network, airspace};
            flight.start(facing({85.f, 5.f, 20.f}, (float) heading));
            check(flight.speed() == 0.f);

            auto pilot = Pilot {flight, rate};
            pilot.run(2.f);
            check(flight.wingEffort() > 0.2f);
            check(flight.frame().position.y > 5.f);

            pilot.run(38.f);
            check(airspace.contains(flight.frame().position, 0.01f));
            pilot.checkSmooth();
        }
    }
};

auto tRates = test("Flight/isTheSameAtAnyRate") = []
{
    auto network = SurfaceNetwork {};
    auto furthest = 0.f;

    for (auto seed = 0; seed < 20; ++seed)
    {
        auto slow = Flight {network, strip()};
        auto fast = Flight {network, strip()};
        slow.start(facing({0.f, 20.f, 0.f}, 40.f), 9.f);
        fast.start(facing({0.f, 20.f, 0.f}, 40.f), 9.f);

        auto slowPilot = Pilot {slow, 30};
        auto fastPilot = Pilot {fast, 144};
        auto hand = RandomHand {seed};

        for (auto time = 0.f; time < 60.f;)
        {
            auto input = hand.next();
            auto seconds = hand.seconds();
            time += seconds;
            slowPilot.run(seconds, input);
            fastPilot.run(seconds, input);

            furthest = std::max(
                furthest, distance(slow.frame().position, fast.frame().position));
        }
    }

    check(furthest < 1.f);
};

auto tLands = test("Flight/landsFromAnywhere") = []
{
    auto network = fields();
    auto airspace = Airspace {};
    airspace.radius = 85.f;

    for (auto x = -60; x <= 60; x += 30)
    {
        for (auto z = -50; z <= 50; z += 25)
        {
            for (auto heading = 0; heading < 360; heading += 45)
            {
                auto spots = Array<Vec3, 2> {};

                for (auto i = 0; i < 2; ++i)
                {
                    auto height = 8.f + (float) ((x + z + heading + 200) % 32);
                    auto flight = Flight {network, airspace};
                    flight.start(
                        facing({(float) x, height, (float) z}, (float) heading),
                        9.f);
                    flight.requestLanding();

                    auto pilot = Pilot {flight, rates[i]};
                    check(pilot.land(30.f));
                    checkLanded(flight, network);
                    check(pilot.fastestDescent
                          <= FlightLimits {}.landingRate + 0.02f);
                    pilot.checkSmooth();
                    spots[i] = flight.frame().position;

                    // It stays there, and the wings come to rest.
                    pilot.run(2.f, {1.f, 1.f});
                    check(flight.frame().position == spots[i]);
                    check(flight.wingEffort() < 0.02f);
                }

                // At most a few spots over, but for the very middle: from there the
                // ground to either side is equally good.
                if (x != 0 || z != 0)
                    check(distance(spots[0], spots[1]) < 8.f);
            }
        }
    }
};

auto tIsland = test("Flight/findsItsWayToASmallIsland") = []
{
    for (auto centre: {Vec3 {}, Vec3 {40.f, 1.f, -30.f}, Vec3 {-75.f, 2.f, 0.f}})
    {
        auto network = islandAt(centre);

        for (auto rate: rates)
        {
            for (auto place = 0; place < 60; ++place)
            {
                auto hand = RandomHand {place};
                auto flight = Flight {network, {}};
                auto position = Vec3 {hand.between(-50.f, 50.f),
                                      hand.between(8.f, 40.f),
                                      hand.between(-50.f, 50.f)};
                flight.start(facing(position, hand.between(-180.f, 180.f)), 9.f);
                flight.requestLanding();

                auto pilot = Pilot {flight, rate};
                check(pilot.land(60.f));
                checkLanded(flight, network);
                check(pilot.fastestDescent <= FlightLimits {}.landingRate + 0.02f);
                pilot.checkSmooth();
            }
        }
    }
};

auto tNoGround = test("Flight/fliesOnWhileThereIsNowhereToLand") = []
{
    // A stair, a passing place and a floor under a roof.
    auto network = SurfaceNetwork {};
    auto stair = StairPatch {};
    stair.id = "stair";
    network.add(stair);

    auto passing = floorPatch("passing", {20.f, 0.f, 0.f}, 20.f, 20.f);
    passing.transitional = true;
    network.add(passing);
    network.add(floorPatch("covered", {-30.f, 0.f, 0.f}, 10.f, 10.f));

    auto roof = floorPatch("roof", {-30.f, 4.f, 0.f}, 12.f, 12.f);
    roof.transitional = true;
    network.add(roof);

    // Out of the airspace.
    network.add(floorPatch("far", {200.f, 0.f, 0.f}, 50.f, 50.f));

    for (auto rate: rates)
    {
        auto flight = Flight {network, {}};
        flight.start(facing({0.f, 20.f, 0.f}, 30.f), 9.f);
        flight.requestLanding();

        auto pilot = Pilot {flight, rate};
        auto hand = RandomHand {7};
        auto inside = true;

        for (auto i = 0; i < 60; ++i)
        {
            pilot.run(hand.seconds(), hand.next());
            inside = inside && Airspace {}.contains(flight.frame().position, 0.001f);
            check(flight.phase() == FlightPhase::Seeking);
        }

        check(inside);
        check(!flight.landingSpot());
        pilot.checkSmooth();

        flight.cancelLanding();
        check(flight.phase() == FlightPhase::Flying);
    }
};

auto tLater = test("Flight/landsOnceGroundIsInReach") = []
{
    auto network = islandAt({60.f, 0.f, 0.f});

    for (auto rate: rates)
    {
        auto flight = Flight {network, {}};
        flight.start(facing({-40.f, 20.f, 0.f}, 0.f), 9.f);
        flight.requestLanding();

        // Held in a circle too far away to land from.
        auto pilot = Pilot {flight, rate};
        pilot.run(60.f, {1.f, 0.f});
        check(flight.phase() == FlightPhase::Seeking);
        check(Airspace {}.contains(flight.frame().position, 0.001f));

        check(pilot.land(120.f));
        checkLanded(flight, network);
        pilot.checkSmooth();
    }
};

auto tAgain = test("Flight/takesOffAgainAfterLanding") = []
{
    auto network = fields();

    for (auto rate: rates)
    {
        auto flight = Flight {network, {}};
        flight.start(facing({-40.f, 15.f, 40.f}, 0.f), 9.f);
        flight.requestLanding();
        check(Pilot {flight, rate}.land(60.f));

        auto stood = flight.frame();
        flight.start(stood);
        check(nearlyEqual(flight.frame(), stood));

        auto pilot = Pilot {flight, rate};
        pilot.run(10.f);
        check(flight.frame().position.y > 7.f);
        check(flight.speed() > 8.f);
        pilot.checkSmooth();
    }
};
} // namespace FlightTests
