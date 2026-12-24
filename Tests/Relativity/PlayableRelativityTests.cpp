#include <Relativity/CourtGround.h>
#include <Relativity/CourtObstacles.h>
#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace PlayableRelativityChecks
{
constexpr auto stepSeconds = 1.f / 60.f;

Vec2 projected(const CameraView& view, const Vec3& position)
{
    auto clip = view.viewProjectionMatrix(courtReferenceAspect)
                * Vec4 {position.x, position.y, position.z, 1.f};
    return {0.5f + 0.5f * clip.x / clip.w, 0.5f - 0.5f * clip.y / clip.w};
}

int indexOf(const CourtPeople& people, std::string_view id)
{
    for (auto index = 0; index < people.size(); ++index)
        if (people.id(index) == id)
            return index;

    return -1;
}

void wait(PlayableRelativity& place, float seconds)
{
    for (auto step = 0; step < (int) std::lround(seconds / stepSeconds); ++step)
        place.step({}, stepSeconds);
}

// The deepest anything was in anything else, over a walk.
struct Closeness
{
    void look(const PlayableRelativity& place)
    {
        auto player = BodyLine::of(place.walker().frame());

        for (auto index = 0; index < place.people().size(); ++index)
        {
            auto away = length(wayBetween(player, place.people().body(index)));

            if (away < toPeople)
            {
                toPeople = away;
                nearest = place.people().id(index) + " from "
                          + place.walker().patchId();
                nearestFeet = place.walker().frame().position / courtUnit;
                nearestTheirs = place.people().frame(index).position / courtUnit;
            }
        }

        auto eye = place.cameraView(1.f).frame.position;

        if (distance(eye, player.high) < 0.6f)
        {
            crampedSeconds += stepSeconds;
            cramped = place.walker().patchId();
        }

        for (const auto& obstacle: place.description().cameraObstacles)
        {
            auto away = obstacle.distanceTo(eye);

            if (away < cameraToWalls)
            {
                cameraToWalls = away;
                worst = place.walker().patchId();
                worstWall = obstacle.centre.position / courtUnit;
                worstEye = eye / courtUnit;
            }
        }
    }

    // With the camera nearly in the player's head.
    float crampedSeconds = 0.f;
    std::string cramped;

    float toPeople = 100.f;
    std::string nearest;
    Vec3 nearestFeet;
    Vec3 nearestTheirs;
    float cameraToWalls = 100.f;
    std::string worst;
    Vec3 worstWall;
    Vec3 worstEye;
};

// False when it never comes to the end.
bool walk(PlayableRelativity& place,
          const Vector<RouteStop>& stops,
          Closeness& closeness,
          float mostSeconds = 150.f)
{
    auto guide = GuidedWalk {stops};

    for (auto seconds = 0.f; seconds < mostSeconds; seconds += stepSeconds)
    {
        auto input = PlayerInput {};
        input.move = guide.move(place);

        if (guide.isDone())
            return true;

        place.step(input, stepSeconds);
        closeness.look(place);
    }

    auto at = place.walker().frame().position / courtUnit;
    std::printf("stuck on %s at %.2f %.2f %.2f\n",
                place.walker().patchId().c_str(),
                at.x,
                at.y,
                at.z);

    auto player = BodyLine::of(place.walker().frame());

    for (auto index = 0; index < place.people().size(); ++index)
    {
        auto who = place.people().frame(index).position / courtUnit;
        auto away = length(wayBetween(player, place.people().body(index)));

        if (away < 1.5f)
            std::printf("  %s %.2f m away at %.2f %.2f %.2f\n",
                        place.people().id(index).c_str(),
                        away,
                        who.x,
                        who.y,
                        who.z);
    }

    return false;
}

Vector<RouteStop> backFrom(const Vector<RouteStop>& stops, const WalkerPose& start)
{
    auto result = Vector<RouteStop> {};

    for (auto index = stops.size() - 2; index >= 0; --index)
        result.add(stops[index]);

    result.add({start.patch, start.position});
    return result;
}

void checkCloseness(const char* name, const Closeness& closeness)
{
    std::printf("%s: %.2f m to people, camera %.2f m to a wall (from %s, eye "
                "%.1f %.1f %.1f, wall %.1f %.1f %.1f)\n",
                name,
                closeness.toPeople,
                closeness.cameraToWalls,
                closeness.worst.c_str(),
                closeness.worstEye.x,
                closeness.worstEye.y,
                closeness.worstEye.z,
                closeness.worstWall.x,
                closeness.worstWall.y,
                closeness.worstWall.z);
    std::printf("  nearest %s, at %.1f %.1f %.1f, they at %.1f %.1f %.1f\n",
                closeness.nearest.c_str(),
                closeness.nearestFeet.x,
                closeness.nearestFeet.y,
                closeness.nearestFeet.z,
                closeness.nearestTheirs.x,
                closeness.nearestTheirs.y,
                closeness.nearestTheirs.z);
    std::printf("  camera cramped for %.1f s, last on %s\n",
                closeness.crampedSeconds,
                closeness.cramped.c_str());
    check(closeness.toPeople > 0.4f);
    check(closeness.cameraToWalls > 0.f);
}

void checkThereAndBack(const char* name,
                       const Vector<RouteStop>& stops,
                       std::string_view exit)
{
    auto place = PlayableRelativity {};
    auto start = place.walker().pose();
    auto home = place.walker().frame();
    auto closeness = Closeness {};

    check(place.exitHere() == nullptr);
    check(walk(place, stops, closeness));

    if (!exit.empty())
    {
        const auto* here = place.exitHere();
        check(here != nullptr && here->name == exit);
    }

    check(walk(place, backFrom(stops, start), closeness));
    check(distance(place.walker().frame().position, home.position) < 0.05f);
    check(dot(place.walker().frame().up, home.up) > 0.999f);
    checkCloseness(name, closeness);
}
} // namespace PlayableRelativityChecks

using namespace PlayableRelativityChecks;

auto tOpeningView = test("Relativity/opensOnTheReferenceViewAndHoldsIt") = []
{
    auto place = PlayableRelativity {};
    auto reference = courtReferenceView();
    auto opening = place.cameraView(1.f);
    auto worst = 0.f;

    for (auto x: {-0.48f, 0.f, 0.48f})
        for (auto y: {-0.45f, 0.f, 0.45f})
            for (auto away: {4.f, 25.f})
            {
                auto point = reference.frame.pointAlong(x * away, y * away, away);
                auto a = projected(reference, point);
                auto b = projected(opening, point);
                worst = std::max(worst,
                                 length(Vec2 {(a.x - b.x) * courtReferenceAspect,
                                              a.y - b.y}));
            }

    std::printf("opening view off by %.5f of the picture's height\n", worst);
    check(worst < 0.002f);

    auto isStill = true;

    for (auto step = 0; step < 600; ++step)
    {
        place.step({}, stepSeconds);

        for (auto blend: {0.f, 0.4f, 1.f})
            isStill &= place.cameraView(blend).frame == opening.frame
                       && place.cameraView(blend).verticalFov == opening.verticalFov;
    }

    check(isStill);
    check(place.walker().frame().position == playersGround().axesAt(
              place.walker().surfacePoint()).position);
};

auto tOpeningPair = test("Relativity/thePairSetOutTheSameWayOneUpOneDown") = []
{
    auto place = PlayableRelativity {};
    const auto& people = place.people();
    auto up = indexOf(people, "C1");
    auto down = indexOf(people, "B4");
    auto first = Array<Vec3, 2> {people.frame(up).position,
                                 people.frame(down).position};

    wait(place, 1.9f);

    for (auto index = 0; index < people.size(); ++index)
        check(people.isInPicture(index));

    wait(place, 0.9f);
    check(!people.isInPicture(up) && people.isInPicture(down));

    wait(place, 2.2f);
    auto view = place.cameraView(1.f);
    auto way = [&](int index, const Vec3& from)
    {
        auto a = projected(view, from);
        auto b = projected(view, people.frame(index).position);
        return Vec2 {b.x - a.x, b.y - a.y};
    };

    auto wayUp = way(up, first[0]);
    auto wayDown = way(down, first[1]);
    std::printf("C1 %.3f,%.3f  B4 %.3f,%.3f\n",
                wayUp.x,
                wayUp.y,
                wayDown.x,
                wayDown.y);
    check(length(wayUp) > 0.01f && length(wayDown) > 0.01f);
    check(dot(normalize(wayUp), normalize(wayDown)) > 0.8f);

    auto climbed = [&](int index, const Vec3& from)
    {
        const auto& frame = people.frame(index);
        return dot(frame.position - from, frame.up);
    };

    check(climbed(up, first[0]) > 0.2f);
    check(climbed(down, first[1]) < -0.2f);
};

auto tPeopleDay = test("Relativity/thePictureComesBackAndNobodyMeets") = []
{
    auto meshes = Vector<MeshData> {};
    auto people = CourtPeople {meshes};
    auto nowhere = BodyLine {{500.f, 0.f, 0.f}, {500.f, 1.f, 0.f}};
    auto closest = 100.f;
    auto pair = std::string {};

    for (auto index = 0; index < people.size(); ++index)
        std::printf("%s round %.1f s\n",
                    people.id(index).c_str(),
                    people.roundSeconds(index));

    auto isTogether = [&](int a, int b)
    {
        const auto& scene = relativityScene();
        return scene.findFigure(people.id(a))->companionId == people.id(b)
               || (people.id(a) == "C3" && people.id(b) == "C4");
    };

    for (auto step = 0; step <= 300 * 60; ++step)
    {
        auto seconds = (float) step * stepSeconds;
        auto intoDay = std::fmod(seconds, CourtPeople::dayLength);

        if (step % 60 == 0 && intoDay < 1.95f)
            for (auto index = 0; index < people.size(); ++index)
            {
                if (!people.isInPicture(index))
                    std::printf("%s is away at %.1f s\n",
                                people.id(index).c_str(),
                                seconds);

                check(people.isInPicture(index));
            }

        people.step(nowhere, stepSeconds);

        for (auto a = 0; a < people.size(); ++a)
            for (auto b = a + 1; b < people.size(); ++b)
            {
                if (isTogether(a, b))
                    continue;

                auto away = length(wayBetween(people.body(a), people.body(b)));

                if (away < closest)
                {
                    closest = away;
                    pair = people.id(a) + " and " + people.id(b);
                }
            }
    }

    std::printf("closest %.2f m, %s\n", closest, pair.c_str());
    check(closest > 0.45f);
};

auto tToMill = test("Relativity/walksToTheMillDoorAndBack") = []
{ checkThereAndBack("mill", walkTo("exit.mill"), "exit.mill"); };

auto tToBook = test("Relativity/walksToTheReadersBookAndBack") = []
{ checkThereAndBack("book", walkTo("exit.book"), "exit.book"); };

auto tToBookDoor = test("Relativity/walksToTheBookDoorAndBack") = []
{
    checkThereAndBack("book door", walkTo("exit.book.door"), "exit.book.door");
};

auto tToGarden = test("Relativity/walksToTheGardenAndBack") = []
{
    checkThereAndBack("garden", walkTo("garden"), {});

    auto opening = courtLayout().findAnchor("garden.opening")->frame.position;
    const auto& last = walkTo("garden").back();
    const auto& ground = playersGround();
    check(distance(ground.axesAt({ground.find(last.patch), last.position}).position,
                   opening)
          < 2.f);
};

auto tOverCove = test("Relativity/goesOverTheCoveToTheSharedStairAndBack") = []
{ checkThereAndBack("cove", overTheCove(), {}); };

auto tUnderside = test("Relativity/walksInTheThirdGravityAndBack") = []
{
    checkThereAndBack("third gravity", underTheRightFlight(), {});

    auto place = PlayableRelativity {};
    auto closeness = Closeness {};
    check(walk(place, underTheRightFlight(), closeness));
    check(place.walker().patchId() == "right.underside");
    check(place.walker().frame().up == courtUp(CourtGravity::C));
};

auto tTerrace = test("Relativity/walksThroughTheDinersGardenToTheTerraceAndBack") = []
{
    checkThereAndBack("terrace", toTheTerrace(), {});

    auto place = PlayableRelativity {};
    auto closeness = Closeness {};
    check(walk(place, toTheTerrace(), closeness));
    check(place.walker().patchId() == "terrace");
    check(place.walker().frame().up == courtUp(CourtGravity::C));
};

// Neither the platform nor the round bed is walked through.
auto tDinersPlatform = test("Relativity/theDinersPlatformIsWalkedRound") = []
{
    const auto& ground = playersGround();

    auto end = [&](std::string_view patch, const Vec3& start, const Vec2& direction)
    {
        auto stop = courtStop(patch, start);
        auto from = SurfacePoint {ground.find(stop.patch), stop.position};
        auto travel = ground.walk(from, direction, 1.5f);
        check(travel.touchedWall);
        return ground.axesAt(travel.end).position / courtUnit;
    };

    check(end("garden.ground", {20.f, 14.9f, 0.f}, {0.f, -1.f}).y > 14.05f);
    check(end("garden.ground", {20.f, 14.9f, 0.f}, {0.f, 1.f}).y < 15.77f);
};

// At any moment of the day, whoever of that gravity is on the steps.
auto tUndersideMeeting = test("Relativity/passesTheThirdGravitysWalkerWhenever") = []
{
    for (auto delay = 0.f; delay < 30.f; delay += 3.f)
    {
        auto place = PlayableRelativity {};
        auto start = place.walker().pose();
        auto closeness = Closeness {};
        wait(place, delay);
        check(walk(place, underTheRightFlight(), closeness));
        check(walk(place, backFrom(underTheRightFlight(), start), closeness));
        checkCloseness("setting out later", closeness);
    }
};

struct LargestSteps
{
    float position = 0.f;
    float up = 0.f;
    float eye = 0.f;
    float view = 0.f;
};

float angleBetween(const Vec3& a, const Vec3& b)
{
    return 2.f * std::asin(std::min(1.f, length(a - b) * 0.5f));
}

// Per second, there and back.
LargestSteps largestSteps(const Vector<RouteStop>& stops, float rate)
{
    auto place = PlayableRelativity {};
    auto start = place.walker().pose();
    auto largest = LargestSteps {};

    for (const auto& way: {stops, backFrom(stops, start)})
    {
        auto guide = GuidedWalk {way};

        for (auto step = 0; step < (int) (150.f * rate); ++step)
        {
            auto input = PlayerInput {};
            input.move = guide.move(place);

            if (guide.isDone())
                break;

            auto feet = place.walker().frame();
            auto eye = place.cameraView(1.f).frame;
            place.step(input, 1.f / rate);
            auto feetAfter = place.walker().frame();
            auto eyeAfter = place.cameraView(1.f).frame;

            auto keep = [&](float& most, float change)
            { most = std::max(most, change * rate); };

            keep(largest.position, distance(feet.position, feetAfter.position));
            keep(largest.up, angleBetween(feet.up, feetAfter.up));
            keep(largest.eye, distance(eye.position, eyeAfter.position));
            keep(largest.view,
                 std::max(angleBetween(eye.up, eyeAfter.up),
                          angleBetween(eye.forward, eyeAfter.forward)));
        }

        check(guide.isDone());
    }

    return largest;
}

auto tUndersideContinuous = test("Relativity/theThirdGravityComesOnSmoothly") = []
{
    for (auto rate: {30.f, 60.f, 90.f, 120.f, 144.f})
        for (const auto* stops:
             {&overTheCove(), &underTheRightFlight(), &toTheTerrace()})
        {
            auto largest = largestSteps(*stops, rate);
            std::printf("%s at %.0f Hz: %.2f m/s, up %.2f rad/s, eye %.2f m/s, "
                        "view %.2f rad/s\n",
                        stops == &overTheCove()    ? "cove"
                        : stops == &toTheTerrace() ? "terrace"
                                                   : "third gravity",
                        rate,
                        largest.position,
                        largest.up,
                        largest.eye,
                        largest.view);

            // The same at either rate: a jump would be nearly five times as fast at
            // 144 Hz.
            auto radius = stops == &overTheCove()    ? courtLayout().cove.radius
                          : stops == &toTheTerrace() ? courtLayout().gardenCove.radius
                                                     : courtLayout().recessCove.radius;
            constexpr auto walkingSpeed = 1.3f;
            check(largest.position < walkingSpeed * 1.05f);
            check(largest.up < walkingSpeed / radius * 1.05f);

            // The camera swings round with up, its distance away.
            check(largest.view < 3.6f);
            check(largest.eye < 14.f);
        }
};

// Behind anything that hides the whole upper body.
bool isPlayerHidden(const PlayableRelativity& place)
{
    constexpr auto samples = 40;

    auto player = BodyLine::of(place.walker().frame());
    auto eye = place.cameraView(1.f).frame.position;

    auto isHidden = [&](const Vec3& target)
    {
        for (const auto& obstacle: place.description().cameraObstacles)
            for (auto sample = 1; sample < samples; ++sample)
                if (obstacle.distanceTo(
                        lerp(eye, target, (float) sample / (float) samples))
                    <= 0.f)
                    return true;

        return false;
    };

    return isHidden(player.high) && isHidden(lerp(player.low, player.high, 0.5f));
}

auto tUndersideSight = test("Relativity/thePlayerStaysInSightIntoTheThirdGravity") = []
{
    constexpr auto rate = 15.f;

    auto place = PlayableRelativity {};
    auto start = place.walker().pose();

    // On the first way there the opening picture is still giving way to the follow
    // camera.
    const auto& there = underTheRightFlight();

    for (const auto& way:
         {there, backFrom(there, start), there, backFrom(there, start)})
    {
        auto guide = GuidedWalk {way};
        auto hidden = 0.f;
        auto longest = 0.f;

        for (auto step = 0; step < (int) (60.f * rate) && !guide.isDone(); ++step)
        {
            auto input = PlayerInput {};
            input.move = guide.move(place);
            place.step(input, 1.f / rate);
            hidden = isPlayerHidden(place) ? hidden + 1.f / rate : 0.f;
            longest = std::max(longest, hidden);

            if (hidden > 0.f)
                std::printf("  hidden on %s\n", place.walker().patchId().c_str());
        }

        std::printf("out of sight for %.2f s at most\n", longest);
        check(guide.isDone());
        check(longest < 0.2f);
    }
};

auto tReversing = test("Relativity/turnsBackHalfWayUpTheCove") = []
{
    auto place = PlayableRelativity {};
    auto start = place.walker().pose();
    auto home = place.walker().frame();
    auto closeness = Closeness {};
    auto stops = Vector<RouteStop> {};

    for (const auto& stop: overTheCove())
    {
        stops.add(stop);

        if (stop.patch == "cove")
            break;
    }

    check(walk(place, stops, closeness));
    check(place.walker().patchId() == "cove");
    check(place.walker().frame().up.y < 0.9f && place.walker().frame().up.y > 0.1f);
    check(walk(place, backFrom(stops, start), closeness));
    check(distance(place.walker().frame().position, home.position) < 0.05f);
    check(place.walker().frame().up == home.up);
    checkCloseness("turning back", closeness);
};

auto tGardenEdge = test("Relativity/theGardenPathsDropStopsTheWalker") = []
{
    const auto& ground = playersGround();
    auto stop = courtStop("garden.walk", {26.f, 3.25f, 14.4f});
    auto from = SurfacePoint {ground.find(stop.patch), stop.position};

    // Nearer is patch -y.
    auto travel = ground.walk(from, {0.f, -1.f}, 5.f);
    auto edge = 15.4f * courtUnit;
    check(travel.touchedWall && travel.end.patch == from.patch);
    check(ground.axesAt(travel.end).position.z < edge - bodyRadius + 0.01f);
};

auto tReach = test("Relativity/mostOfTheCourtIsReached") = []
{
    const auto& ground = playersGround();
    auto reached = Vector<int> {};
    reached.add(ground.find("near.stair"));

    for (auto next = 0; next < reached.size(); ++next)
        for (const auto& edge: ground.patch(reached[next]).edges)
            for (const auto& portal: edge.portals)
                if (!reached.contains(portal.patch))
                    reached.add(portal.patch);

    for (auto id: {"garden.walk",
                   "mill.passage",
                   "reader.ledge",
                   "upper.landing",
                   "tower.balcony",
                   "cloister.wall",
                   "top.stair.B",
                   "right.wall",
                   "right.underside",
                   "garden.ground",
                   "terrace"})
    {
        auto isReached = reached.contains(ground.find(id));

        if (!isReached)
            std::printf("no way to %s\n", id);

        check(isReached);
    }

    std::printf("%d obstacles; islands:", courtObstacles().size());

    for (auto patch = 0; patch < ground.patches().size(); ++patch)
        if (!reached.contains(patch))
            std::printf(" %s", ground.patch(patch).id.c_str());

    std::printf("\n");
};
