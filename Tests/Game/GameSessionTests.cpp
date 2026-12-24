#include <Game/GameSession.h>
#include <Game/Vestibule.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>

using namespace nano;
using namespace MissingFigure;

namespace GameChecks
{
namespace Files = eacp::Files;

// A directory of its own, gone with it.
struct SaveFolder
{
    SaveFolder() { Files::createDirectories(folder.path()); }

    eacp::FilePath file() const { return folder.path() / "journey.json"; }

    void write(const std::string& place, const WalkerPose& pose) const
    {
        auto record = JourneyRecord {};
        record.stand = {place, pose, PlayerForm::Person};
        record.safeStand = record.stand;
        write(record);
    }

    void write(const JourneyRecord& record) const
    {
        check(saveJourney(Journey {worldGraph(), record}, file()));
    }

    eacp::TemporaryFile folder;
};

constexpr auto forward = PlayerInput {.move = {0.f, 1.f}};

// Just inside the vestibule from the court, on the way to the canal.
WalkerPose atTheCourtsDoor()
{
    return {"mill.vestibule.passage", {0.f, 0.7f}, {0.f, 1.f}};
}

GameSession sessionAt(const SaveFolder& folder,
                      const std::string& place,
                      const WalkerPose& pose)
{
    folder.write(place, pose);
    return GameSession {{.save = folder.file()}};
}

// Onward in the vestibule from the court's door, and to its left.
Vec2 inVestibule(const GameSession& game)
{
    auto local = game.scene().vestibule().pointToLocal(
        game.player().walker().frame().position);
    return {-local.x, -local.z};
}

// Holding only forward and looking round the corners, as a player does. The way is in
// the vestibule's own directions.
void walk(GameSession& game, const Vec2& to, float seconds, bool isTurning = true)
{
    auto way = to - inVestibule(game);

    if (isTurning)
    {
        const auto& at = game.scene().vestibule();
        auto wanted = normalize(at.right() * -way.x + at.forward * way.y);
        const auto& heading = game.player().heading();
        auto turn =
            std::atan2(-dot(wanted, heading.right()), dot(wanted, heading.forward));
        auto most = 2.4f * seconds;
        game.look({std::clamp(turn, -most, most), 0.f});
    }

    game.step(forward, seconds);

    // As before every picture: a player who can change is drawn as last bent.
    game.bendMeshes(1.f);
}

const Vector<Vec2>& throughStops()
{
    static const auto stops = Vector<Vec2> {{0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.6f}};
    return stops;
}

struct Moment
{
    explicit Moment(const GameSession& game)
        : feet(game.player().walker().frame())
        , camera(game.player().cameraView(1.f))
        , inverse(game.scene().vestibule().inverse())
        , heading(inverse * game.player().heading())
        , drawn(inverse * feet)
    {
        feet = inverse * feet;

        // Left out when the camera is as good as in their head.
        auto bodies = game.player().instances(1.f);

        if (!bodies.empty())
            drawn = inverse * bodies[0].transform;

        camera.frame = inverse * camera.frame;
    }

    Frame feet;
    CameraView camera;
    Frame inverse;
    Frame heading;
    Frame drawn;
};

void checkContinuous(const Moment& before, const Moment& now, float seconds)
{
    auto allowed = 1.35f * seconds + 0.001f;
    check(distance(before.feet.position, now.feet.position) < allowed);
    check(distance(before.drawn.position, now.drawn.position) < allowed);
    check(dot(before.feet.forward, now.feet.forward)
          > std::cos(7.1f * seconds + 0.01f));
    check(dot(before.heading.forward, now.heading.forward)
          > std::cos(2.6f * seconds + 0.01f));

    // Looking round a corner swings it at the end of its arm, at up to 8.6 metres a
    // second. Not so round the join and the exchange of the places.
    auto isMidway = std::abs(-now.feet.position.x - Vestibule::middle) < 1.5f;
    check(distance(before.camera.frame.position, now.camera.frame.position)
          < (isMidway ? 5.f : 11.f) * seconds + 0.01f);
    check(dot(before.camera.frame.forward, now.camera.frame.forward)
          > std::cos(4.f * seconds + 0.02f));
}

void checkThrough(float rate)
{
    auto folder = SaveFolder {};
    auto game = sessionAt(folder, "court.mill-door", atTheCourtsDoor());
    auto seconds = 1.f / rate;
    auto steps = 0;
    auto swaps = 0;

    // Up to speed first.
    while (inVestibule(game).y < 1.3f && ++steps < 1000)
        walk(game, throughStops()[0], seconds);

    auto before = Moment {game};
    auto shown = game.shownScene();
    auto slowest = 10.f;

    for (const auto& stop: throughStops())
    {
        while (distance(inVestibule(game), stop) > 0.15f && ++steps < 5000)
        {
            walk(game, stop, seconds);
            auto now = Moment {game};
            checkContinuous(before, now, seconds);

            // In the middle there is nothing to slow down for.
            if (std::abs(inVestibule(game).x - Vestibule::middle) < 0.8f)
                slowest = std::min(slowest,
                                   distance(before.feet.position, now.feet.position)
                                       / seconds);

            if (game.shownScene() != shown)
            {
                shown = game.shownScene();
                ++swaps;
            }

            before = now;
        }
    }

    check(steps < 5000);
    check(swaps == 1);
    check(slowest > 1.2f);
    check(game.scene().name() == "canal");
    check(game.journey().place().id == "canal.towpath");
}

bool isWalked(const Journey& journey, const std::string& path)
{
    return journey.isWalked(*journey.graph().findPath(path));
}
} // namespace GameChecks

using namespace GameChecks;

auto gameBeginsInThePrint = test("Game/newGameBeginsInThePrintsOwnView") = []
{
    auto game = GameSession {};
    auto view = game.cameraView(1.f);
    auto print = courtReferenceView();

    check(game.journey().place().id == "court.stairs");
    check(distance(view.frame.position, print.frame.position) < 0.01f);
    check(dot(view.frame.up, print.frame.up) > 0.9999f);

    for (auto step = 0; step < 60; ++step)
        game.step({}, 1.f / 60.f);

    check(nearlyEqual(game.cameraView(1.f).frame, view.frame));

    for (auto step = 0; step < 120; ++step)
        game.step(forward, 1.f / 60.f);

    check(!nearlyEqual(game.cameraView(1.f).frame, view.frame, 0.1f));
};

auto gameWalksInFromTheCourt =
    test("Game/lowDoorLeadsFromTheCourtsFloorToTheTowpath") = []
{
    auto folder = SaveFolder {};
    auto game =
        sessionAt(folder, "court.mill-door", {"mill.door", {0.f, 0.f}, {0.f, 1.f}});
    auto outside = Vec2 {4.2f, 6.f};
    auto stops = Vector<Vec2> {Vec2 {0.f, 0.6f}};

    for (const auto& stop: throughStops())
        stops.add(stop);

    stops.add(outside);
    auto steps = 0;

    for (const auto& stop: stops)
        while (distance(inVestibule(game), stop) > 0.15f && ++steps < 3000)
            walk(game, stop, 1.f / 60.f);

    check(steps < 3000);
    check(game.scene().name() == "canal");
    check(game.player().walker().patchId() == "towpath.west");
    check(isWalked(game.journey(), "low-door"));

    // And home again.
    for (auto index = stops.size() - 2; index >= 0; --index)
        while (distance(inVestibule(game), stops[index]) > 0.15f && ++steps < 6000)
            walk(game, stops[index], 1.f / 60.f);

    for (auto step = 0; step < 90; ++step)
        walk(game, {0.f, -3.f}, 1.f / 60.f);

    check(steps < 6000);
    check(game.scene().name() == "court");
    check(!Vestibule::isInside(game.player().walker().patchId()));
};

auto gameCrossesAt30 =
    test("Game/crossingIsContinuousAt30") = [] { checkThrough(30.f); };

auto gameCrossesAt60 =
    test("Game/crossingIsContinuousAt60") = [] { checkThrough(60.f); };

auto gameCrossesAt144 =
    test("Game/crossingIsContinuousAt144") = [] { checkThrough(144.f); };

auto gameThereAndBack = test("Game/crossingThereAndBackIsTheSamePose") = []
{
    auto folder = SaveFolder {};
    auto start = WalkerPose {"mill.vestibule.turn", {-1.7f, 2.4f}, {-1.f, 0.f}};
    auto game = sessionAt(folder, "court.mill-door", start);
    auto before = game.player().walker().frame();
    auto heading = game.player().heading();

    // A hand on the mouse, so that the view does not turn round by itself.
    auto steps = [&](int count, float move)
    {
        for (auto step = 0; step < count; ++step)
        {
            game.look({step % 2 == 0 ? 1.e-4f : -1.e-4f, 0.f});
            game.step({.move = {0.f, move}}, 1.f / 60.f);
        }
    };

    steps(90, 1.f);
    check(game.scene().name() == "canal");

    steps(60, 0.f);
    steps(90, -1.f);
    steps(60, 0.f);

    auto after = game.player().walker().frame();
    check(game.scene().name() == "court");
    check(distance(before.position, after.position) < 0.02f);
    check(dot(before.forward, after.forward) < -0.999f);
    check(nearlyEqual(
        heading.movedTo({}), game.player().heading().movedTo({}), 0.001f));
};

auto gameDoorwayIsSteady = test("Game/standingInTheMiddleDoesNotFlicker") = []
{
    auto folder = SaveFolder {};
    auto start = WalkerPose {"mill.vestibule.turn", {-2.05f, 2.4f}, {-1.f, 0.f}};
    auto game = sessionAt(folder, "court.mill-door", start);
    auto swaps = 0;
    auto shown = game.shownScene();

    // Shifting from foot to foot over the join.
    for (auto step = 0; step < 1200; ++step)
    {
        auto side = step / 12 % 2 == 0 ? 0.5f : -0.5f;
        game.step({.move = {0.f, side}}, 1.f / 60.f);

        if (game.shownScene() != shown)
            ++swaps;

        shown = game.shownScene();
    }

    check(swaps <= 1);

    for (auto step = 0; step < 300; ++step)
    {
        game.step({}, 1.f / 60.f);
        check(game.shownScene() == shown);
    }
};

auto gameHidesTheSwap = test("Game/neitherEndIsSeenWhenThePlacesAreExchanged") = []
{
    auto folder = SaveFolder {};
    auto game = sessionAt(folder, "court.mill-door", atTheCourtsDoor());
    auto shown = game.shownScene();
    auto steps = 0;

    for (const auto& stop: throughStops())
    {
        while (distance(inVestibule(game), stop) > 0.15f && ++steps < 3000)
        {
            walk(game, stop, 1.f / 60.f);

            if (game.shownScene() == shown)
                continue;

            shown = game.shownScene();
            auto obstacles = Vector<CameraObstacle> {};
            placeCrossing("low-door").vestibule.addObstacles(obstacles, {});

            // From the frame before too, which is still half in the picture.
            for (auto blend: {0.f, 1.f})
            {
                const auto& at = game.scene().vestibule();
                auto eye =
                    at.pointToLocal(game.player().cameraView(blend).frame.position);

                // Its light is the passage's alone, so nothing changes with it.
                check(std::abs(-eye.x - Vestibule::middle) < 0.4f);

                for (auto across: {-0.5f, 0.f, 0.5f})
                {
                    for (auto up: {0.3f, 1.f, 1.8f})
                    {
                        auto ends = Vector<Vec3> {{across, up, 0.1f},
                                                  {across - Vestibule::turnLength,
                                                   std::min(up, 1.6f),
                                                   -Vestibule::onwardLength - 0.1f}};

                        for (const auto& end: ends)
                        {
                            auto away = distance(end, eye);
                            auto way = (end - eye) / away;
                            check(clearDistance(obstacles, eye, way, away, 0.f)
                                  < away - 0.05f);
                        }
                    }
                }
            }
        }
    }

    check(steps < 3000);
    check(game.scene().name() == "canal");
};

auto gameResumes = test("Game/savedJourneyResumesInTheRightPlace") = []
{
    auto folder = SaveFolder {};
    auto left = WalkerPose {};

    {
        auto game = GameSession {{.save = folder.file()}};

        for (auto step = 0; step < 90; ++step)
            game.step(forward, 1.f / 60.f);

        left = game.player().walker().pose();
    }

    check(Files::exists(folder.file()));

    {
        auto game = GameSession {{.save = folder.file()}};
        auto now = game.player().walker().pose();
        check(game.journey().place().id == "court.stairs");
        check(now.patch == left.patch);
        check(distance(now.position, left.position) < 0.001f);
        check(dot(game.cameraView(1.f).frame.forward,
                  game.player().walker().frame().forward)
              > 0.9f);
    }

    folder.write("canal.mill", {"mill.yard", {0.f, 0.f}, {1.f, 0.f}});

    {
        auto game = GameSession {{.save = folder.file()}};
        check(game.scene().name() == "canal");
        check(game.shownScene() == 1);
        check(game.player().walker().patchId() == "mill.yard");
        game.step({}, 1.f / 60.f);
        check(game.journey().place().id == "canal.mill");
    }

    auto again = GameSession {{.save = folder.file(), .isNewGame = true}};
    check(again.scene().name() == "court");
};

auto gameArrivesAnyway =
    test("Game/unknownGroundInASaveIsReplacedByThePlacesAnchor") = []
{
    auto folder = SaveFolder {};
    auto game =
        sessionAt(folder, "canal.towpath", {"no.such.patch", {}, {0.f, 1.f}});
    check(game.scene().name() == "canal");
    check(game.player().walker().patchId() == "towpath.west");
};

auto gameSpanResumes = test("Game/interruptedSpanResumesComplete") = []
{
    auto folder = SaveFolder {};
    auto record = JourneyRecord {};
    record.stand = {"canal.towpath", {"towpath.west", {}, {0.f, 1.f}}};
    record.safeStand = record.stand;
    record.span = {SpanState::Folding, 0.5f};

    // As the file has it, not as a journey would put it right.
    Files::writeFile(folder.file(), printJourney(record));

    auto game = GameSession {{.save = folder.file()}};
    check(game.journey().hasChange(spanBuiltChange));
    check(game.scene().ground().find("span.stair") >= 0);
    check(game.scene().name() == "canal");
};

auto gameSpanOpens = test("Game/finishedSpanOpensUnderThePlayersFeet") = []
{
    auto folder = SaveFolder {};
    auto game = sessionAt(folder, "canal.towpath", {"towpath.west", {}, {0.f, 1.f}});
    game.step({}, 1.f / 60.f);
    check(game.player().description().network.find("span.stair") < 0);

    auto before = game.player().walker().frame();
    game.recordSpan({SpanState::Built, 1.f});
    game.step({}, 1.f / 60.f);

    check(game.player().description().network.find("span.stair") >= 0);
    check(nearlyEqual(before, game.player().walker().frame(), 0.001f));
    check(game.save());
    check(loadJourney(folder.file()).journey.hasChange(spanBuiltChange));
};

auto gameMapReturns = test("Game/closingTheMapRestoresTheExactCamera") = []
{
    auto game = GameSession {};

    for (auto step = 0; step < 100; ++step)
        game.step(forward, 1.f / 60.f);

    auto blend = 0.37f;
    auto view = game.cameraView(blend);
    auto feet = game.player().walker().pose();

    game.toggleMap(16.f / 9.f, blend);
    check(game.isPaused());
    check(game.cameraView(blend).frame == view.frame);

    for (auto frame = 0; frame < 90; ++frame)
    {
        game.update(1.f / 60.f);
        game.step(forward, 1.f / 60.f);
        game.look({0.1f, 0.1f});
        game.scaleDistance(1.1f);
    }

    check(game.isSheetShown());
    check(!game.mapMesh().isEmpty());
    check(!(game.cameraView(blend).frame == view.frame));

    game.toggleMap(16.f / 9.f, blend);

    for (auto frame = 0; frame < 90; ++frame)
        game.update(1.f / 60.f);

    check(!game.isMapOpen() && !game.isPaused());
    check(game.cameraView(blend).frame == view.frame);
    check(game.cameraView(blend).verticalFov == view.verticalFov);
    check(game.player().walker().pose() == feet);
};

auto gamePauses = test("Game/worldIsStillUnderTheMapAndInAPause") = []
{
    auto game = GameSession {};

    for (auto step = 0; step < 300; ++step)
        game.step(forward, 1.f / 60.f);

    auto placed = [&]
    {
        auto result = Vector<Frame> {};

        for (const auto& each: game.instances(1.f))
            result.add(each.transform);

        return result;
    };

    auto before = placed();
    game.setPaused(true);

    for (auto step = 0; step < 60; ++step)
        game.step(forward, 1.f / 60.f);

    check(placed() == before);
    game.setPaused(false);
    game.toggleMap(1.5f, 1.f);

    for (auto step = 0; step < 60; ++step)
        game.step(forward, 1.f / 60.f);

    check(placed() == before);
};

auto gameNoSave = test("Game/withoutASaveNothingIsWritten") = []
{
    // Where the real save would be, however this machine is used.
    auto real = defaultSavePath();
    auto stamp = [&]
    {
        auto error = std::error_code {};
        auto time = std::filesystem::last_write_time(real.str(), error);
        return error ? decltype(time) {} : time;
    };
    auto before = stamp();
    auto existed = Files::exists(real);

    {
        auto game = GameSession {};

        for (auto step = 0; step < 60; ++step)
            game.step(forward, 1.f / 60.f);

        check(game.save());
    }

    check(Files::exists(real) == existed);
    check(stamp() == before);
};

auto gameSpeed = test("Game/crossingFitsInAFrame") = []
{
    using Clock = std::chrono::steady_clock;
    auto folder = SaveFolder {};
    auto begun = Clock::now();
    auto game = sessionAt(folder, "court.mill-door", atTheCourtsDoor());
    auto milliseconds = [](Clock::duration time)
    { return std::chrono::duration<double, std::milli>(time).count(); };
    std::printf("opening %.0f ms\n", milliseconds(Clock::now() - begun));

    auto worst = 0.0;
    auto total = 0.0;
    auto steps = 0;

    for (const auto& stop: throughStops())
    {
        while (distance(inVestibule(game), stop) > 0.15f && ++steps < 3000)
        {
            auto start = Clock::now();
            walk(game, stop, 1.f / 120.f);
            game.bendMeshes(1.f);
            auto taken = milliseconds(Clock::now() - start);
            worst = std::max(worst, taken);
            total += taken;
        }
    }

    std::printf(
        "steps %d, mean %.2f ms, worst %.2f ms\n", steps, total / steps, worst);
    check(steps < 3000);

    // Generous, for a debug build or a busy machine.
    check(worst < 100.0);
};
