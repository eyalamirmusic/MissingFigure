#include "GameWalk.h"

#include <Canal/PlayableCanal.h>
#include <DeskPlace/DeskSite.h>
#include <Fields/FieldsCrossing.h>
#include <Game/FieldsScene.h>
#include <Journey/JourneyFile.h>
#include <Relativity/PlayableRelativity.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
template <typename Item>
Vector<Item> reversed(const Vector<Item>& items)
{
    auto result = Vector<Item> {};

    for (auto index = items.size() - 1; index >= 0; --index)
        result.add(items[index]);

    return result;
}

// Out of the court; every passage turns to the left and then onward again. The ways to
// the doors end in them, so a stop in front would be a walk back.
const Vector<Vec2>& outOfTheCourt()
{
    static const auto stops = Vector<Vec2> {
        {0.f, 0.4f}, {0.f, 2.4f}, {4.2f, 2.4f}, {4.2f, 4.4f}, {4.2f, 6.f}};
    return stops;
}

// And along the canal, until the camera is out of the door too.
Vector<Vec2> outAlongTheCanal()
{
    auto stops = outOfTheCourt();
    stops.add({10.f, 6.f});
    return stops;
}

// Down the stair, over the page, off it and along the desk.
Vector<RouteStop> overTheDesk()
{
    constexpr auto farEnough = 3;

    auto result = Vector<RouteStop> {};
    auto onDesk = 0;

    for (const auto& stop: deskSite().walkOut)
    {
        result.add(stop);

        if (stop.patch == "desk" && ++onDesk == farEnough)
            break;
    }

    return result;
}

JourneyStand onTheDesk()
{
    auto route = reversed(overTheDesk());
    auto way = normalize(route[1].position - route[0].position);
    return {.place = "desk.page",
            .pose = {route[0].patch, route[0].position, way},
            .form = PlayerForm::Lizard};
}

// Over the page to the end of its margin.
Vector<RouteStop> alongTheMargin()
{
    const auto& back = deskSite().walkBack;
    return {back[1], back[0]};
}

JourneyStand beforeTheMargin()
{
    const auto& start = deskSite().walkBack[1];
    return {.place = "desk.page",
            .pose = {start.patch, start.position, {0.f, 1.f}},
            .form = PlayerForm::Lizard};
}

// Away from the page on the shore, and round to look back at its door.
Vector<Vec2> outOfThePage()
{
    auto stops = outOfTheCourt();
    stops.add({4.2f, 11.5f});
    stops.add({4.2f, 8.f});
    return stops;
}

// From the middle of the mill yard to the back of its shed.
Vector<RouteStop> intoTheShed()
{
    const auto tour = canalShedTour();
    return {tour[12], tour[6], tour[7], tour[8]};
}

JourneyStand inTheMillYard()
{
    auto route = intoTheShed();
    auto way = normalize(route[1].position - route[0].position);
    return {.place = "canal.mill",
            .pose = {route[0].patch, route[0].position, way}};
}

// Across the barn's yard and through the gate.
Vector<Vec2> outOfTheBarn()
{
    auto stops = outOfTheCourt();
    stops.back().y = 7.6f;
    return stops;
}

// From the land before the barn to its gate.
Vector<RouteStop> toTheBarn()
{
    constexpr auto away = 11.f;
    auto gate = fieldsArrival();
    return fieldsRoute({gate.pointAlong(-4.f, 0.f, away), gate.position});
}

JourneyStand beforeTheBarn()
{
    auto route = toTheBarn();
    auto way = normalize(route.back().position - route[0].position);
    return {.place = "fields.land",
            .pose = {route[0].patch, route[0].position, way}};
}

// From the gate over the fields, up onto the day dike and a little way along it.
Vector<RouteStop> upTheDike()
{
    constexpr auto farEnough = 6;

    auto result = Vector<RouteStop> {};
    auto onDike = 0;

    for (const auto& stop: fieldsTour())
    {
        result.add(stop);

        if (stop.patch.starts_with("fields.dike.") && ++onDike == farEnough)
            break;
    }

    return result;
}

// A few steps from the line that is flown from.
JourneyStand beforeTheRidge()
{
    auto top = fieldsTakeOff();
    return {.place = "fields.land",
            .pose = fieldsPose(top.movedTo(top.pointAlong(0.f, 0.f, -5.f)))};
}

bool hasWholeStream(const GameSession& game)
{
    const auto* fields = dynamic_cast<const FieldsScene*>(&game.scene());
    return fields != nullptr && fields->groundStream() == FieldsStream::There;
}
} // namespace

const Vector<GameWalk>& gameWalks()
{
    static const auto walks = Vector<GameWalk> {
        {.name = "court-to-canal",
         .description = "The game, from its beginning through the low door",
         .before = walkTo("exit.mill"),
         .passage = {"low-door", outAlongTheCanal()}},
        {.name = "court-to-desk",
         .description =
             "The game, from its beginning through the book onto the desk",
         .before = walkTo("exit.book.door"),
         .passage = {"book-landing", outOfTheCourt()},
         .after = overTheDesk()},
        {.name = "desk-to-court",
         .description = "The game, from the desk back up through the book",
         .start = onTheDesk(),
         .before = reversed(overTheDesk()),
         .passage = {"book-landing", reversed(outOfTheCourt())},
         .after = reversed(walkTo("exit.book.door"))},
        {.name = "desk-to-canal",
         .description = "The game, off the page's margin onto the canal's shore",
         .start = beforeTheMargin(),
         .before = alongTheMargin(),
         .passage = {"margin-shore", outOfThePage()}},
        {.name = "canal-to-fields",
         .description = "The game, from the mill yard into the fields of the day",
         .start = inTheMillYard(),
         .before = intoTheShed(),
         .passage = {"field-shed", outOfTheBarn()},
         .after = upTheDike()},
        {.name = "fields-to-canal",
         .description = "The game, from the fields back into the mill yard",
         .start = beforeTheBarn(),
         .before = toTheBarn(),
         .passage = {"field-shed", reversed(outOfTheBarn())},
         .after = reversed(intoTheShed())},
        {.name = "fields-flight",
         .description =
             "The game, off the ridge, through both flights and home to the canal "
             "by the stream they make",
         .start = beforeTheRidge(),
         .flights = {fieldsCrossingFlight()},
         .homeward = fieldsWayByTheBank(),
         .passage = {"field-shed", reversed(outOfTheBarn())},
         .after = reversed(intoTheShed())}};
    return walks;
}

const GameWalk* findGameWalk(std::string_view name)
{
    const auto& walks = gameWalks();
    auto index =
        walks.getIndexIf([&](const GameWalk& walk) { return walk.name == name; });
    return index >= 0 ? &walks[index] : nullptr;
}

OwningPointer<GameSession> openGame(const GameWalk& walk,
                                    const eacp::FilePath& folder)
{
    if (!walk.start)
        return OwningPointer<GameSession> {new GameSession};

    // A session begins elsewhere only from a save.
    auto save = folder / "walk.json";

    auto record = JourneyRecord {};
    record.stand = *walk.start;
    record.safeStand = *walk.start;
    saveJourney(Journey {worldGraph(), record}, save);

    return OwningPointer<GameSession> {new GameSession {{.save = save}}};
}

GameWalker::GameWalker(GameSession& gameToPlay, const GameWalk& walkToTake)
    : game(gameToPlay)
    , passage(walkToTake.passage)
    , pilot(walkToTake.flights)
    , homeward(walkToTake.homeward)
    , before(walkToTake.before)
    , after(walkToTake.after)
{
}

void GameWalker::step(float seconds)
{
    auto input = nextInput(seconds);
    game.step(input, seconds);
    game.update(seconds);
}

PlayerInput GameWalker::nextInput(float seconds)
{
    if (leg == Leg::Flights)
    {
        auto input = pilot.input(game.player());

        if (!pilot.isDone())
            return input;

        if (!homeward.empty())
        {
            if (!hasWholeStream(game))
                return {};

            auto points = Vector<Vec3> {game.player().playerFrame().position};

            for (const auto& point: homeward)
                points.add(point);

            before = GuidedWalk {fieldsRoute(points, FieldsStream::There)};
        }

        leg = Leg::Before;
    }

    return {.move = nextMove(seconds)};
}

Vec2 GameWalker::nextMove(float seconds)
{
    if (leg == Leg::Before)
    {
        auto move = before.move(game.player());

        if (!before.isDone())
            return move;

        leg = Leg::Passage;
    }

    if (leg == Leg::Passage)
    {
        auto move = moveThroughPassage(seconds);

        if (nextStop < passage.stops.size())
            return move;

        leg = Leg::After;
    }

    return after.isDone() ? Vec2 {} : after.move(game.player());
}

// Holding only forward and looking round the corners, as a player does.
Vec2 GameWalker::moveThroughPassage(float seconds)
{
    constexpr auto reachedWithin = 0.2f;
    constexpr auto turnPerSecond = 2.4f;

    const auto& door = game.scene().vestibule(passage.path);
    auto feet = door.pointToLocal(game.player().walker().frame().position);
    auto here = Vec2 {-feet.x, -feet.z};

    while (nextStop < passage.stops.size()
           && distance(passage.stops[nextStop], here) <= reachedWithin)
        ++nextStop;

    if (nextStop == passage.stops.size())
        return {};

    auto way = passage.stops[nextStop] - here;
    auto wanted = normalize(door.right() * -way.x + door.forward * way.y);
    const auto& heading = game.player().heading();
    auto toLeft =
        std::atan2(-dot(wanted, heading.right()), dot(wanted, heading.forward));
    auto most = turnPerSecond * seconds;
    game.look({std::clamp(toLeft, -most, most), 0.f});
    return {0.f, 1.f};
}
} // namespace MissingFigure
