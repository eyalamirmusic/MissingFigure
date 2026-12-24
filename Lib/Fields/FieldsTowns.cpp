#include "FieldsTowns.h"

#include "TownLandmarks.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace MissingFigure
{
namespace
{
constexpr auto pavingHeight = 0.15f;
constexpr auto quayFoot = -2.f;

Vector<Vec3> ringAt(const Vector<Vec2>& places, float height)
{
    auto ring = Vector<Vec3> {};

    for (const auto& place: places)
        ring.add({place.x, height, place.y});

    return ring;
}

// Where a way over the ground first comes to the crest of a dike.
std::optional<Vec3>
    crestAhead(const Vector<RiverDike>& dikes, const Vec2& from, const Vec2& way)
{
    auto side = Vec2 {-way.y, way.x};
    auto nearest = std::optional<Vec3> {};
    auto reach = 1.e6f;

    for (auto index = 0; index + 1 < dikes.size(); ++index)
    {
        auto a = dikes[index].crestNear - from;
        auto b = dikes[index + 1].crestNear - from;
        auto overA = dot(side, a);
        auto overB = dot(side, b);

        if (overA * overB > 0.f || overA == overB)
            continue;

        auto t = overA / (overA - overB);
        auto place = a + (b - a) * t;
        auto ahead = dot(way, place);

        if (ahead > 0.f && ahead < reach)
        {
            reach = ahead;
            auto height =
                std::lerp(dikes[index].height, dikes[index + 1].height, t);
            nearest = Vec3 {from.x + place.x, height, from.y + place.y};
        }
    }

    return nearest;
}

struct TownBridge
{
    Vec2 from;

    // On the crest of a dike.
    Vec3 to;
    float width = 3.4f;
    int spans = 7;

    // Over the straight way between its ends, for boats.
    float rise = 1.f;
};

TownBridge longBridge()
{
    auto from = FieldsLayout::bridgeTownEnd;
    auto way = normalize(FieldsLayout::bridgeLandEnd - from);
    auto end = crestAhead(fieldsLayout().outerDike, from, way);
    const auto& land = FieldsLayout::bridgeLandEnd;
    return {from, end.value_or(Vec3 {land.x, 0.f, land.y}), 3.4f, 8, 1.3f};
}

TownBridge shortBridge()
{
    constexpr auto from = fieldsPlan(87.5f, -105.3f);
    constexpr auto toward = fieldsPlan(75.5f, -108.f);
    auto way = normalize(toward - from);
    auto end = crestAhead(fieldsLayout().innerDike, from, way);
    return {from, end.value_or(Vec3 {toward.x, 0.f, toward.y}), 2.8f, 3, 0.45f};
}

class TownPlanner
{
public:
    TownMesh build()
    {
        addQuay();
        addTownWall();
        addHouses();
        addChurch();
        addBridge(longBridge());
        addBridge(shortBridge());
        addMillAndFarms();
        addVessels();
        addTrees();
        return std::move(mesh);
    }

private:
    // From one corner of the island along its edge, the town to the left.
    static TownPlot edge(int corner)
    {
        const auto& island = fieldsLayout().townIsland;
        return TownPlot::between(island[corner],
                                 island[(corner + 1) % island.size()]);
    }

    static float edgeLength(int corner)
    {
        const auto& island = fieldsLayout().townIsland;
        return length(island[(corner + 1) % island.size()] - island[corner]);
    }

    void addPlatform(const Vector<Vec2>& outline)
    {
        mesh.addWalls(
            ringAt(outline, quayFoot), ringAt(outline, 0.f), TownInks::quayWall);
        mesh.addWalls(
            ringAt(outline, 0.f), ringAt(outline, pavingHeight), TownInks::coping);
        mesh.addFace(
            ringAt(outline, pavingHeight), {0.f, 1.f, 0.f}, TownInks::paving);
    }

    void addQuay()
    {
        mesh.startObject();
        addPlatform(fieldsLayout().townIsland);

        // The tower stands past the island's edge, on a terrace of its own.
        const auto& tower = FieldsLayout::churchTower;
        addPlatform({tower + Vec2 {-7.6f, 0.3f},
                     tower + Vec2 {4.4f, 0.3f},
                     tower + Vec2 {4.4f, -3.4f},
                     tower + Vec2 {2.6f, -5.2f},
                     tower + Vec2 {-5.8f, -5.2f},
                     tower + Vec2 {-7.6f, -3.4f}});

        // Down to the boats.
        for (auto [corner, start]: {std::pair {0, 17.f}, {5, 9.f}})
        {
            mesh.startObject();
            auto plot = edge(corner);

            for (auto step = 0; step < 3; ++step)
                mesh.addBox(plot.movedBy(start, -0.45f * (float) step),
                            {0.f, -0.45f, quayFoot},
                            {2.2f, 0.f, -0.05f - 0.2f * (float) step},
                            TownInks::coping);
        }

        mesh.startObject();

        for (auto corner: {0, 5})
            for (auto along = 2.f; along < edgeLength(corner) - 1.f; along += 3.1f)
                mesh.addRound(edge(corner).at(along, 0.55f, 0.f),
                              {{0.16f, 0.1f},
                               {0.14f, 0.6f},
                               {0.23f, 0.66f},
                               {0.2f, 0.8f}},
                              6,
                              TownInks::timber,
                              false);
    }

    void addWallPiece(int corner, float from, float to)
    {
        auto plot = edge(corner);
        mesh.startObject();
        mesh.addBox(plot, {from, 0.2f, 0.f}, {to, 0.65f, 1.5f}, TownInks::brick);
        mesh.addBox(
            plot, {from, 0.12f, 1.5f}, {to, 0.73f, 1.66f}, TownInks::coping);
    }

    // Round, under a pointed hat, where the wall turns.
    void addTurret(int corner)
    {
        const auto& island = fieldsLayout().townIsland;
        auto before = edge((corner + island.size() - 1) % island.size());
        auto after = edge(corner);
        auto inward =
            normalize(before.direction(0.f, 1.f) + after.direction(0.f, 1.f));
        auto foot = after.at(0.f, 0.f, 0.f) + inward * 2.2f;

        mesh.startObject();
        mesh.addRound(foot,
                      {{1.75f, -0.1f}, {1.65f, 4.6f}},
                      14,
                      TownInks::brick);
        mesh.addRound(foot,
                      {{1.72f, 4.4f}, {1.95f, 4.6f}, {1.95f, 5.2f}},
                      14,
                      TownInks::coping,
                      false);

        for (auto quarter = 0; quarter < 4; ++quarter)
        {
            auto turn = after.turnedBy(45.f + 90.f * (float) quarter);
            auto face = TownWallFace {foot + turn.direction(1.7f, 0.f),
                                      turn.direction(0.f, 1.f),
                                      turn.direction(1.f, 0.f)};
            addTownWindow(mesh, face, 0.f, 2.6f, {0.45f, 0.95f}, true);
        }

        mesh.startObject();
        mesh.addRound(foot,
                      {{2.15f, 5.15f}, {1.f, 7.f}, {0.03f, 9.4f}},
                      14,
                      TownInks::slate);
    }

    // Around the back, where there is no quay to moor at.
    void addTownWall()
    {
        addWallPiece(1, 0.3f, edgeLength(1) - 2.f);
        addWallPiece(2, 2.f, 15.6f);
        addWallPiece(3, 15.8f, 24.8f);
        addWallPiece(4, 2.f, edgeLength(4) - 2.f);
        addTurret(2);
        addTurret(5);
    }

    void addHouses()
    {
        // Two and five on the quay, with an open place before the church between.
        addTownRow(mesh,
                   edge(0).movedBy(3.6f, 4.f),
                   {.length = 10.4f, .count = 2, .depth = 7.f, .seed = 3});
        addTownRow(mesh,
                   edge(0).movedBy(19.4f, 4.f),
                   {.length = 21.f, .count = 4, .depth = 6.8f, .seed = 11});
        addTownRow(mesh,
                   edge(2).movedBy(4.6f, 3.4f),
                   {.length = 10.4f, .count = 2, .depth = 6.4f, .seed = 7});
        addTownRow(mesh,
                   edge(4).movedBy(9.f, 3.2f),
                   {.length = 19.6f, .count = 4, .depth = 6.2f, .seed = 5});

        auto beside = churchPlot().movedBy(5.f, 9.9f).turnedBy(-90.f);
        addTownHouse(mesh,
                     beside.movedBy(-2.7f, 0.f),
                     {.width = 5.4f,
                      .depth = 6.f,
                      .eaves = 4.9f,
                      .ridge = 7.6f,
                      .gable = TownGable::Spout,
                      .walls = TownInks::brick,
                      .roof = TownInks::tiles,
                      .seed = 77,
                      .isOpenLeft = true,
                      .isOpenRight = true});
    }

    static TownPlot churchPlot()
    {
        return TownPlot::between(FieldsLayout::churchTower,
                                 FieldsLayout::churchApse);
    }

    void addChurch()
    {
        auto reach = length(FieldsLayout::churchApse - FieldsLayout::churchTower);
        addTownChurch(mesh,
                      churchPlot(),
                      {.length = reach, .spireHeight = FieldsLayout::spireHeight});
    }

    // Timber, on trestles, from the paving up to the road on a dike.
    void addBridge(const TownBridge& bridge)
    {
        constexpr auto pieces = 24;
        auto end = Vec2 {bridge.to.x, bridge.to.z};
        auto plot = TownPlot::between(bridge.from, end);
        auto reach = length(end - bridge.from);
        auto half = bridge.width * 0.5f;
        auto waterside = -0.6f;

        auto topAt = [&](float along)
        {
            auto t = std::clamp(along / reach, 0.f, 1.f);
            return std::lerp(pavingHeight, bridge.to.y, t) + 0.05f
                   + bridge.rise * 4.f * t * (1.f - t);
        };

        auto start = -0.6f;
        auto whole = reach + 1.2f;
        mesh.startObject();

        for (auto piece = 0; piece < pieces; ++piece)
        {
            auto from = start + whole * (float) piece / (float) pieces;
            auto to = start + whole * (float) (piece + 1) / (float) pieces;
            mesh.addSlab({plot.at(from, -half, topAt(from)),
                          plot.at(to, -half, topAt(to)),
                          plot.at(to, half, topAt(to)),
                          plot.at(from, half, topAt(from))},
                         {0.f, -0.32f, 0.f},
                         TownInks::paving);
        }

        mesh.startObject();
        auto posts = std::max(4, (int) std::lround(reach / 2.4f));

        for (auto side: {-1.f, 1.f})
            for (auto post = 0; post <= posts; ++post)
            {
                auto along = reach * (float) post / (float) posts;
                auto next = reach * (float) (post + 1) / (float) posts;
                auto aside = (half - 0.1f) * side;
                auto foot = plot.at(along, aside, topAt(along));
                mesh.addBeam(foot,
                             foot + Vec3 {0.f, 1.05f, 0.f},
                             0.13f,
                             TownInks::timber);

                if (post < posts)
                    for (auto height: {0.55f, 1.05f})
                        mesh.addBeam(plot.at(along, aside, topAt(along) + height),
                                     plot.at(next, aside, topAt(next) + height),
                                     0.11f,
                                     TownInks::timber);
            }

        mesh.startObject();

        for (auto span = 1; span < bridge.spans; ++span)
        {
            auto along = reach * (float) span / (float) bridge.spans;
            auto top = topAt(along) - 0.3f;

            for (auto aside: {-half + 0.2f, 0.f, half - 0.2f})
                mesh.addBeam(plot.at(along, aside * 1.25f, quayFoot),
                             plot.at(along, aside, top),
                             0.3f,
                             TownInks::tarred);

            mesh.addBox(plot,
                        {along - 0.18f, -half - 0.1f, top - 0.25f},
                        {along + 0.18f, half + 0.1f, top},
                        TownInks::tarred);

            if (top > waterside + 1.4f)
                mesh.addBeam(plot.at(along, -half * 1.1f, waterside + 0.2f),
                             plot.at(along, half, top - 0.2f),
                             0.14f,
                             TownInks::tarred);
        }
    }

    void addMillAndFarms()
    {
        // The sails look most of the way toward the print's eye.
        constexpr auto wind = Vec2 {-0.28f, 0.96f};
        addTownMill(mesh,
                    {FieldsLayout::mill, normalize(wind)},
                    {.radius = FieldsLayout::millRadius,
                     .height = FieldsLayout::millHeight});

        for (const auto& stead: fieldsFarmsteads())
            addTownFarm(mesh, stead.plot, stead.farm);
    }

    void addVessels()
    {
        const auto& layout = fieldsLayout();

        auto afloat = [&](TownPlot plot)
        {
            plot.ground = layout.waterHeightAt(plot.origin);
            return plot;
        };

        addTownBoat(mesh, afloat(edge(0).movedBy(9.f, -3.1f)), {.length = 11.f});
        addTownBoat(mesh, afloat(edge(0).movedBy(31.f, -3.3f)), {.length = 12.5f});
        addTownBoat(mesh,
                    afloat(edge(5).movedBy(8.f, -3.1f).turnedBy(180.f)),
                    {.length = 9.5f});
        addTownBoat(mesh,
                    afloat(edge(1).movedBy(8.f, -3.f)),
                    {.length = 10.f});

        // The tug and what it tows, on their way north.
        constexpr auto tug = Vec2 {142.f, -237.f};
        constexpr auto last = Vec2 {148.f, -166.f};
        constexpr auto vessels = 4;
        auto train = TownPlot::between(tug, last);
        auto pitch = length(last - tug) / (float) (vessels - 1);
        mesh.startObject();

        for (auto vessel = 0; vessel < vessels; ++vessel)
        {
            auto isTug = vessel == 0;
            auto place =
                afloat(train.movedBy(pitch * (float) vessel, 0.f).turnedBy(180.f));
            addTownBoat(mesh,
                        place,
                        {.length = isTug ? 12.f : 15.f,
                         .kind = isTug ? TownBoatKind::Tug : TownBoatKind::Barge});

            if (!isTug)
                mesh.addBeam(place.at(7.3f, 0.f, 1.f),
                             place.at(pitch - (vessel == 1 ? 5.8f : 7.3f), 0.f, 1.f),
                             0.09f,
                             TownInks::timber);
        }
    }

    void addTreeAt(const Vec2& place, float height, bool isPoplar)
    {
        auto ground = fieldsLayout().heightAt(place);
        addTownTree(mesh, {place.x, ground, place.y}, {height, isPoplar});
    }

    void addTrees()
    {
        auto addOn =
            [&](const TownPlot& plot, float ahead, float aside, float height)
        {
            auto place = plot.at(ahead, aside, 0.f);
            addTreeAt({place.x, place.z}, height, false);
        };

        addOn(edge(0), 42.6f, 4.4f, 6.f);
        addOn(edge(5), 4.6f, 3.6f, 6.2f);
        addOn(edge(1), 7.6f, 3.6f, 6.6f);

        // Three poplars past the mill, clear of the land that is walked on.
        for (auto tree = 0; tree < 3; ++tree)
            addTreeAt(Vec2 {80.f, -130.f} + Vec2 {3.f, -3.2f} * (float) tree,
                      11.f + (float) (tree % 2) * 1.6f,
                      true);

        // And in a row on the land behind the long bridge.
        auto landing = longBridge().to;
        const auto& dikes = fieldsLayout().outerDike;

        for (auto tree = 0; tree < 5; ++tree)
        {
            auto z = landing.z + 14.f + 6.f * (float) tree;
            auto dike = std::find_if(dikes.begin(),
                                     dikes.end() - 1,
                                     [&](const RiverDike& candidate)
                                     { return candidate.foot.y < z; });
            addTreeAt({dike->foot.x + 5.f, z},
                      12.f + 2.f * fieldsRandom(tree, 2, 5),
                      true);
        }
    }

    TownMesh mesh;
};

CameraView cameraBetween(const Vec3& eye, const Vec3& target, float fov, float near)
{
    auto forward = normalize(target - eye);
    auto right = normalize(cross(forward, {0.f, 1.f, 0.f}));
    auto camera = CameraView {};
    camera.frame.position = eye;
    camera.frame.forward = forward;
    camera.frame.up = cross(right, forward);
    camera.verticalFov = radians(fov);
    camera.nearPlane = near;
    camera.farPlane = FieldsLayout::farPlane;
    return camera;
}
} // namespace

TownMesh buildFieldsTown()
{
    return TownPlanner {}.build();
}

Vector<Vec3> fieldsBridgeLandings()
{
    return {longBridge().to, shortBridge().to};
}

Vector<FieldsFarmstead> fieldsFarmsteads()
{
    // Between the canal's dike and the fence around the land that is walked on.
    auto barn = FieldsFarmstead {};
    barn.plot = {{58.4f, -110.6f}, normalize(Vec2 {0.735f, -0.68f}), 0.f};
    barn.farm = {{4.f, 3.f}, 3.3f, 6.9f, TownInks::brick, TownInks::thatch, true};

    // FieldsGround leaves its floor open just around these walls.
    auto cottage = FieldsFarmstead {};
    auto turn = radians(100.f);
    cottage.plot = {
        fieldsPlan(61.5f, -121.f), {std::cos(turn), -std::sin(turn)}, 0.f};
    cottage.farm.half = fieldsPlan(5.5f, 2.6f) * 0.5f;
    cottage.farm.ridge = fieldsPlan(4.6f);

    for (auto* stead: {&barn, &cottage})
        stead->plot.ground = fieldsLayout().heightAt(stead->plot.origin);

    return {barn, cottage};
}

CameraView fieldsTownCamera(bool isNight)
{
    const auto& dikes = fieldsLayout().innerDike;
    auto dike = std::find_if(dikes.begin(),
                             dikes.end() - 1,
                             [](const RiverDike& candidate)
                             { return candidate.waterside.y < fieldsPlan(-52.f); });
    auto side = isNight ? 1.f : -1.f;
    auto place = (dike->crestNear + dike->crestFar) * 0.5f;
    return cameraBetween({place.x * side, dike->height + 1.7f, place.y},
                         {112.f * side, 6.f, -118.f},
                         34.f,
                         FieldsLayout::closestNearPlane);
}

CameraView fieldsTownFlightCamera()
{
    return cameraBetween({-70.f, 30.f, -70.f}, {-120.f, 3.f, -121.f}, 50.f, 1.f);
}
} // namespace MissingFigure
