#include <Canal/PlayableCanal.h>
#include <DeskPlace/DeskSite.h>
#include <Fields/FieldsArrival.h>
#include <Fields/FieldsFlight.h>
#include <Game/FieldsScene.h>
#include <Game/GameSession.h>
#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace StreamChecks
{
using Clock = std::chrono::steady_clock;

constexpr auto streamPatch = "fields.stream.landing";

float millisecondsSince(Clock::time_point begun)
{
    return std::chrono::duration<float, std::milli>(Clock::now() - begun).count();
}

template <typename Item>
Vector<Item> reversed(const Vector<Item>& items)
{
    auto result = Vector<Item> {};

    for (auto index = items.size() - 1; index >= 0; --index)
        result.add(items[index]);

    return result;
}

// To the left of a near door and onward from it, to well out of the far one.
Vector<Vec2> onward()
{
    return {{0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.4f}, {4.2f, 6.f}};
}

Vector<Vec2> backward()
{
    auto stops = reversed(onward());
    stops.add({0.f, -0.6f});
    return stops;
}

// Out of the barn and through its gate.
Vector<Vec2> outOfTheBarn()
{
    auto stops = onward();
    stops.back().y = 7.6f;
    return stops;
}

Vector<RouteStop> intoTheShed()
{
    const auto tour = canalShedTour();
    return {tour[12], tour[6], tour[7], tour[8]};
}

// From the towpath to the mill yard.
Vector<RouteStop> overTheBridge()
{
    const auto tour = canalShedTour();
    auto result = Vector<RouteStop> {};

    for (auto index = 0; index <= 6; ++index)
        result.add(tour[index]);

    return result;
}

// Behind the mill, from the terrace that the span leads to.
Vector<RouteStop> fromTheTerraceToTheMill()
{
    auto result = Vector<RouteStop> {};

    for (const auto& stop: reversed(canalTour(false)))
    {
        if (result.empty() && stop.patch != "terrace.walk")
            continue;

        result.add(stop);

        if (stop.patch == "mill.yard")
            break;
    }

    return result;
}

Vec3 frontCorner(int right, int left)
{
    auto place = FieldsLayout::frontPlace(FieldsLayout::rightBorders[right],
                                          FieldsLayout::leftBorders[left]);
    return {place.x, fieldsLayout().heightAt(place), place.y};
}

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "stream.json"}; }

    void begin(const WalkerPose& pose, const WorldChanges& changes = {}) const
    {
        auto record = JourneyRecord {};
        record.changes = changes;
        record.stand = {"fields.land", pose};
        record.safeStand = record.stand;
        check(saveJourney(Journey {worldGraph(), record}, *options().save));
    }

    void beginOnTheRidge() const
    {
        auto top = fieldsTakeOff();
        begin(fieldsPose(top.movedTo(top.pointAlong(0.f, 0.f, -5.f))));
    }

    Journey saved() const { return loadJourney(*options().save).journey; }

    eacp::TemporaryFile folder;
};

const FieldsScene& fieldsOf(const GameSession& game)
{
    return dynamic_cast<const FieldsScene&>(game.scene());
}

bool hasStream(const SurfaceNetwork& ground)
{
    return ground.find(streamPatch) >= 0;
}

struct Play
{
    Play(GameSession& gameToPlay, int rateToUse)
        : game(gameToPlay)
        , rate(rateToUse)
        , seconds(1.f / (float) rateToUse)
    {
    }

    void step(const PlayerInput& input)
    {
        auto wasIn = game.scene().name();
        auto bodyBefore = game.player().playerFrame().position;
        auto patchesBefore = game.player().description().network.patches().size();

        auto begun = Clock::now();
        game.step(input, seconds);
        auto stepped = millisecondsSince(begun);
        ++steps;

        const auto& player = game.player();
        auto isInFields = game.scene().name() == "fields";
        auto patches = player.description().network.patches().size();

        if (stepped > slowest)
        {
            slowest = stepped;
            slowestOn =
                std::string {game.scene().name()} + " " + player.walker().patchId();
        }

        if (patches != patchesBefore && isInFields && wasIn == "fields"
            && !Vestibule::isInside(player.walker().patchId()))
        {
            ++exchanges;
            slowestExchange = std::max(slowestExchange, stepped);
            check(!player.isInAir());
        }

        if (game.scene().name() == wasIn)
            fastest = std::max(fastest,
                               distance(player.playerFrame().position, bodyBefore)
                                   / seconds);

        if (isInFields)
            follow();

        // As often as at 30 Hz: it takes most of the time there is.
        if (steps % std::max(1, rate / 30) != 0)
            return;

        begun = Clock::now();
        game.bendMeshes(1.f);
        slowestBend = std::max(slowestBend, millisecondsSince(begun));
        game.takeSounds();
    }

    // The stream only ever goes on, and is saved from its first moment.
    void follow()
    {
        const auto& scene = fieldsOf(game);
        auto hasBegun = scene.tributary().hasBegun();
        begins += hasBegun && !hadBegun;
        check(hasBegun || !hadBegun);
        check(game.journey().hasChange(streamRisenChange) == hasBegun);
        begunInAir |= hasBegun && !hadBegun && game.player().isInAir();
        hadBegun = hasBegun;

        if (!game.player().isInAir() && scene.groundStream() != FieldsStream::None)
            check(!isInStreamCourse(game.player().playerFrame().position, -0.1f)
                  || game.player().walker().patchId().starts_with("fields.stream."));
    }

    void wait(float time)
    {
        for (auto count = 0; count < (int) (time * (float) rate); ++count)
            step({});
    }

    void along(const Vector<RouteStop>& stops)
    {
        auto walk = GuidedWalk {stops};

        for (auto count = 0; count < 200 * rate; ++count)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return;

            step({.move = move});
        }

        stuck();
    }

    void over(const Vector<Vec3>& places, FieldsStream stream)
    {
        auto points = Vector<Vec3> {game.player().playerFrame().position};

        for (const auto& place: places)
            points.add(place);

        along(fieldsRoute(points, stream));
    }

    void through(const std::string& path, const Vector<Vec2>& stops)
    {
        for (const auto& stop: stops)
        {
            auto count = 0;

            for (; count < 40 * rate; ++count)
            {
                const auto& at = game.scene().vestibule(path);
                auto feet = at.pointToLocal(game.player().walker().frame().position);
                auto way = stop - Vec2 {-feet.x, -feet.z};

                if (length(way) <= 0.2f)
                    break;

                auto wanted = normalize(at.right() * -way.x + at.forward * way.y);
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

    template <typename Condition>
    void flyUntil(FieldsPilot& pilot, Condition&& condition)
    {
        for (auto count = 0; count < 260 * rate; ++count)
        {
            if (condition())
                return;

            step(pilot.input(game.player()));
        }

        stuck();
    }

    void flyBoth()
    {
        auto pilot = FieldsPilot {{fieldsCrossingFlight()}};
        flyUntil(pilot, [&] { return pilot.isDone(); });
    }

    void solvePanel()
    {
        auto walk = CanalPuzzleWalk {};

        for (auto count = 0; count < 150 * rate && !walk.isDone(); ++count)
            step(walk.next(game.player(), *game.missingSpan(), seconds));

        check(walk.isDone());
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
        std::printf("  %s at %d Hz, %.0f s: slowest step %.2f ms on %s, slowest "
                    "exchange %.2f ms of %d, slowest bend %.2f ms, at most %.1f "
                    "m/s\n",
                    name,
                    rate,
                    (float) steps * seconds,
                    slowest,
                    slowestOn.c_str(),
                    slowestExchange,
                    exchanges,
                    slowestBend,
                    fastest);
    }

    GameSession& game;
    int rate;
    float seconds;
    int steps = 0;
    int begins = 0;
    int exchanges = 0;
    bool hadBegun = false;
    bool begunInAir = false;
    float slowest = 0.f;
    float slowestExchange = 0.f;
    float slowestBend = 0.f;
    float fastest = 0.f;
    std::string slowestOn;
};

void checkIsThere(const GameSession& game)
{
    const auto& scene = fieldsOf(game);
    check(game.journey().hasChange(streamRisenChange));
    check(scene.tributary().isThere());
    check(scene.groundStream() == FieldsStream::There);
    check(hasStream(scene.ground()));
    check(hasStream(game.player().description().network));
    check(scene.ground().find(fieldsYard) >= 0);
    check(!game.player().description().wings->takeOffs.empty());

    auto isSame = game.player().description().cameraObstacles.size()
                  == scene.obstacles().size();
    check(isSame);
}

void checkStreamComes(int rate)
{
    auto folder = Folder {};
    folder.beginOnTheRidge();

    {
        auto game = GameSession {folder.options()};
        auto play = Play {game, rate};
        check(!hasStream(game.scene().ground()));

        play.flyBoth();
        check(play.begins == 1);
        check(play.begunInAir);
        play.wait(14.f);
        check(play.exchanges >= 1 && play.exchanges <= 2);
        checkIsThere(game);

        play.over(fieldsWayByTheBank(), FieldsStream::There);
        play.through("field-shed", backward());
        check(game.scene().name() == "canal");
        play.along(reversed(intoTheShed()));
        check(game.journey().place().id == "canal.mill");

        // Back into a ground that has changed since it was left.
        play.along(intoTheShed());
        play.through("field-shed", outOfTheBarn());
        checkIsThere(game);

        // The same flights again bring no other.
        auto exchanged = play.exchanges;
        play.over(reversed(fieldsWayByTheBank()), FieldsStream::There);
        play.flyBoth();
        play.wait(3.f);
        check(play.begins == 1);
        check(play.exchanges == exchanged);
        checkIsThere(game);
        play.report("the stream");
        check(play.fastest < 30.f);
    }

    auto again = GameSession {folder.options()};
    checkIsThere(again);
    auto play = Play {again, rate};
    play.hadBegun = true;
    play.over(fieldsWayByTheBank(), FieldsStream::There);
    play.through("field-shed", backward());
    check(again.scene().name() == "canal");
    check(play.exchanges == 0);
}

// Left as it comes, it is there.
void checkLeftDuring()
{
    auto folder = Folder {};
    folder.beginOnTheRidge();
    auto game = GameSession {folder.options()};
    auto play = Play {game, 60};
    auto pilot = FieldsPilot {{fieldsCrossingFlight()}};

    auto checkResumed = [&]
    {
        check(!fieldsOf(game).tributary().isThere());
        check(game.save());
        check(folder.saved().hasChange(streamRisenChange));

        auto resumed = GameSession {folder.options()};
        check(!resumed.player().isInAir());
        checkIsThere(resumed);

        auto later = Play {resumed, 60};
        later.hadBegun = true;
        later.wait(1.f);
        checkIsThere(resumed);
        check(later.exchanges == 0);
    };

    play.flyUntil(pilot, [&] { return play.hadBegun; });
    check(game.player().isInAir());
    checkResumed();

    // On foot on the ridge while it rises.
    game.returnToSafePlace();
    play.wait(1.f);
    check(!game.player().isInAir());
    check(fieldsOf(game).groundStream() == FieldsStream::Rising);
    checkResumed();

    play.wait(8.f);
    checkResumed();

    play.wait(6.f);
    check(play.exchanges == 1);
    checkIsThere(game);
}

void checkOlderSave()
{
    auto folder = Folder {};
    folder.beginOnTheRidge();
    auto game = GameSession {folder.options()};
    auto play = Play {game, 30};
    play.wait(20.f);
    check(!game.journey().hasChange(streamRisenChange));
    check(!hasStream(game.scene().ground()));
    check(fieldsOf(game).groundStream() == FieldsStream::None);
    check(play.exchanges == 0);

    for (const auto& changes:
         {WorldChanges {}, WorldChanges {spanBuiltChange, birdFlownChange}})
    {
        auto record = JourneyRecord {};
        record.changes = changes;
        check(!Journey {worldGraph(), record}.hasChange(streamRisenChange));
    }
}

Frame inTheCourse()
{
    const auto& course = streamCourse();
    const auto& station = course.stations[course.ridgeRamp + 2];
    return Frame::fromUpAndForward(
        station.aside(0.f, fieldsGroundLift), {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f});
}

// Saved where the stream was still to come.
void checkResumedInItsWay()
{
    auto folder = Folder {};
    auto pose = fieldsPose(inTheCourse());
    folder.begin(pose, {streamRisenChange});
    auto game = GameSession {folder.options()};
    auto at = game.player().playerFrame().position;
    auto moved = distance(at, inTheCourse().position);
    std::printf("  put %.1f m aside\n", moved);
    check(!isInStreamCourse(at, 0.4f));
    check(moved < 13.f);

    // And without the change, exactly there.
    auto other = Folder {};
    other.begin(pose);
    auto before = GameSession {other.options()};
    check(before.player().walker().pose() == pose);
}

// It waits for whoever is on foot on its course, and the way over it for whoever is by
// the barn.
void checkWaits()
{
    auto scene = FieldsScene {};
    auto sky = EnclosedSky {};

    for (const auto& point: fieldsCrossingFlight())
        sky.outline.add({point.x, point.z});

    scene.beginStream(sky);

    auto standingAt = [&](const WalkerPose& pose)
    {
        auto setup = PlayableSetup {};
        setup.network = scene.ground();
        setup.start = pose;
        return setup;
    };

    auto inYard = scene.ground().find(fieldsYard);
    const auto& yard = scene.ground().patch(inYard);
    auto middle = Vec2 {};

    for (auto edge = 0; edge < yard.edgeCount(-1); ++edge)
        middle += yard.edges[edge].from / (float) yard.edgeCount(-1);

    auto stay = [&](PlayablePlace& player, float time)
    {
        auto changes = 0;

        for (auto count = 0; count < (int) (time * 30.f); ++count)
        {
            changes += scene.changeGroundFor(player);
            scene.step(player.playerFrame(), 1.f / 30.f);
        }

        return changes;
    };

    auto inItsWay = PlayablePlace {standingAt(fieldsPose(inTheCourse()))};
    check(stay(inItsWay, 20.f) == 0);
    check(!scene.tributary().isThere());
    check(scene.groundStream() == FieldsStream::None);

    // The yard has another number once patches are added.
    auto byTheBarn = PlayablePlace {standingAt({fieldsYard, middle})};
    check(stay(byTheBarn, 20.f) == 1);
    check(scene.tributary().isThere());
    check(scene.groundStream() == FieldsStream::Rising);

    auto beside = PlayablePlace {standingAt(fieldsPose(fieldsTakeOff()))};
    check(stay(beside, 1.f) == 1);
    check(scene.groundStream() == FieldsStream::There);
}

// The whole book in one sitting.
void checkWholeLoop(int rate)
{
    auto folder = Folder {};
    auto game = GameSession {folder.options()};
    auto play = Play {game, rate};

    play.along(walkTo("exit.book.door"));
    play.through("book-landing", onward());
    check(game.scene().name() == "desk");
    play.along(reversed(deskSite().walkBack));
    play.through("margin-shore", onward());
    check(game.scene().name() == "canal");

    play.solvePanel();
    check(game.journey().hasChange(spanBuiltChange));
    play.along(fromTheTerraceToTheMill());
    play.along(intoTheShed());
    play.through("field-shed", outOfTheBarn());
    check(game.scene().name() == "fields");
    check(play.begins == 0);

    play.over({fieldsArrival().position,
               frontCorner(1, 0),
               frontCorner(1, 1),
               frontCorner(1, 2)},
              FieldsStream::None);
    play.flyBoth();
    check(play.begins == 1);
    play.wait(14.f);
    checkIsThere(game);

    play.over(fieldsWayByTheBank(), FieldsStream::There);
    play.through("field-shed", backward());
    play.along(reversed(intoTheShed()));
    check(game.journey().place().id == "canal.mill");
    play.along(reversed(overTheBridge()));
    play.through("low-door", backward());
    check(game.scene().name() == "court");
    check(game.journey().record().stand.form == PlayerForm::Person);
    check(game.save());

    const auto& journey = game.journey();

    for (const auto* path:
         {"book-landing", "margin-shore", "span-head", "field-shed", "low-door"})
        check(journey.isWalked(*journey.graph().findPath(path)));

    auto resumed = GameSession {folder.options()};
    check(resumed.scene().name() == "court");
    check(resumed.journey().hasChange(streamRisenChange));
    check(resumed.journey().hasChange(spanBuiltChange));
    play.report("the whole loop");
}

// By the low door and the bridge, and home by the page: the panel is never touched.
void checkLoopWithoutThePanel(int rate)
{
    auto folder = Folder {};
    auto game = GameSession {folder.options()};
    auto play = Play {game, rate};

    play.along(walkTo("exit.mill"));
    play.through("low-door", onward());
    play.along(overTheBridge());
    play.along(intoTheShed());
    play.through("field-shed", outOfTheBarn());
    play.over({fieldsArrival().position,
               frontCorner(1, 0),
               frontCorner(1, 1),
               frontCorner(1, 2)},
              FieldsStream::None);
    play.flyBoth();
    play.wait(14.f);
    checkIsThere(game);

    play.over(fieldsWayByTheBank(), FieldsStream::There);
    play.through("field-shed", backward());
    play.along(reversed(intoTheShed()));
    play.along(reversed(overTheBridge()));
    play.through("margin-shore", {{2.2f, 11.2f}});
    play.through("margin-shore", backward());
    check(game.scene().name() == "desk");

    auto fromTheMargin = Vector<RouteStop> {};

    for (auto index = 1; index < deskSite().walkBack.size(); ++index)
        fromTheMargin.add(deskSite().walkBack[index]);

    play.along(fromTheMargin);
    play.through("book-landing", backward());
    check(game.scene().name() == "court");
    check(!game.journey().hasChange(spanBuiltChange));
    check(game.journey().hasChange(streamRisenChange));
    check(play.begins == 1);
    play.report("the loop without the panel");
}

// Every spot of the fields by looking at every patch, as it was first made.
Vector<Vec3> openSpots(const SurfaceNetwork& network, const Vector<Vec3>& spots)
{
    auto result = Vector<Vec3> {};

    for (const auto& spot: spots)
    {
        auto isOpen = true;

        for (const auto& patch: network.patches())
        {
            auto nearest = patch.axesAt(patch.closestTo(spot)).position;
            isOpen &= nearest.y <= spot.y + 0.05f
                      || distance(levelOf(nearest), levelOf(spot))
                             >= LandingGround::clearance;
        }

        if (isOpen)
            result.add(spot);
    }

    return result;
}

void checkLandingGround()
{
    auto airspace = fieldsWings().airspace;

    for (auto stream:
         {FieldsStream::None, FieldsStream::Rising, FieldsStream::There})
    {
        const auto& network = fieldsNetwork(stream);
        auto begun = Clock::now();
        auto ground = LandingGround {network, airspace};
        auto taken = millisecondsSince(begun);
        auto open = openSpots(network, ground.spots());
        std::printf("  %d spots over %d patches in %.1f ms\n",
                    (int) ground.spots().size(),
                    (int) network.patches().size(),
                    taken);
        check(!ground.spots().empty());
        check(open.size() == ground.spots().size());

        // And of points at all heights, those it calls open are the same.
        auto covered = 0;
        auto asked = Vector<Vec3> {};

        for (const auto& patch: network.patches())
            for (auto edge = 0; edge < patch.edgeCount(-1); ++edge)
                for (auto height: {-0.5f, -0.1f, 0.f, 0.3f})
                    asked.add(patch.axesAt(patch.edges[edge].from).position
                              + Vec3 {0.2f, height, 0.1f});

        auto isOpen = openSpots(network, asked);
        auto next = 0;

        for (const auto& place: asked)
        {
            auto shouldBeOpen = next < isOpen.size() && isOpen[next] == place;
            next += shouldBeOpen;
            covered += !shouldBeOpen;
            check(ground.isOpenSky(place) == shouldBeOpen);
        }

        check(next == isOpen.size());
        check(covered > 0);
    }
}
} // namespace StreamChecks

auto streamComes30 = test("GameStream/bothFlightsMakeItOnceAt30") = []
{ StreamChecks::checkStreamComes(30); };

auto streamComes144 = test("GameStream/bothFlightsMakeItOnceAt144") = []
{ StreamChecks::checkStreamComes(144); };

auto streamLeft = test("GameStream/leftAsItComesItIsThere") = []
{ StreamChecks::checkLeftDuring(); };

auto streamOlder =
    test("GameStream/anOlderSaveHasNone") = [] { StreamChecks::checkOlderSave(); };

auto streamResumed = test("GameStream/whoeverWasInItsWayComesBackBesideIt") = []
{ StreamChecks::checkResumedInItsWay(); };

auto streamWaits = test("GameStream/waitsForWhoeverIsInItsWay") = []
{ StreamChecks::checkWaits(); };

auto streamSpots = test("GameStream/landingSpotsAreThoseOfEveryPatch") = []
{ StreamChecks::checkLandingGround(); };

auto streamLoop30 = test("GameLoop/theWholeBookInOneSittingAt30") = []
{ StreamChecks::checkWholeLoop(30); };

auto streamLoop144 = test("GameLoop/theWholeBookInOneSittingAt144") = []
{ StreamChecks::checkWholeLoop(144); };

auto streamLoopNoPanel = test("GameLoop/withoutThePanelAt30") = []
{ StreamChecks::checkLoopWithoutThePanel(30); };
