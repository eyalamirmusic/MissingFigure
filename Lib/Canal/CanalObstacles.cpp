#include "CanalParts.h"
#include "PlayableCanal.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
constexpr auto deep = bed;
constexpr auto south = -18.5f;

class ObstacleList
{
public:
    void add(const Range& x, const Range& y, const Range& d)
    {
        obstacles.add({Frame::at(at(x.middle(), y.middle(), d.middle())),
                       {x.length(), y.length(), d.length()}});
    }

    void addFlight(const Frame& foot,
                   float run,
                   float riseOfStep,
                   float width,
                   int stepCount)
    {
        auto patch = StairPatch {};
        patch.foot = foot;
        patch.stair.run = run;
        patch.stair.rise = riseOfStep;
        patch.stair.width = width;
        patch.stair.stepCount = stepCount;
        addObstacle(obstacles, patch);
    }

    // Up to the eaves, then in steps under the roof. The ridge runs along x or d.
    void addBuilding(const Range& x, const Range& d, float eaves, bool ridgeAlongX)
    {
        constexpr auto proud = 0.1f;
        constexpr auto layers = 4;

        auto widened = [](const Range& range, float by)
        { return Range {range.from - by, range.to + by}; };

        add(widened(x, proud), {deep, eaves}, widened(d, proud));

        auto width = ridgeAlongX ? d.length() : x.length();
        auto height = width * 0.5f * 1.31f;

        for (auto layer = 0; layer < layers; ++layer)
        {
            auto low = (float) layer / (float) layers;
            auto high = (float) (layer + 1) / (float) layers;
            auto in = width * 0.5f * low - 0.35f;
            auto y = Range {eaves + height * low, eaves + height * high};

            if (ridgeAlongX)
                add(widened(x, proud), y, widened(d, -in));
            else
                add(widened(x, -in), y, widened(d, proud));
        }
    }

    Vector<CameraObstacle> obstacles;
};

void addNearSide(ObstacleList& list)
{
    list.add({westEnd - 8.f, pierSide}, {deep, 0.f}, {south, westLip});
    list.add({-pierSide, pierSide}, {deep, 0.f}, {westLip, 0.f});
    list.add(spur, {deep, 0.f}, {0.f, spurReach});
    list.add(corbel, {-0.3f, corbelTop}, corbelDepth);
    list.add(spur, {0.f, 0.42f}, {spurReach - 0.18f, spurReach});
    list.add({spur.from, spur.from + 0.18f}, {0.f, 0.42f}, {-0.35f, spurReach});

    // The gate.
    list.add({-post.to - 0.04f, -post.from + 0.04f}, {0.f, postHeight}, postDepth);
    list.add({post.from - 0.04f, post.to + 0.04f}, {0.f, postHeight}, postDepth);
    list.add({-post.to - 0.08f, post.to + 0.08f},
             {postHeight, postHeight + 0.3f},
             {postDepth.from - 0.05f, postDepth.to});

    list.add({post.to, pierSide}, {0.f, 0.85f}, {-0.42f, -0.04f});
    list.add({-pierSide - 0.04f, -pierSide + 0.32f}, {0.f, 0.42f}, {westLip, 0.f});
    list.add({houseSide, pierSide}, {0.f, 1.f}, {south, south + 0.43f});

    list.addBuilding({-13.6f, -9.1f}, {houseFront - 7.6f, houseFront}, 6.7f, false);
    list.addBuilding({-9.1f, -4.3f}, {houseFront - 7.f, houseFront}, 5.1f, false);
    list.addBuilding(
        {-4.3f, houseSide}, {houseFront - 6.4f, houseFront}, 4.3f, false);
    list.add({westEnd - 0.42f, westEnd + 0.42f},
             {0.f, 4.46f},
             {houseFront - 0.35f, westLip + 0.02f});
    list.add({leanTo.from - 0.2f, leanTo.to},
             {deep, leanToHigh + 0.12f},
             {leanToDepth.from - 0.2f, leanToDepth.to + 0.2f});
}

// The yard's parapet, and the shed behind the gap in it.
void addShed(ObstacleList& list)
{
    constexpr auto boards = 0.04f;
    constexpr auto foot = yard - 0.3f;
    constexpr auto entrance = Range {shedEntrance - shedEntranceHalfWidth,
                                     shedEntrance + shedEntranceHalfWidth};
    constexpr auto across = Range {shed.from - boards, shed.to + boards};
    constexpr auto front = shedDepth.to + boards;
    constexpr auto beside = Range {shedRoomDepth.from, front};
    constexpr auto wall = Range {shedRoomDepth.to, front};

    for (const auto& x: {Range {eastWall, entrance.from - shedPost},
                         Range {entrance.to + shedPost, lane.to}})
        list.add(x, {yard, yard + 0.95f}, {south, south + 0.43f});

    // The low land outside, and the floor within.
    list.add({eastWall, 60.f}, {deep, yard - 0.08f}, {-60.f, south});
    list.add(shedRoom, {foot, yard}, {shedRoomDepth.from, south + 0.43f});

    list.add({across.from, shedRoom.from}, {foot, shedHigh}, beside);
    list.add({shedRoom.to, across.to}, {foot, shedHigh}, beside);
    list.add({shedRoom.from, entrance.from}, {foot, shedHigh}, wall);
    list.add({entrance.to, shedRoom.to}, {foot, shedHigh}, wall);
    list.add(entrance, {shedEntranceTop, shedHigh}, wall);
    list.add(shedRoom, {shedCeiling, shedHigh}, shedRoomDepth);

    constexpr auto post = Range {shedRoomDepth.to - 0.02f, shedDepth.to + 0.1f};
    constexpr auto reveal = 0.01f;
    list.add({entrance.from - shedPost, entrance.from + reveal},
             {foot, shedEntranceTop},
             post);
    list.add({entrance.to - reveal, entrance.to + shedPost},
             {foot, shedEntranceTop},
             post);
    list.add({entrance.from - shedPost, entrance.to + shedPost},
             {shedEntranceTop - reveal, shedEntranceTop + shedPost},
             post);

    // Solid behind the room, then the roof over it all, in steps.
    constexpr auto behind = Range {shedDepth.from - boards, shedRoomDepth.from};
    list.add(across, {foot, shedLow}, behind);

    constexpr auto slices = 6;
    constexpr auto roof =
        Range {shedDepth.from - shedEaves, shedDepth.to + shedEaves};
    constexpr auto slice = roof.length() / (float) slices;

    for (auto index = 0; index < slices; ++index)
    {
        auto from = roof.from + slice * (float) index;
        list.add({shed.from - shedEaves, shed.to + shedEaves},
                 {shedRoofAt(from), shedRoofAt(from + slice) + shedRoof},
                 {from, from + slice});
    }
}

void addEastSide(ObstacleList& list)
{
    // The bridge and what follows its steps.
    list.add({bridgeDeck, eastWall + 0.5f}, {water, yard}, bridge);
    list.addFlight({at(bridgeFoot, quay, bridge.middle()),
                    {0.f, 1.f, 0.f},
                    {1.f, 0.f, 0.f}},
                   bridgeRun,
                   rise,
                   bridge.length(),
                   6);

    for (auto d: {bridge.from - 0.15f, bridge.to + 0.15f})
    {
        list.add({bridgeDeck, eastWall},
                 {yard - 0.3f, yard + 0.82f},
                 {d - 0.19f, d + 0.19f});
        list.addFlight(
            {at(bridgeFoot, 0.64f, d), {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}},
            bridgeRun,
            rise,
            0.38f,
            6);
        list.add({bridgeFoot - 0.34f, bridgeFoot},
                 {0.f, 0.94f},
                 {d - 0.18f, d + 0.18f});
    }

    list.addBuilding({eastWall, millBack}, mill, yard + 6.f, true);
    list.add(
        {13.12f, 13.98f}, {yard + 7.f, yard + 11.8f}, {-13.28f, -12.52f});

    // The wheel, with its bearing.
    auto axle = millWheelFrame().position;
    list.add({axle.x - 1.2f, eastWall},
             {water, axle.y + 2.25f},
             {-axle.z - 2.25f, -axle.z + 2.25f});

    // The yard and the lane.
    auto landing = yard + rise * 6.f;
    list.add({eastWall, eastEnd}, {deep, yard}, {south, laneSecondTop});
    list.add(lane, {yard, landing}, {laneFirstTop, laneSecondTop});

    for (auto foot: {Vec2 {laneFirstFoot, yard}, Vec2 {laneSecondFoot, landing}})
        list.addFlight(Frame::at(at(lane.middle(), foot.y, foot.x)),
                       laneRun,
                       rise,
                       lane.length(),
                       6);

    list.add({lane.to - 0.04f, lane.to + 2.f},
             {yard, terrace + 0.8f},
             {south, laneSecondTop});
    addShed(list);

    // The high ground and its low walls.
    list.add({eastWall, lane.from}, {deep, terrace}, {mill.to, farWallBack});
    list.add({lane.from, eastEnd + 8.f}, {deep, terrace}, {laneSecondTop, 24.f});
    list.add({eastWall - 0.02f, eastWall + 0.42f},
             {terrace, terrace + 0.6f},
             {mill.to, farWall + 0.4f});
    list.add({millBack, lane.from},
             {terrace, terrace + 0.6f},
             {mill.to, mill.to + 0.37f});
    list.add({lane.to - 0.04f, lane.to + 0.44f},
             {terrace, terrace + 0.8f},
             {laneSecondTop, northEnd});
}

void addArcade(ObstacleList& list)
{
    auto wall = Range {farWall, farWallBack};
    auto low = water;

    // Between and beside the arches, up to the notch the stair comes through.
    list.add({westEnd - 8.f, -stairSlot}, {low, terrace}, wall);
    list.add({-stairSlot, -arcadeRadius}, {low, 1.76f}, wall);
    list.add({arcadeRadius, 1.65f}, {low, 1.76f}, wall);
    list.add({stairSlot, 1.65f}, {1.76f, terrace}, wall);
    list.add({3.35f, 4.05f}, {low, terrace}, wall);
    list.add({5.75f, eastWall + 0.5f}, {low, terrace}, wall);

    for (auto centre: arcadeCentres)
    {
        auto top = centre == 0.f ? 1.76f : terrace;
        list.add({centre - arcadeRadius, centre + arcadeRadius},
                 {arcadeCrown, top},
                 wall);

        // Where the arch curves in.
        for (auto side: {-1.f, 1.f})
            for (auto in: {0.6f, 0.75f})
            {
                auto y = arcadeCrown - arcadeRadius
                         + std::sqrt(arcadeRadius * arcadeRadius - in * in);
                auto x = side * (in + arcadeRadius) * 0.5f + centre;
                auto half = (arcadeRadius - in) * 0.5f;
                list.add({x - half, x + half}, {y, arcadeCrown}, wall);
            }
    }
}

void addFarSide(ObstacleList& list)
{
    addArcade(list);

    // The room: its floor, the garden over it and what is round them.
    list.add({-1.32f, ledgeEnd + 0.02f}, {deep, underside}, {ledgeFront, farWall});
    list.add(room, {deep, underside}, {farWall, 9.7f});
    list.add({westEnd - 8.f, room.from}, {deep, terrace}, {farWallBack, 24.f});
    list.add({room.to, eastEnd}, {deep, terrace}, {farWallBack, 24.f});
    list.add(room, {deep, terrace}, {roomBack, 24.f});

    auto roof = Range {roomCeiling, terrace};
    list.add({room.from, -stairSlot}, roof, {farWallBack, northEnd});
    list.add({stairSlot, room.to}, roof, {farWallBack, northEnd});
    list.add({-stairSlot, stairSlot}, roof, {farStairTop, northEnd});

    for (auto x: {-1.75f, 1.5f, 3.7f, 5.8f})
        list.add({x - 0.14f, x + 0.14f},
                 {roomCeiling - 0.26f, roomCeiling},
                 {farWallBack, roomBack});

    for (auto side: {-1.f, 1.f})
    {
        auto x = side * (stairSlot + 0.15f);
        auto thick = Range {x - 0.17f, x + 0.17f};
        list.add(thick, {2.25f, roomCeiling}, {farWallBack, farStairTop - 0.24f});
        list.add(thick, {terrace, terrace + 0.6f}, {farWall, farStairTop - 0.1f});
    }

    auto parapet = Range {farWall - 0.02f, farWall + 0.4f};
    list.add({westEnd, -stairSlot}, {terrace, terrace + 0.6f}, parapet);
    list.add({stairSlot, eastWall}, {terrace, terrace + 0.6f}, parapet);
    list.add({westEnd, eastEnd},
             {terrace, terrace + 0.8f},
             {northEnd - 0.34f, northEnd + 0.08f});

    // The far stair and the steps under it.
    list.addFlight(Frame::at(at(0.f, farTread, farTreadDepth.to)),
                   farStairRun,
                   rise,
                   spanHalfWidth * 2.f,
                   farStairSteps);
    list.add({-spanHalfWidth, spanHalfWidth},
             {farTread - 0.21f, farTread},
             farTreadDepth);

    const auto& plan = canalSpanPanel().plan();
    auto start = plan.treadEnd(0) + plan.run * (float) branchFirstStep;
    auto branch = Range {spanHalfWidth, branchOuter};
    list.addFlight(
        Frame::at(at(branch.middle(), rise * (float) branchFirstStep, start)),
        plan.run,
        rise,
        branch.length(),
        branchSteps);
    list.add(branch, {deep, branchLevel}, {ledgeFront, spanReach});
    list.addFlight({at(branchFlightFoot, underside, (ledgeFront + spanReach) * 0.5f),
                    {0.f, 1.f, 0.f},
                    {-1.f, 0.f, 0.f}},
                   branchFlightRun,
                   (branchLevel - underside) / (float) branchFlightSteps,
                   spanReach - ledgeFront,
                   branchFlightSteps);
}

void addSpan(ObstacleList& list, bool spanBuilt)
{
    const auto& panel = canalSpanPanel();
    const auto& plan = panel.plan();

    if (spanBuilt)
    {
        auto width = spanHalfWidth * 2.f;
        auto top = plan.treadEnd(0) + plan.run * (float) (plan.treadCount - 1);
        list.add({-spanHalfWidth, spanHalfWidth}, {-0.1f, 0.f}, {0.f, plan.run});
        list.addFlight(Frame::at(at(0.f, quay, plan.treadEnd(0))),
                       plan.run,
                       plan.rise,
                       width,
                       plan.treadCount - 1);
        list.add({-spanHalfWidth, spanHalfWidth},
                 {farTread - 0.15f, farTread},
                 {top - plan.run, spanReach});
        return;
    }

    auto low = Vec3 {1.e6f, 1.e6f, 1.e6f};
    auto high = -low;

    for (const auto& vertex: panel.sheetMesh(0.f, false).vertices)
    {
        auto place = panel.frame().pointToWorld(vertex.position);
        low = {std::min(low.x, place.x),
               std::min(low.y, place.y),
               std::min(low.z, place.z)};
        high = {std::max(high.x, place.x),
                std::max(high.y, place.y),
                std::max(high.z, place.z)};
    }

    list.add({low.x, high.x}, {low.y, high.y}, {-high.z, -low.z});
}
} // namespace

Vector<CameraObstacle> canalObstacles(bool spanBuilt)
{
    auto list = ObstacleList {};

    // Nobody looks up through the water.
    list.add({-60.f, 60.f}, {deep, water + 0.05f}, {-60.f, farWall});

    addNearSide(list);
    addEastSide(list);
    addFarSide(list);
    addSpan(list, spanBuilt);
    return std::move(list.obstacles);
}
} // namespace MissingFigure
