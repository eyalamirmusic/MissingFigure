#include "CameraReport.h"

#include <BookPassage/BookPassagePlace.h>
#include <Canal/CanalPlan.h>
#include <Canal/PlayableCanal.h>
#include <Game/GameSession.h>
#include <Play/PlayPlace.h>
#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <optional>

using namespace nano;
using namespace MissingFigure;

namespace CameraWalkChecks
{
using namespace CameraWalks;

void checkReport(const CameraReport& report, float mostMoved = 0.05f)
{
    check(report.cramped < 0.5f);
    check(report.hidden == 0.f);
    check(report.unseen < 0.1f);
    check(report.filled < 1.5f);
    check(report.walled < 0.3f);
    check(report.wallShare() < 0.02f);
    check(report.mostMoved < mostMoved);
    check(report.mostTurned < 2.f);
    check(report.clearance > 0.f);
}

// The whole of one walk, never touching the view, at several frame rates.
template <typename Open>
void checkWalk(const std::string& name, const Vector<RouteStop>& stops, Open&& open)
{
    for (auto rate: {30, 60, 144})
    {
        auto place = open();
        auto report = CameraReport {*place};
        check(walkUnaided(*place, stops, report, rate, [](float) {}));
        report.print(name + " " + std::to_string(rate));
        checkReport(report);
    }
}

// There and back again, also as someone walks who steers by turning the view.
void checkCourtWalk(const std::string& name,
                    const Vector<RouteStop>& stops,
                    bool turnsView)
{
    constexpr auto longest = 9000;
    constexpr auto most = 1.8f * walkStep;

    auto place = makePlayableRelativity();
    auto way = stops;

    for (auto index = stops.size() - 2; index >= 0; --index)
        way.add(stops[index]);

    auto report = CameraReport {*place};
    auto walk = GuidedWalk {way};
    auto steps = 0;

    while (!walk.isDone() && ++steps < longest)
    {
        auto move = walk.move(*place);

        // Once the opening picture is left.
        if (turnsView && length(move) > 0.f && report.seconds > 8.f)
        {
            auto turn = std::clamp(std::atan2(-move.x, move.y), -most, most);
            place->look({turn, 0.f});
            move = {move.x * std::cos(turn) + move.y * std::sin(turn),
                    move.y * std::cos(turn) - move.x * std::sin(turn)};
        }

        place->step({.move = move}, walkStep);
        report.seeStep();
    }

    check(steps < longest);
    report.print(name);
    checkReport(report, turnsView ? 0.095f : 0.05f);
}

const auto fromTheCourt =
    WalkerPose {"mill.vestibule.passage", {0.f, 0.7f}, {0.f, 1.f}};

// Before the canal's door and facing it.
const auto fromTheTowpath = []
{
    auto door = Vec3 {CanalPlan::lowDoor, 0.f, -CanalPlan::houseFront};
    auto stop = canalStop("towpath.west", door + Vec3 {0.f, 0.f, -2.6f});
    return WalkerPose {stop.patch, stop.position, {0.f, -1.f}};
}();

// Between the court and the towpath, in the vestibule's own directions: onward from
// the court's door, and to its left. The first stop is walked to unwatched.
void checkPassage(const std::string& name,
                  const WalkerPose& start,
                  const Vector<Vec2>& stops,
                  bool turnsView)
{
    constexpr auto longest = 6000;

    auto folder = eacp::TemporaryFile {};
    eacp::Files::createDirectories(folder.path());
    auto save = folder.path() / "journey.json";
    auto record = JourneyRecord {};
    record.stand = {start.patch == fromTheCourt.patch ? "court.mill-door"
                                                      : "canal.towpath",
                    start,
                    PlayerForm::Person};
    record.safeStand = record.stand;
    check(saveJourney(Journey {worldGraph(), record}, save));

    auto game = GameSession {{.save = save}};
    auto inPassage = [&] { return game.scene().vestibule().inverse(); };
    auto here = [&]
    {
        auto feet =
            inPassage().pointToWorld(game.player().walker().frame().position);
        return Vec2 {-feet.x, -feet.z};
    };

    auto report = std::optional<CameraReport> {};
    auto steps = 0;

    for (const auto& stop: stops)
    {
        while (distance(here(), stop) > 0.15f && ++steps < longest)
        {
            auto way = normalize(stop - here());
            const auto& at = game.scene().vestibule();
            auto wish = at.right() * -way.x + at.forward * way.y;
            const auto& heading = game.player().heading();
            auto move =
                Vec2 {dot(wish, heading.right()), dot(wish, heading.forward)};

            if (turnsView)
            {
                constexpr auto most = 2.4f * walkStep;
                game.look(
                    {std::clamp(std::atan2(-move.x, move.y), -most, most), 0.f});
                move = {0.f, 1.f};
            }

            game.step({.move = move}, walkStep);

            if (report)
                report->seeStep(inPassage());
        }

        if (!report)
            report.emplace(game.player(), inPassage());
    }

    check(steps < longest);
    report->print(name);

    // The hand alone swings it by 0.072 in a step, at the end of the whole arm.
    checkReport(*report, turnsView ? 0.095f : 0.05f);
}

void checkOpening(PlayablePlace& place)
{
    auto opening = place.cameraView(1.f);
    auto isStill = true;

    for (auto step = 0; step < 1200; ++step)
    {
        place.step({}, walkStep);

        for (auto blend: {0.f, 0.3f, 1.f})
        {
            auto view = place.cameraView(blend);
            isStill &= view.frame == opening.frame
                       && view.verticalFov == opening.verticalFov;
        }
    }

    check(isStill);
}

PlayableSetup emptyStudy()
{
    auto setup = playStudySetup();
    setup.inhabitants.clear();
    return setup;
}

// The book passage with the view already behind the player, as someone comes into it
// from another place.
OwningPointer<PlayablePlace> openFollowed(const WalkerPose& start)
{
    auto setup = bookPassageSetup();
    setup.start = start;

    auto walker = Walker {setup.network};
    walker.place(start);
    auto frame = walker.frame();
    setup.openingCamera = {};
    setup.openingCamera.setBase(
        frame.movedTo(frame.pointAlong(0.f, FollowCamera::focusHeight, 0.f)));
    setup.openingCamera.setYawAndPitch(0.f, FollowCamera::followPitch);
    setup.openingCamera.setDistance(setup.followDistance);

    return OwningPointer<PlayablePlace> {new PlayablePlace {setup}};
}

void keepOn(PlayablePlace& place, const PlayerInput& input, float seconds)
{
    for (auto step = 0; step < (int) std::lround(seconds / walkStep); ++step)
        place.step(input, walkStep);
}

// How far the view is from where the player faces.
float askew(const PlayablePlace& place)
{
    return std::acos(std::clamp(
        dot(place.heading().forward, place.walker().frame().forward), -1.f, 1.f));
}
} // namespace CameraWalkChecks

using namespace CameraWalkChecks;

auto tCameraMill = test("Play/cameraKeepsRoomToTheMillDoor") = []
{ checkWalk("mill", walkTo("exit.mill"), makePlayableRelativity); };

auto tCameraBook = test("Play/cameraKeepsRoomToTheBook") = []
{ checkWalk("book", walkTo("exit.book"), makePlayableRelativity); };

auto tCameraBookDoor = test("Play/cameraKeepsRoomToTheBookDoor") = []
{ checkWalk("book door", walkTo("exit.book.door"), makePlayableRelativity); };

auto tCameraBookBack = test("Play/cameraKeepsRoomToTheBookAndBack") = []
{
    for (auto exit: {"exit.book", "exit.book.door"})
    {
        checkCourtWalk(std::string {exit} + " back", walkTo(exit), false);
        checkCourtWalk(std::string {exit} + " looking", walkTo(exit), true);
    }
};

auto tCameraBookStair =test("Play/cameraKeepsRoomOnTheBookStair") = []
{
    auto back = Vector<RouteStop> {};

    for (auto index = passageWalk().size() - 2; index >= 0; --index)
        back.add(passageWalk()[index]);

    const auto& end = passageWalk().back();
    auto atStart = bookPassageSetup().start;
    auto atEnd = WalkerPose {end.patch, end.position, {0.f, -1.f}};

    checkWalk("book stair", passageWalk(), [&] { return openFollowed(atStart); });
    checkWalk("book stair back", back, [&] { return openFollowed(atEnd); });
};

auto tCameraGarden = test("Play/cameraKeepsRoomToTheGarden") = []
{ checkWalk("garden", walkTo("garden"), makePlayableRelativity); };

auto tCameraCove = test("Play/cameraKeepsRoomOverTheCove") = []
{ checkWalk("cove", overTheCove(), makePlayableRelativity); };

auto tCameraCanal = test("Play/cameraKeepsRoomRoundTheCanal") = []
{ checkWalk("canal", canalTour(false), [] { return makePlayableCanal(false); }); };

auto tCameraSpan = test("Play/cameraKeepsRoomOverTheSpan") = []
{ checkWalk("span", canalTour(true), [] { return makePlayableCanal(true); }); };

const Vector<Vec2>& throughPassage()
{
    static const auto stops = Vector<Vec2> {
        {0.f, 1.3f}, {0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.6f}, {4.2f, 7.5f}};
    return stops;
}

Vector<Vec2> backThroughPassage()
{
    auto stops = Vector<Vec2> {{4.2f, 6.4f}};

    for (auto index = throughPassage().size() - 2; index >= 0; --index)
        stops.add(throughPassage()[index]);

    return stops;
}

auto tCameraPassage = test("Play/cameraKeepsRoomInThePassage") = []
{
    checkPassage("passage", fromTheCourt, throughPassage(), false);
    checkPassage("passage back", fromTheTowpath, backThroughPassage(), false);
};

auto tCameraPassageTurned = test("Play/cameraKeepsRoomInThePassageLookingRound") = []
{
    checkPassage("passage looking", fromTheCourt, throughPassage(), true);
    checkPassage("back looking", fromTheTowpath, backThroughPassage(), true);
};

auto tCameraOpenings = test("Play/openingsOfThePrintsAreHeldStill") = []
{
    checkOpening(*makePlayableRelativity());
    checkOpening(*makePlayableCanal(false));
    checkOpening(*makePlayableCanal(true));
};

auto tFollowRound = test("Play/viewComesRoundACornerByItself") = []
{
    auto stops =
        Vector<RouteStop> {{"floor", {1.f, -2.5f}}, {"floor", {-3.f, -2.5f}}};

    auto askewAfter = [&](bool isAutomatic)
    {
        auto place = PlayablePlace {emptyStudy()};
        place.setAutomaticFollow(isAutomatic);

        // Under way first, so that the opening is over.
        auto report = CameraReport {place};
        walkUnaided(place, {{"floor", {0.f, 3.f}}}, report, 120, [](float) {});
        walkUnaided(place, stops, report, 120, [](float) {});
        return askew(place);
    };

    check(askewAfter(true) < radians(20.f));
    check(askewAfter(false) > radians(45.f));
};

auto tFollowYields = test("Play/viewNeverTurnsAgainstALookRound") = []
{
    auto place = PlayablePlace {emptyStudy()};
    auto walk = GuidedWalk {{{"floor", {0.f, 3.f}},
                             {"floor", {1.f, -2.5f}},
                             {"floor", {-3.f, -2.5f}},
                             {"floor", {-3.f, 2.5f}}}};
    auto isLeftAlone = true;

    // A little to the left, again and again.
    while (!walk.isDone())
    {
        place.look({0.004f, 0.f});
        auto looked = place.heading();
        place.step({walk.move(place)}, walkStep);
        isLeftAlone &= dot(place.heading().forward, looked.forward) > 0.999999f;
    }

    check(isLeftAlone);
};

auto tFollowBacking = test("Play/viewStaysForSomeoneWhoWalksUpToIt") = []
{
    auto place = PlayablePlace {emptyStudy()};
    keepOn(place, {{0.f, 1.f}}, 3.f);
    auto before = place.heading().forward;
    keepOn(place, {{0.f, -1.f}}, 3.f);
    check(dot(place.heading().forward, before) > 0.999f);
};

auto tThinThings = test("Play/balustersDoNotBringTheCameraIn") = []
{
    auto wall = CameraObstacle {Frame::at({0.f, 0.f, 2.f}), {2.f, 2.f, 0.2f}};
    auto baluster = CameraObstacle {Frame::at({0.f, 0.f, 1.f}), {0.04f, 1.f, 0.04f}};
    auto only = Vector<CameraObstacle> {baluster};
    auto both = Vector<CameraObstacle> {baluster, wall};

    check(baluster.isThin() && !wall.isThin());
    check(clearDistance(only, {}, {0.f, 0.f, 1.f}, 4.f, 0.2f) == 4.f);
    auto clear = clearDistance(both, {}, {0.f, 0.f, 1.f}, 4.f, 0.2f);
    check(std::abs(clear - 1.7f) < 0.01f);
};

auto tOpeningRoll = test("Play/openingPictureMayLeanAndComesUpright") = []
{
    auto lean = [](const PlayablePlace& place)
    {
        auto view = place.cameraView(1.f).frame;
        auto level = normalize(cross(view.forward, place.heading().up));
        return std::acos(std::min(dot(view.right(), level), 1.f));
    };

    auto setup = emptyStudy();
    setup.openingRoll = radians(3.f);
    auto place = PlayablePlace {setup};
    check(std::abs(lean(place) - radians(3.f)) < 1.e-3f);

    auto report = CameraReport {place};
    walkUnaided(
        place,
        {{"floor", {0.f, 3.f}}, {"floor", {0.f, -2.f}}, {"floor", {0.f, 3.f}}},
        report,
        120,
        [](float) {});
    check(lean(place) < 2.e-3f);
};

auto tHeldPoses = test("Play/heldPosesLastUntilLetGo") = []
{
    auto reader = Figure {};
    reader.setActivity(Activity::SitReading, true);
    reader.placeAt({});

    auto setup = playStudySetup();
    setup.playerPose = reader.pose();
    setup.inhabitants[0].startsWaiting = true;
    setup.inhabitants[0].heldPose = reader.pose();

    auto place = PlayablePlace {setup};
    auto stood = place.inhabitants().positions()[0];
    place.takeSounds();

    for (auto step = 0; step < 240; ++step)
    {
        place.step({}, walkStep);
        auto changed = place.bendMeshes(1.f);

        // Bodies come in the order of the people, the player's first.
        check(!changed.contains(place.instances(1.f)[0].meshIndex));
    }

    check(place.inhabitants().isWaiting(0));
    check(place.inhabitants().positions()[0] == stood);

    place.setWaiting(0, false);
    keepOn(place, {}, 2.f);
    check(distance(place.inhabitants().positions()[0], stood) > 0.5f);

    place.bendMeshes(1.f);
    keepOn(place, {{0.f, 1.f}}, 0.2f);
    check(place.bendMeshes(1.f).contains(place.instances(1.f)[0].meshIndex));
    check(place.playerFigure().frame() == place.walker().frame());
};

auto tOtherGravity = test("Play/playerGoesRoundSomeoneOfAnotherGravity") = []
{
    // Lying across the way at the height of the chest, their feet on a wall.
    auto setup = emptyStudy();
    setup.start = {"floor", {0.f, 2.f}, {0.f, 1.f}};
    auto& other = setup.inhabitants.create();
    other.activity = Activity::Free;
    other.spot = {{0.9f, 1.f, 0.f}, {-1.f, 0.f, 0.f}, {0.f, 0.f, -1.f}};

    auto place = PlayablePlace {setup};
    place.setAutomaticFollow(false);
    auto least = 10.f;
    auto body = Vec3 {0.f, 0.f, 0.f};
    auto start = place.walker().frame();

    for (auto step = 0; step < 4 * 120; ++step)
    {
        auto toward = Vec3 {0.f, 0.f, start.position.z > 0.f ? -1.f : 1.f};
        place.step({{dot(toward, place.heading().right()),
                     dot(toward, place.heading().forward)}},
                   walkStep);

        auto feet = place.walker().frame().position;

        // From the line between their shins and their head.
        for (auto along = 0.3f; along <= 1.55f; along += 0.05f)
        {
            body = other.spot.pointAlong(0.f, along, 0.f);
            least = std::min(least, length(Vec2 {feet.x - body.x, feet.z - body.z}));
        }
    }

    check(least > 0.35f);
    check(least < 1.f);
};
