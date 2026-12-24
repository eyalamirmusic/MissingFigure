#include <Canal/CanalPlace.h>
#include <Canal/PlayableCanal.h>
#include <World/FixedTimestep.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace PlayableCanalChecks
{
constexpr auto stepSeconds = (float) FixedTimestep::secondsPerStep;
constexpr auto stepsPerSecond = 120;
constexpr auto TrayAttendant = CanalPerson::trayAttendant;
constexpr auto SackCarrier = CanalPerson::sackCarrier;

float nearestObstacle(const PlayablePlace& place, const Vec3& point)
{
    auto least = 1.e6f;

    for (const auto& obstacle: place.description().cameraObstacles)
        least = std::min(least, obstacle.distanceTo(point));

    return least;
}

MeshData drawnSolids(const PlayablePlace& place)
{
    auto mesh = canalLayout().stone;
    auto parts = place.description().movingParts;

    for (auto part: {CanalPart::panelSheet, CanalPart::bird})
        mesh.append(parts[part].mesh, parts[part].placement);

    return mesh;
}

// How many closed solids are round a point: the surfaces over it that face up, less
// those that face down.
int solidsRound(const MeshData& mesh, const Vec3& from)
{
    auto count = 0;

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]].position;

        if (std::max({a.x, b.x, c.x}) < from.x || std::min({a.x, b.x, c.x}) > from.x
            || std::max({a.z, b.z, c.z}) < from.z
            || std::min({a.z, b.z, c.z}) > from.z
            || std::max({a.y, b.y, c.y}) < from.y)
            continue;

        auto side = [&](const Vec3& p, const Vec3& q)
        {
            return (q.x - p.x) * (from.z - p.z) - (q.z - p.z) * (from.x - p.x);
        };

        auto nearA = side(b, c);
        auto nearB = side(c, a);
        auto nearC = side(a, b);
        auto area = nearA + nearB + nearC;

        if (std::abs(area) < 1.e-9f || nearA * area <= 0.f || nearB * area <= 0.f
            || nearC * area <= 0.f)
            continue;

        if ((a.y * nearA + b.y * nearB + c.y * nearC) / area > from.y)
            count += area < 0.f ? 1 : -1;
    }

    return count;
}

struct Walked
{
    bool isDone = false;
    float clearance = 1.e6f;
    float mostMoved = 0.f;
    int looksFromInside = 0;
    int footsteps = 0;
    std::set<std::string> patches;
};

Walked walkAll(PlayablePlace& place, const Vector<RouteStop>& stops)
{
    constexpr auto longest = 300 * stepsPerSecond;

    auto result = Walked {};
    auto walk = GuidedWalk {stops};
    auto solids = drawnSolids(place);
    auto last = place.cameraView(1.f).frame.position;

    for (auto step = 0; step < longest && !walk.isDone(); ++step)
    {
        place.step({walk.move(place)}, stepSeconds);
        result.patches.insert(place.walker().patchId());

        auto eye = place.cameraView(1.f).frame.position;
        auto clear = nearestObstacle(place, eye);

        if (clear <= 0.f && result.clearance > 0.f)
            std::cout << "in an obstacle at " << eye.x << " " << eye.y << " "
                      << eye.z << " from " << place.walker().patchId() << "\n";

        if (distance(eye, last) > 0.08f)
            std::cout << "moved " << distance(eye, last) << " at " << eye.x << " "
                      << eye.y << " " << eye.z << " from "
                      << place.walker().patchId() << "\n";

        result.clearance = std::min(result.clearance, clear);
        result.mostMoved = std::max(result.mostMoved, distance(eye, last));
        last = eye;

        if (step % stepsPerSecond == 0 && solidsRound(solids, eye) != 0)
        {
            ++result.looksFromInside;
            std::cout << "inside stone at " << eye.x << " " << eye.y << " " << eye.z
                      << " from " << place.walker().patchId() << "\n";
        }
    }

    for (const auto& sound: place.takeSounds())
        result.footsteps += sound.kind == Audio::SoundKind::FootstepStone ? 1 : 0;

    result.isDone = walk.isDone();

    if (!result.isDone)
        std::cout << "stuck on " << place.walker().patchId() << "\n";

    return result;
}

void checkWalk(const Walked& walked)
{
    check(walked.isDone);
    check(walked.clearance > 0.f);
    check(walked.mostMoved < 0.08f);
    check(walked.looksFromInside == 0);
    check(walked.footsteps > 20);
}

// Off by this much from the ground under them on the place's own network.
float offTheGround(const PlayablePlace& place, const Vec3& feet)
{
    const auto& network = place.description().network;
    auto nearest = network.closestTo(Frame::at(feet), 1.f);
    return nearest ? distance(network.axesAt(*nearest).position, feet) : 1.f;
}

// Walks the attendant's whole round without the player, and says where it went.
std::set<std::string> attendantsWay(PlayablePlace& place, float seconds)
{
    auto patches = std::set<std::string> {};
    const auto& network = place.description().network;

    for (auto step = 0; step < (int) (seconds * stepsPerSecond); ++step)
    {
        place.step({}, stepSeconds);

        if (step % 12 != 0)
            continue;

        auto feet = Frame::at(place.inhabitants().positions()[TrayAttendant]);

        if (auto on = network.closestTo(feet, 0.05f))
            patches.insert(network.patch(on->patch).id);
    }

    return patches;
}
} // namespace PlayableCanalChecks

using namespace PlayableCanalChecks;

auto tCanalFoot = test("Canal/theLongLoopIsWalkedOnFootWithAClearView") = []
{
    auto place = makePlayableCanal(true);
    auto walked = walkAll(*place, canalTour(true));
    checkWalk(walked);

    for (const auto* id: {"bridge.deck", "mill.lane", "terrace.walk", "span.stair"})
        check(walked.patches.contains(id));

    auto back = canalTour(true);
    std::reverse(back.begin(), back.end());
    checkWalk(walkAll(*place, back));
};

auto tCanalFootUntouched = test("Canal/theFarTreadIsTheEndUntilTheSpanIsBuilt") = []
{
    auto place = makePlayableCanal(false);
    checkWalk(walkAll(*place, canalTour(false)));

    // On over the edge, held for as long as it would take to cross.
    auto wish = [&]
    {
        const auto& view = place->heading();
        auto toward = Vec3 {0.f, 0.f, 1.f};
        return Vec2 {dot(toward, view.right()), dot(toward, view.forward)};
    };

    for (auto step = 0; step < 4 * stepsPerSecond; ++step)
        place->step({wish()}, stepSeconds);

    check(place->walker().patchId() == "far.tread");
};

auto tCanalFootCross = test("Canal/theFinishedSpanIsCrossedOnFootBothWays") = []
{
    auto place = makePlayableCanal(true);
    auto over = Vector<RouteStop> {
        canalStop("towpath.west", {-1.f, 0.f, 5.4f}),
        canalStop("service.ledge", {0.3f, 0.f, 2.6f}),
        canalStop("span.threshold", {0.3f, 0.f, 0.3f}),
        canalStop("span.foot", {0.3f, 0.f, -0.1f}),
        canalStop("span.stair", {0.3f, 0.7f, -1.5f}),
        canalStop("span.head", {0.3f, 1.36f, -3.15f}),
        canalStop("far.tread", {0.3f, 1.36f, -3.4f}),
        canalStop("far.stair", {0.3f, 2.f, -5.f}),
        canalStop("terrace.walk", {0.3f, 3.06f, -7.6f})};
    checkWalk(walkAll(*place, over));
    std::reverse(over.begin(), over.end());
    checkWalk(walkAll(*place, over));
};

auto tCanalTray = test("Canal/theAttendantGoesTheLongWayUntilThereIsAShortOne") = []
{
    auto untouched = makePlayableCanal(false);
    auto longWay = attendantsWay(*untouched, 120.f);
    check(longWay.contains("mill.landing"));
    check(longWay.contains("bridge.deck"));
    check(longWay.contains("terrace.walk"));

    auto built = makePlayableCanal(true);
    auto shortWay = attendantsWay(*built, 60.f);
    check(shortWay.contains("span.stair"));
    check(shortWay.contains("terrace.walk"));
    check(!shortWay.contains("mill.landing"));
    check(!shortWay.contains("bridge.deck"));
};

auto tCanalSwitch = test("Canal/theSpanOpensUnderWayWithoutMovingAnyone") = []
{
    // Once by the low door, once on the mill's stairs, once coming back.
    for (auto waited: {2.f, 48.f, 110.f})
    {
        auto place = makePlayableCanal(false);
        auto walk = GuidedWalk {canalTour(false)};

        for (auto step = 0; step < (int) (waited * stepsPerSecond); ++step)
            place->step({walk.move(*place)}, stepSeconds);

        auto player = place->walker().pose();
        auto stood = place->walker().frame();
        auto eye = place->cameraView(1.f).frame;
        auto people = place->inhabitants().positions();
        check(place->finishSpan());
        check(place->isSpanBuilt());

        check(place->walker().pose().patch == player.patch);
        check(nearlyEqual(place->walker().frame(), stood, 1.e-3f));
        check(nearlyEqual(place->cameraView(1.f).frame, eye, 1.e-3f));

        auto changed = place->bendMeshes(1.f);
        check(changed.size() >= 2);

        auto furthest = 0.f;
        auto highest = 0.f;
        auto crossed = false;

        for (auto step = 0; step < 170 * stepsPerSecond && !crossed; ++step)
        {
            place->step({walk.move(*place)}, stepSeconds);
            const auto& now = place->inhabitants().positions();

            for (auto index = 0; index < now.size(); ++index)
                furthest = std::max(furthest, distance(now[index], people[index]));

            people = now;

            if (step % 12 != 0)
                continue;

            highest = std::max(highest, offTheGround(*place, now[TrayAttendant]));
            highest = std::max(highest, offTheGround(*place, now[SackCarrier]));
            highest =
                std::max(highest,
                         offTheGround(*place, place->walker().frame().position));

            auto feet = now[TrayAttendant];
            crossed = feet.z < -0.5f && feet.z > -3.f && std::abs(feet.x) < 1.15f;
        }

        // Nobody walks faster than 2.4 m/s, sidesteps included.
        check(furthest < 0.02f);
        check(highest < 0.01f);
        check(crossed);
        check(!place->inhabitants().isAwaitingRoute(TrayAttendant));
    }
};

auto tCanalWheel = test("Canal/theWheelTurnsAndIsHeardMoreNearby") = []
{
    auto place = makePlayableCanal(false);
    auto atStart = place->ambience().water;
    auto wheel = [&]
    {
        for (const auto& instance: place->instances(1.f))
            if (distance(instance.transform.position,
                         canalLayout().wheelFrame.position)
                < 1.e-3f)
                return instance.transform;

        return Frame {};
    };

    auto before = wheel();
    place->step({}, stepSeconds);
    check(wheel() != before);

    auto onBridge = canalTour(false);
    onBridge.resize(8);
    walkAll(*place, onBridge);
    check(place->walker().patchId() == "bridge.deck");
    check(place->ambience().water > atStart + 0.4f);
    check(place->ambience().water <= 1.f);
};

auto tCanalPeople = test("Canal/peopleKeepOutOfEachOthersWayOnTheMillRoute") = []
{
    auto place = makePlayableCanal(false);
    auto least = 1.e6f;

    for (auto step = 0; step < 100 * stepsPerSecond; ++step)
    {
        place->step({}, stepSeconds);
        const auto& people = place->inhabitants().positions();

        for (auto one = 0; one < people.size(); ++one)
            for (auto other = 0; other < one; ++other)
                least = std::min(least, distance(people[one], people[other]));
    }

    check(least > 0.45f);
};
