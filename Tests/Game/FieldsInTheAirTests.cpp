#include <Canal/PlayableCanal.h>
#include <Fields/FieldsArrival.h>
#include <Fields/FieldsFlight.h>
#include <Fields/FieldsTowns.h>
#include <Game/FieldsScene.h>
#include <Game/GameSession.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace FieldsInTheAirChecks
{
using Clock = std::chrono::steady_clock;
using Stage = FieldsCrossing::Stage;

constexpr auto way = "field-shed";

template <typename Item>
Vector<Item> reversed(const Vector<Item>& items)
{
    auto result = Vector<Item> {};

    for (auto index = items.size() - 1; index >= 0; --index)
        result.add(items[index]);

    return result;
}

Vector<RouteStop> intoTheShed()
{
    const auto tour = canalShedTour();
    return {tour[12], tour[6], tour[7], tour[8]};
}

// From the mill yard over the bridge to the towpath.
Vector<RouteStop> overTheBridge()
{
    const auto tour = canalShedTour();
    auto result = Vector<RouteStop> {};

    for (auto index = 6; index >= 0; --index)
        result.add(tour[index]);

    return result;
}

Vec3 frontCorner(int right, int left)
{
    auto place = FieldsLayout::frontPlace(FieldsLayout::rightBorders[right],
                                          FieldsLayout::leftBorders[left]);
    return {place.x, fieldsLayout().heightAt(place), place.y};
}

Vector<Vec3> towardTheRidge()
{
    return {frontCorner(1, 0), frontCorner(1, 1), frontCorner(1, 2)};
}

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "air.json"}; }

    void begin(const std::string& place, const WalkerPose& pose) const
    {
        auto record = JourneyRecord {};
        record.stand = {place, pose};
        record.safeStand = record.stand;
        check(saveJourney(Journey {worldGraph(), record}, *options().save));
    }

    void beginInTheYard() const
    {
        auto route = intoTheShed();
        auto facing = normalize(route[1].position - route[0].position);
        begin("canal.mill", {route[0].patch, route[0].position, facing});
    }

    void beginOnTheRidge() const
    {
        auto top = fieldsTakeOff();
        begin("fields.land",
              fieldsPose(top.movedTo(top.pointAlong(0.f, 0.f, -5.f))));
    }

    eacp::TemporaryFile folder;
};

const FieldsCrossing& crossingOf(const GameSession& game)
{
    return dynamic_cast<const FieldsScene&>(game.scene()).crossing();
}

float overTheLine(const GameSession& game)
{
    return distance(game.player().walker().frame().position,
                    fieldsWings().takeOffs[0].frame.position);
}

struct Watch
{
    Watch(GameSession& gameToWatch, int rateToUse)
        : game(gameToWatch)
        , rate(rateToUse)
        , seconds(1.f / (float) rateToUse)
        , body(game.player().playerFrame().position)
        , eye(game.cameraView(1.f).frame)
    {
    }

    void step(const PlayerInput& input)
    {
        auto wasInAir = game.player().isInAir();
        auto stood = game.journey().record().stand;
        auto begun = Clock::now();
        game.step(input, seconds);
        auto stepped = Clock::now();
        game.bendMeshes(1.f);

        auto milliseconds =
            std::chrono::duration<float, std::milli>(stepped - begun).count();

        if (milliseconds > slowest)
        {
            slowest = milliseconds;
            slowestOn = game.player().walker().patchId();
        }

        const auto& player = game.player();
        auto isInAir = player.isInAir();
        auto bodyNow = player.playerFrame().position;
        auto view = game.cameraView(1.f);

        for (const auto& sound: game.takeSounds())
        {
            wingBeats += sound.kind == Audio::SoundKind::WingBeat;

            // Where the player is and not where they left the ground.
            check(distance(sound.position, bodyNow) < 3.f
                  || !(isInAir || wasInAir));
            check(sound.kind != Audio::SoundKind::FootstepStone || !wasInAir);
        }

        if (isInAir || wasInAir)
        {
            fastestBody = std::max(fastestBody, distance(bodyNow, body) / seconds);
            fastestEye = std::max(
                fastestEye, distance(view.frame.position, eye.position) / seconds);
            fastestTurn = std::max(
                fastestTurn,
                std::atan2(length(cross(eye.forward, view.frame.forward)),
                           dot(eye.forward, view.frame.forward))
                    / seconds);
            lowest = std::min(lowest, bodyNow.y);
        }

        if (isInAir)
        {
            check(game.scene().name() == "fields");
            check(&game.meshes() == &game.scene().meshes());
            check(view.nearPlane < distance(view.frame.position, bodyNow));
            check(view.farPlane == FieldsLayout::farPlane);
            farthestNearPlane = std::max(farthestNearPlane, view.nearPlane);

            // Nothing of a flight is saved.
            if (wasInAir)
                check(game.journey().record().stand == stood);

            auto stage = crossingOf(game).stage();

            if (stages.empty() || stages.back() != stage)
                stages.add(stage);
        }

        landings += wasInAir && !isInAir;
        body = bodyNow;
        eye = view.frame;
    }

    void wait(float time)
    {
        for (auto count = 0; count < (int) (time * (float) rate); ++count)
            step({});
    }

    void along(const Vector<RouteStop>& stops)
    {
        auto walk = GuidedWalk {stops};

        for (auto count = 0; count < 150 * rate; ++count)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return;

            step({.move = move});
        }

        stuck();
    }

    void over(const Vector<Vec3>& places)
    {
        auto points = Vector<Vec3> {game.player().playerFrame().position};

        for (const auto& place: places)
            points.add(place);

        along(fieldsRoute(
            points, dynamic_cast<const FieldsScene&>(game.scene()).groundStream()));
    }

    void through(const Vector<Vec2>& stops)
    {
        for (const auto& stop: stops)
        {
            auto count = 0;

            for (; count < 40 * rate; ++count)
            {
                const auto& at = game.scene().vestibule(way);
                auto feet =
                    at.pointToLocal(game.player().walker().frame().position);
                auto onward = stop - Vec2 {-feet.x, -feet.z};

                if (length(onward) <= 0.2f)
                    break;

                auto wanted =
                    normalize(at.right() * -onward.x + at.forward * onward.y);
                const auto& heading = game.player().heading();
                auto toLeft = std::atan2(-dot(wanted, heading.right()),
                                         dot(wanted, heading.forward));
                auto most = 2.4f * seconds;
                game.look({std::clamp(toLeft, -most, most), 0.f});
                step({.move = {0.f, 1.f}});
            }

            if (count == 40 * rate)
                stuck();
        }
    }

    void outOfTheBarn()
    {
        through(
            {{0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.4f}, {4.2f, 7.6f}});
    }

    void intoTheBarn()
    {
        through({{4.2f, 6.4f},
                 {4.2f, 4.4f},
                 {4.2f, 2.4f},
                 {0.f, 2.4f},
                 {0.f, 0.4f},
                 {0.f, -0.6f}});
    }

    void fly(const Vector<Vector<Vec3>>& flights)
    {
        auto pilot = FieldsPilot {flights};

        for (auto count = 0; count < 260 * rate; ++count)
        {
            if (pilot.isDone())
                return;

            step(pilot.input(game.player()));
        }

        stuck();
    }

    template <typename Condition>
    void flyUntil(FieldsPilot& pilot, Condition&& condition)
    {
        for (auto count = 0; count < 200 * rate; ++count)
        {
            if (condition())
                return;

            step(pilot.input(game.player()));
        }

        stuck();
    }

    void stuck() const
    {
        auto at = game.player().playerFrame().position;
        std::printf("  stuck on %s at %.1f %.1f %.1f\n",
                    game.player().walker().patchId().c_str(),
                    at.x,
                    at.y,
                    at.z);
        check(false, "never arrives");
    }

    void report(const char* name) const
    {
        std::printf("  %s at %d Hz: at most %.1f m/s, camera %.1f m/s and %.2f "
                    "rad/s; down to %.1f m; near plane up to %.2f m; %d wing "
                    "beats; slowest step %.1f ms on %s\n",
                    name,
                    rate,
                    fastestBody,
                    fastestEye,
                    fastestTurn,
                    lowest,
                    farthestNearPlane,
                    wingBeats,
                    slowest,
                    slowestOn.c_str());

        // As in the fields by themselves.
        check(fastestBody < 30.f);
        check(fastestEye < 45.f);
        check(fastestTurn < 2.f);
    }

    GameSession& game;
    int rate;
    float seconds;
    Vec3 body;
    Frame eye;
    Vector<Stage> stages;
    int landings = 0;
    int wingBeats = 0;
    float fastestBody = 0.f;
    float fastestEye = 0.f;
    float fastestTurn = 0.f;
    float farthestNearPlane = 0.f;
    float lowest = 1000.f;
    float slowest = 0.f;
    std::string slowestOn;
};

// Yard, passage, ridge, both flights, home, and up the panel as a lizard.
void checkWhole(int rate)
{
    auto folder = Folder {};
    folder.beginInTheYard();
    auto game = GameSession {folder.options()};
    auto watch = Watch {game, rate};
    check(!game.player().isInAir());

    watch.along(intoTheShed());
    watch.outOfTheBarn();
    check(game.scene().name() == "fields");
    watch.over({fieldsArrival().position});
    watch.over(towardTheRidge());
    check(watch.stages.empty());

    watch.fly({fieldsCrossingFlight()});
    auto landed = game.player().playerFrame().position;
    std::printf("  landed at %.1f %.1f on %s\n",
                landed.x,
                landed.z,
                game.player().walker().patchId().c_str());
    check(watch.landings == 1);
    check(watch.stages
          == Vector<Stage> {
              Stage::Dark, Stage::Crossing, Stage::Light, Stage::Enclosed});
    check(crossingOf(game).enclosedSky().has_value());
    check(watch.lowest < -4.f);
    check(watch.wingBeats > 20);
    check(watch.farthestNearPlane > 2.f);
    check(game.journey().place().id == "fields.land");

    watch.wait(4.f);
    check(crossingOf(game).stage() == Stage::Dark);
    check(game.player().flyingPlayer()->form() == 0.f);

    watch.over(fieldsWayByTheBank());
    watch.intoTheBarn();
    check(game.scene().name() == "canal");
    watch.along(reversed(intoTheShed()));
    check(game.journey().place().id == "canal.mill");
    check(watch.landings == 1);

    // The other form, in the same game.
    watch.along(overTheBridge());
    auto walk = CanalPuzzleWalk {};

    for (auto count = 0; count < 150 * rate
                         && !game.player().walker().patchId().starts_with("panel.");
         ++count)
        watch.step(walk.next(game.player(), *game.missingSpan(), watch.seconds));

    check(game.player().walker().patchId().starts_with("panel."));
    check(game.player().playerForm() == 1.f);
    check(!game.player().isInAir());
    check(game.player().flyingPlayer()->form() == 0.f);
    watch.report("canal, both flights and the panel");
}

// On the ground before the barn, and in at its door.
void checkBeforeTheBarn(int rate)
{
    auto folder = Folder {};
    folder.beginOnTheRidge();
    auto game = GameSession {folder.options()};
    auto watch = Watch {game, rate};

    watch.fly({{{-85.f, 40.f, -210.f},
                {-120.f, 38.f, -270.f},
                {-60.f, 38.f, -310.f},
                {15.f, 38.f, -270.f},
                {10.f, 36.f, -215.f},
                {-10.f, 34.f, -185.f}}});
    check(watch.landings == 1);
    check(watch.stages == Vector<Stage> {Stage::Dark});

    auto landed = game.player().playerFrame().position;
    auto away = distance(landed, fieldsArrival().position);
    std::printf("  landed %.1f m from the gate, on %s\n",
                away,
                game.player().walker().patchId().c_str());
    check(away < 45.f);

    watch.over({fieldsArrival().position});
    watch.intoTheBarn();
    check(game.scene().name() == "canal");
    check(game.player().walker().patchId() == "mill.shed");
    watch.report("landing before the barn");
}

void checkReloaded(GameSession& game, const Folder& folder)
{
    check(game.player().isInAir());
    check(game.save());

    auto resumed = GameSession {folder.options()};
    auto watch = Watch {resumed, 60};
    check(resumed.scene().name() == "fields");
    check(resumed.journey().place().id == "fields.land");
    check(!resumed.player().isInAir());
    check(resumed.player().playerForm() == 0.f);
    check(overTheLine(resumed) < 5.f);
    check(resumed.cameraView(1.f).frame.position.y > 0.f);

    // Stays there until asked, and then flies again.
    watch.wait(3.f);
    check(!resumed.player().isInAir());
    check(crossingOf(resumed).stage() == Stage::Dark);

    auto pilot = FieldsPilot {{fieldsCrossingFlight()}};
    watch.flyUntil(pilot, [&] { return resumed.player().isInAir(); });
    check(resumed.player().isInAir());
}

void checkSavedInTheAir()
{
    auto folder = Folder {};
    folder.beginOnTheRidge();
    auto game = GameSession {folder.options()};
    auto watch = Watch {game, 60};
    auto pilot = FieldsPilot {{fieldsCrossingFlight()}};

    watch.flyUntil(pilot,
                   [&] { return game.player().playerFrame().position.y > 25.f; });
    checkReloaded(game, folder);

    // Under the land, where there is no ground at all.
    watch.flyUntil(pilot, [&] { return watch.lowest < -3.f; });
    check(crossingOf(game).stage() == Stage::Crossing);
    checkReloaded(game, folder);

    watch.flyUntil(pilot, [&] { return crossingOf(game).stage() == Stage::Light; });
    watch.wait(2.f);
    checkReloaded(game, folder);
}

void checkHeldInTheAir()
{
    constexpr auto wide = 16.f / 9.f;

    auto folder = Folder {};
    folder.beginOnTheRidge();
    auto game = GameSession {folder.options()};
    game.setReducedRoll(true);
    auto watch = Watch {game, 60};
    auto pilot = FieldsPilot {{fieldsCrossingFlight()}};

    auto checkStill = [&]
    {
        auto at = game.player().playerFrame();
        auto stage = crossingOf(game).stage();

        for (auto count = 0; count < 60; ++count)
        {
            game.step({.move = {1.f, 1.f}, .shouldInteract = true}, 1.f / 60.f);
            game.update(1.f / 60.f);
            game.bendMeshes(1.f);
        }

        check(game.player().playerFrame() == at);
        check(crossingOf(game).stage() == stage);
        check(game.player().isInAir());
    };

    auto checkHeld = [&]
    {
        auto before = game.cameraView(1.f);
        game.setPaused(true);
        checkStill();
        game.setPaused(false);

        game.toggleMap(wide, 1.f);
        game.update(2.f * GameSession::mapSeconds);
        check(game.isSheetShown());
        checkStill();
        game.toggleMap(wide, 1.f);
        game.update(2.f * GameSession::mapSeconds);
        check(!game.isMapOpen());

        auto after = game.cameraView(1.f);
        check(before.frame == after.frame);
        check(before.nearPlane == after.nearPlane);
    };

    auto mostRoll = 0.f;
    auto see = [&]
    {
        mostRoll = std::max(
            mostRoll, std::abs(game.cameraView(1.f).frame.right().y));
        return false;
    };

    watch.flyUntil(
        pilot, [&] { return see() || crossingOf(game).stage() == Stage::Crossing; });
    checkHeld();
    watch.flyUntil(pilot, [&] { return see() || watch.lowest < -3.f; });
    checkHeld();
    watch.flyUntil(
        pilot, [&] { return see() || crossingOf(game).stage() == Stage::Light; });
    std::printf("  with reduced roll the picture leans by %.4f\n", mostRoll);
    check(mostRoll < 0.02f);

    // Out of the air to the ridge, and nothing is left of the flight.
    game.returnToSafePlace();
    watch.game.step({}, 1.f / 60.f);
    check(!game.player().isInAir());
    check(overTheLine(game) < 5.f);
    check(game.player().playerFrame() == game.player().walker().frame());

    for (auto count = 0; count < 120; ++count)
        game.step({}, 1.f / 60.f);

    check(crossingOf(game).stage() == Stage::Dark);
    check(game.player().flyingPlayer()->inkDivide() == InkDivide {});
}

// From all round and at every height, asked for on the way to the barn.
void checkBarnIsNoGround()
{
    auto scene = bookWorld().openScene("fields", Journey {});
    const auto& network = scene->ground();
    auto wings = *scene->playerWings();
    auto flight = Flight {network, wings.airspace, wings.limits};

    const auto stead = fieldsFarmsteads()[0];
    auto barn = Vec3 {-stead.plot.origin.x, 2.f, stead.plot.origin.y};
    auto walls = Vector<CameraObstacle> {};

    // Without the land.
    for (const auto& solid: fieldsObstacles())
        if (solid.size.x < 50.f && solid.distanceTo(barn) < -1.f)
            walls.add(solid);

    check(!walls.empty());

    auto clear = 1.e6f;
    auto nearest = 1.e6f;
    auto count = 0;

    for (auto around = 0; around < 24; ++around)
    {
        for (auto away: {45.f, 60.f, 75.f, 90.f, 105.f})
        {
            auto from =
                Frame::at(barn).turnedAbout({0.f, 1.f, 0.f},
                                            twoPi * (float) around / 24.f);
            auto start =
                from.movedTo(from.pointAlong(0.f, 29.f + away * 0.1f, -away));

            if (wings.airspace.room(levelOf(start.position)) < 0.f)
                continue;

            flight.start(start, wings.limits.cruiseSpeed);
            flight.requestLanding();
            ++count;

            for (auto step = 0;
                 step < 120 * 60 && flight.phase() != FlightPhase::Landed;
                 ++step)
            {
                flight.step({}, 1.f / 60.f);
                auto place = flight.frame().position;

                for (const auto& wall: walls)
                    clear = std::min(clear, wall.distanceTo(place));
            }

            check(flight.phase() == FlightPhase::Landed);
            auto on = network.closestTo(flight.frame(), 0.02f);
            check(on.has_value());

            if (!on)
                continue;

            const auto& id = network.patch(on->patch).id;
            check(id != fieldsYard);
            check(!Vestibule::isInside(id));
            nearest = std::min(nearest, distance(flight.frame().position, barn));
        }
    }

    std::printf("  %d landings round the barn, %.2f m clear of its walls, the "
                "nearest %.1f m from its middle\n",
                count,
                clear,
                nearest);
    check(count > 60);
    check(clear > 0.7f);
}

void checkOpening()
{
    auto begun = Clock::now();
    auto game = GameSession {};
    auto taken = std::chrono::duration<double, std::milli>(Clock::now() - begun);
    std::printf("  opening the game: %.0f ms\n", taken.count());
    check(game.player().flyingPlayer() != nullptr);
    check(game.player().description().wings->takeOffs.empty());
}
} // namespace FieldsInTheAirChecks

auto airWhole30 = test("GameFlight/canalBothFlightsAndThePanelAt30") = []
{ FieldsInTheAirChecks::checkWhole(30); };

auto airWhole144 = test("GameFlight/canalBothFlightsAndThePanelAt144") = []
{ FieldsInTheAirChecks::checkWhole(144); };

auto airBarn30 = test("GameFlight/landingBeforeTheBarnAndWalkingInAt30") = []
{ FieldsInTheAirChecks::checkBeforeTheBarn(30); };

auto airBarn144 = test("GameFlight/landingBeforeTheBarnAndWalkingInAt144") = []
{ FieldsInTheAirChecks::checkBeforeTheBarn(144); };

auto airSaved = test("GameFlight/savedInTheAirItComesBackOnTheRidge") = []
{ FieldsInTheAirChecks::checkSavedInTheAir(); };

auto airHeld = test("GameFlight/pauseMapReducedRollAndRetreatInTheAir") = []
{ FieldsInTheAirChecks::checkHeldInTheAir(); };

auto airNoGround = test("GameFlight/nobodyFliesIntoTheBarnOrLandsInItsYard") = []
{ FieldsInTheAirChecks::checkBarnIsNoGround(); };

auto airOpening = test("GameFlight/opensWithWingsButNoTakeOffInTheCourt") = []
{ FieldsInTheAirChecks::checkOpening(); };
