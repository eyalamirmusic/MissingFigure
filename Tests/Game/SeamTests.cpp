#include <Game/GameSession.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace SeamChecks
{
constexpr auto roomDepth = 12.f;
constexpr auto roomHalfWidth = 4.f;

// Three bare rooms in a row, with a passage from the front of each to the back of the
// next. The player becomes a lizard on the way through the middle one.
const Vector<PlaceCrossing>& crossings()
{
    static const auto all = Vector<PlaceCrossing> {
        {.path = "a-b",
         .from = {"a", "front"},
         .to = {"b", "back"},
         .vestibule = {{.name = "a-front"}, {.name = "b-back", .height = 1.75f}},
         .isActive = true},
        {.path = "b-c",
         .from = {"b", "front"},
         .to = {"c", "back"},
         .vestibule = {{.name = "b-front", .halfWidth = 0.6f, .hasLeaf = true},
                       {.name = "c-back"}},
         .isActive = true},
        {.path = "c-d", .from = {"c", "front"}, .to = {"d", "back"}}};
    return all;
}

const WorldGraph& graph()
{
    static const auto result = []
    {
        auto rooms = WorldGraph {};
        rooms.add({.places = {{.id = "room.a", .scene = "a", .patches = {""}},
                              {.id = "room.b", .scene = "b", .patches = {""}},
                              {.id = "room.c", .scene = "c", .patches = {""}}},
                   .paths = {{.id = "a-b", .from = "room.a", .to = "room.b"},
                             {.id = "b-c", .from = "room.b", .to = "room.c"}}});
        return rooms;
    }();
    return result;
}

Frame roomFrame(std::string_view name)
{
    auto up = Vec3 {0.f, 1.f, 0.f};

    if (name == "a")
        return {};

    if (name == "b")
        return Frame::at({60.f, 7.f, 25.f}).turnedAbout(up, 1.1f);

    return Frame::at({-70.f, -4.f, 40.f}).turnedAbout(up, -2.3f);
}

class RoomScene final : public GameScene
{
public:
    explicit RoomScene(std::string_view nameToUse)
        : ownName(nameToUse)
        , at(roomFrame(nameToUse))
    {
        auto floor = FloorPatch {};
        floor.id = ownName + ".floor";
        floor.frame = at;
        floor.corners = {{-roomHalfWidth, 0.f},
                         {roomHalfWidth, 0.f},
                         {roomHalfWidth, roomDepth},
                         {-roomHalfWidth, roomDepth}};
        auto ground = SurfaceNetwork {};
        ground.add(floor);

        auto obstacles = Vector<CameraObstacle> {};
        auto addSolid = [&](const Vec3& middle, const Vec3& size)
        {
            auto placed = at.movedTo(at.pointAlong(middle.x, middle.y, middle.z));
            obstacles.add({placed, size});
            addBox(drawnMeshes.staticMesh, placed, size, {});
        };

        addSolid({0.f, -0.1f, roomDepth * 0.5f}, {8.f, 0.2f, roomDepth});
        addSolid({0.f, 1.5f, roomDepth + 0.15f}, {8.f, 3.f, 0.29f});
        addSolid({0.f, 1.5f, -0.15f}, {8.f, 3.f, 0.29f});

        for (const auto& crossing: crossings())
        {
            if (!crossing.isActive)
                continue;

            if (crossing.from.scene == ownName)
                addVestibule(crossing,
                             at.movedTo(at.pointAlong(0.f, 0.f, roomDepth)),
                             floor.id);
            else if (crossing.to.scene == ownName)
                addVestibule(crossing, Vestibule::fromFarDoor(at, 0.f), floor.id);
        }

        check(openVestibules(ground, obstacles));
    }

    std::string_view name() const override { return ownName; }
    void step(const Frame&, float) override { ++steps; }
    Vector<int> bend(float) override { return {}; }
    void addInstances(float, Vector<MeshInstance>& instances) const override
    {
        addVestibuleInstances(instances);
    }
    Vector<BodyLine> people() const override { return {}; }
    void addSounds(const Vec3&, Vector<WorldSound>&) override {}
    Ambience ambience(const Vec3&) const override { return {}; }

    GroundField playerForm() const override
    {
        if (ownName != "b")
            return {};

        return risingBetween(at.pointAlong(0.f, 0.f, 3.f),
                             at.pointAlong(0.f, 0.f, 9.f));
    }

    WalkerPose arrivalAt(std::string_view) const override
    {
        return {ownName + ".floor", {0.f, 8.f}, {0.f, 1.f}};
    }

    int steps = 0;

private:
    std::string ownName;
    Frame at;
};

struct Rooms
{
    Rooms() { eacp::Files::createDirectories(folder.path()); }

    GameWorld world()
    {
        opened.clear();
        auto open = [this](std::string_view name, const Journey&)
        {
            auto* room = new RoomScene {name};
            opened.add(room);
            return OwningPointer<GameScene> {room};
        };
        return {.graph = &graph(), .crossings = crossings(), .openScene = open};
    }

    GameOptions options() const { return {.save = folder.path() / "rooms.json"}; }

    eacp::TemporaryFile folder;

    // Of the last session.
    Vector<RoomScene*> opened;
};

// To the left of a crossing's near door and onward from it.
struct Stop
{
    std::string path;
    Vec2 at;
};

Vec2 placeBy(const GameSession& game, const std::string& path, const Vec3& world)
{
    auto local = game.scene().vestibule(path).pointToLocal(world);
    return {-local.x, -local.z};
}

Vec2 feetBy(const GameSession& game, const std::string& path)
{
    return placeBy(game, path, game.player().walker().frame().position);
}

void walkToward(GameSession& game, const Stop& stop, float seconds)
{
    auto way = stop.at - feetBy(game, stop.path);
    const auto& at = game.scene().vestibule(stop.path);
    auto wanted = normalize(at.right() * -way.x + at.forward * way.y);
    const auto& heading = game.player().heading();
    auto turn =
        std::atan2(-dot(wanted, heading.right()), dot(wanted, heading.forward));
    auto most = 2.4f * seconds;
    game.look({std::clamp(turn, -most, most), 0.f});
    game.step({.move = {0.f, 1.f}}, seconds);
}

struct Extent
{
    float low = 1.e6f;
    float high = -1.e6f;
};

// How far the drawn player is below and above their feet.
Extent drawnExtent(GameSession& game)
{
    game.bendMeshes(1.f);
    auto feet = game.player().walker().frame();
    auto result = Extent {};
    const auto& meshes = game.player().meshes().dynamicMeshes;

    for (const auto& each: game.player().instances(1.f))
    {
        for (const auto& vertex: meshes[each.meshIndex].vertices)
        {
            auto world = each.transform.pointToWorld(vertex.position);
            auto height = dot(world - feet.position, feet.up);
            result.low = std::min(result.low, height);
            result.high = std::max(result.high, height);
        }
    }

    return result;
}

struct Walk
{
    Walk(GameSession& gameToWalk, float rate)
        : game(gameToWalk)
        , seconds(1.f / rate)
        , form(game.player().playerForm())
        , shown(game.shownScene())
    {
    }

    bool isInPassage() const
    {
        return Vestibule::isInside(game.player().walker().patchId());
    }

    void to(const Stop& stop)
    {
        while (distance(feetBy(game, stop.path), stop.at) > 0.3f && steps < limit)
        {
            ++steps;
            auto feetBefore = feetBy(game, stop.path);
            auto eyeBefore = placeBy(
                game, stop.path, game.player().cameraView(1.f).frame.position);
            auto wasInside = isInPassage();
            walkToward(game, stop, seconds);

            // The same numbers in both places, so a jump would show.
            auto feet = feetBy(game, stop.path);
            auto eye = placeBy(
                game, stop.path, game.player().cameraView(1.f).frame.position);
            farthest = std::max(farthest, distance(feetBefore, feet) / seconds);
            farthestEye = std::max(farthestEye, distance(eyeBefore, eye) / seconds);

            auto now = game.player().playerForm();
            auto changed = std::abs(now - form);
            fastestChange = std::max(fastestChange, changed / seconds);

            if (wasInside && isInPassage())
                changedInside = std::max(changedInside, changed);

            form = now;

            if (game.shownScene() != shown)
                ++swaps;

            shown = game.shownScene();

            if (isInPassage() && steps % 4 == 0)
            {
                auto drawn = drawnExtent(game);

                if (drawn.high > drawn.low)
                {
                    lowest = std::min(lowest, drawn.low);
                    highest = std::max(highest, drawn.high);
                }
            }
        }
    }

    static constexpr auto limit = 40000;

    GameSession& game;
    float seconds;
    float form;
    int shown;
    int steps = 0;
    int swaps = 0;
    float farthest = 0.f;
    float farthestEye = 0.f;
    float fastestChange = 0.f;
    float changedInside = 0.f;
    float lowest = 0.f;
    float highest = 0.f;
};

const Vector<Stop>& passage(const std::string& path)
{
    static const auto first = Vector<Stop> {{"a-b", {0.f, 0.4f}},
                                            {"a-b", {0.f, 2.4f}},
                                            {"a-b", {4.2f, 2.4f}},
                                            {"a-b", {4.2f, 4.4f}},
                                            {"a-b", {4.2f, 6.3f}}};
    static const auto second = Vector<Stop> {{"b-c", {0.f, -1.2f}},
                                             {"b-c", {0.f, 0.4f}},
                                             {"b-c", {0.f, 2.4f}},
                                             {"b-c", {4.2f, 2.4f}},
                                             {"b-c", {4.2f, 4.4f}},
                                             {"b-c", {4.2f, 8.f}}};
    return path == "a-b" ? first : second;
}

void onward(Walk& walk, const std::string& path)
{
    for (const auto& stop: passage(path))
        walk.to(stop);
}

void back(Walk& walk, const std::string& path)
{
    const auto& stops = passage(path);

    for (auto index = stops.size() - 1; index >= 0; --index)
        walk.to(stops[index]);
}

void checkThereAndBack(float rate)
{
    auto rooms = Rooms {};
    auto game = GameSession {rooms.options(), rooms.world()};
    check(game.sceneCount() == 3);
    check(game.scene().name() == "a");

    auto walk = Walk {game, rate};
    const auto& opened = rooms.opened;

    onward(walk, "a-b");
    check(game.scene().name() == "b");
    check(walk.form == 0.f);
    check(opened[0]->steps > 0 && opened[1]->steps > 0);
    check(opened[2]->steps == 0);

    auto inA = opened[0]->steps;
    walk.to({"b-c", {0.f, -1.2f}});
    check(opened[0]->steps == inA);
    check(walk.form == 1.f);

    onward(walk, "b-c");
    check(game.scene().name() == "c");
    check(walk.form == 1.f);
    check(game.journey().record().stand.form == PlayerForm::Lizard);
    check(game.journey().place().id == "room.c");

    back(walk, "b-c");
    walk.to({"b-c", {0.f, -1.2f}});
    check(game.scene().name() == "b");
    walk.to({"a-b", {4.2f, 6.3f}});
    back(walk, "a-b");
    walk.to({"a-b", {0.f, -2.f}});

    check(walk.steps < Walk::limit);
    check(game.scene().name() == "a");
    check(walk.form == 0.f);
    check(game.journey().record().stand.form == PlayerForm::Person);
    check(walk.swaps == 4);

    check(walk.changedInside == 0.f);
    check(walk.farthest < 2.f);
    check(walk.farthestEye < 11.f);
    check(walk.fastestChange < 2.f / 4.2f);

    // Nothing of the body is drawn towards the other place's floor.
    check(walk.lowest > -0.1f);
    check(walk.highest < 2.f);
}
} // namespace SeamChecks

using namespace SeamChecks;

auto seamsAt30 =
    test("Game/threePlacesThereAndBackAt30") = [] { checkThereAndBack(30.f); };

auto seamsAt144 =
    test("Game/threePlacesThereAndBackAt144") = [] { checkThereAndBack(144.f); };

auto seamsResume = test("Game/formIsSavedWithThePlace") = []
{
    auto rooms = Rooms {};

    {
        auto game = GameSession {rooms.options(), rooms.world()};
        auto walk = Walk {game, 60.f};
        onward(walk, "a-b");
        onward(walk, "b-c");
        check(game.save());
    }

    {
        auto game = GameSession {rooms.options(), rooms.world()};
        check(game.scene().name() == "c");
        check(game.player().playerForm() == 1.f);

        // It is behind and above an animal, not a person.
        auto feet = game.player().walker().frame();
        auto eye = game.cameraView(1.f).frame.position;
        check(distance(eye, feet.position) < 3.f);
        check(dot(eye - feet.position, feet.up) > 0.2f);

        // Into the passage, and saved there.
        auto walk = Walk {game, 60.f};
        walk.to({"b-c", {4.2f, 4.4f}});
        walk.to({"b-c", {4.2f, 2.4f}});
        check(walk.isInPassage());
        check(game.save());
    }

    auto game = GameSession {rooms.options(), rooms.world()};
    check(Vestibule::isInside(game.player().walker().patchId()));
    check(game.player().playerForm() == 1.f);

    auto walk = Walk {game, 60.f};
    walk.to({"b-c", {0.f, 2.4f}});
    walk.to({"b-c", {0.f, -1.2f}});
    check(game.scene().name() == "b");
    check(walk.form == 1.f);
    check(walk.steps < Walk::limit);
};

auto seamsPerson = test("Game/bookBeginsWithAPersonInIt") = []
{
    auto game = GameSession {};
    check(game.player().playerForm() == 0.f);
};
