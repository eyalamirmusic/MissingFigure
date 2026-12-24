#include "CanalParts.h"

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
FloorPatch
    level(const std::string& id, const Range& x, const Range& d, float height)
{
    auto patch = FloorPatch {};
    patch.id = id;
    patch.frame = Frame::at(at(x.middle(), height, d.middle()));
    patch.corners = FloorPatch::rectangle(x.length(), d.length());
    return patch;
}

StairPatch flightOf(const std::string& id,
                    const Frame& foot,
                    float run,
                    float riseOfStep,
                    float width,
                    int stepCount)
{
    auto patch = StairPatch {};
    patch.id = id;
    patch.foot = foot;
    patch.stair.run = run;
    patch.stair.rise = riseOfStep;
    patch.stair.width = width;
    patch.stair.stepCount = stepCount;
    return patch;
}

CanalAnchor anchor(const std::string& id,
                   const std::string& patch,
                   const Vec3& position,
                   const Vec3& facing)
{
    return {id, Frame::fromUpAndForward(position, {0.f, 1.f, 0.f}, facing), patch};
}
} // namespace

SurfaceNetwork canalNetwork(bool spanBuilt, float shortOfPanel)
{
    constexpr auto gap = 0.1f;
    auto network = SurfaceNetwork {};
    auto across = Range {-spanHalfWidth, spanHalfWidth};
    auto pierRoom = Range {-pierSide + 0.35f, pierSide - gap};
    auto pierBase = westLip - 0.4f;
    auto eastPath = Range {1.2f, pierSide - gap};
    auto westPath = Range {westEnd + 0.6f, eastPath.from};

    // The near bank.
    network.add(
        level("towpath.west", westPath, {houseFront + 0.4f, pierBase}, quay));
    network.add(
        level("service.ledge", pierRoom, {pierBase, postDepth.from - 0.05f}, quay));

    auto threshold =
        level("span.threshold", across, {postDepth.from - 0.05f, 0.f}, quay);

    for (auto& corner: threshold.corners)
        if (corner.y > 0.f)
            corner.y -= shortOfPanel;

    network.add(threshold);
    auto pastPost = Range {spur.from + 0.26f, -post.to - 0.06f};
    network.add(
        level("spur.neck", pastPost, {postDepth.from - 0.05f, 0.02f}, quay));
    network.add(level("spur",
                      {pastPost.from, spur.to - 0.06f},
                      {0.02f, spurReach - 0.26f},
                      quay));

    // The long way round.
    auto bridgeWalk = Range {bridge.from + 0.05f, bridge.to - 0.05f};
    auto parapetFoot = Range {bridgeWalk.to, bridge.to + 0.4f};
    network.add(level("towpath.east", eastPath, {parapetFoot.to, pierBase}, quay));
    network.add(level("towpath.turn",
                      {houseSide + 0.2f, bridgeFoot - 0.4f},
                      parapetFoot,
                      quay));
    network.add(
        level("bridge.foot", {houseSide + 0.2f, bridgeFoot}, bridgeWalk, quay));
    network.add(flightOf("bridge.stair",
                         {at(bridgeFoot, quay, bridgeWalk.middle()),
                          {0.f, 1.f, 0.f},
                          {1.f, 0.f, 0.f}},
                         bridgeRun,
                         rise,
                         bridgeWalk.length(),
                         6));
    network.add(level("bridge.deck", {bridgeDeck, eastWall}, bridgeWalk, yard));

    auto laneWalk = Range {lane.from + gap, lane.to - gap};
    network.add(level("mill.yard", {eastWall, laneWalk.to}, bridgeWalk, yard));
    network.add(level("mill.lane", laneWalk, {bridgeWalk.to, laneFirstFoot}, yard));
    network.add(flightOf("mill.stair.lower",
                         Frame::at(at(laneWalk.middle(), yard, laneFirstFoot)),
                         laneRun,
                         rise,
                         laneWalk.length(),
                         6));
    network.add(level("mill.landing",
                      laneWalk,
                      {laneFirstTop, laneSecondFoot},
                      yard + rise * 6.f));
    network.add(
        flightOf("mill.stair.upper",
                 Frame::at(at(laneWalk.middle(), yard + rise * 6.f, laneSecondFoot)),
                 laneRun,
                 rise,
                 laneWalk.length(),
                 6));

    // Out of the yard into its shed, as far as the door to the fields.
    constexpr auto fromWall = 0.25f;
    auto entranceWalk = shedEntranceHalfWidth - fromWall;
    auto shedInner = shedRoomDepth.to - fromWall;
    network.add(level("mill.shed.door",
                      {shedEntrance - entranceWalk, shedEntrance + entranceWalk},
                      {shedInner, bridgeWalk.from},
                      yard));
    network.add(level("mill.shed",
                      {shedRoom.from + fromWall, shedRoom.to - fromWall},
                      {shedRoomDepth.from + 0.22f, shedInner},
                      yard));

    auto lip = farWallBack - 0.1f;
    auto slotEdge = stairSlot + 0.4f;
    auto eastTerrace = Range {eastWall + 0.5f, lane.to - gap};
    network.add(
        level("terrace.east", eastTerrace, {laneSecondTop, farStairTop}, terrace));
    network.add(level("terrace.walk",
                      {westEnd + 0.2f, eastTerrace.to},
                      {farStairTop, northEnd - 0.4f},
                      terrace));
    network.add(level("terrace.lip.east",
                      {slotEdge, eastTerrace.from},
                      {lip, farStairTop},
                      terrace));
    network.add(level("terrace.lip.west",
                      {westEnd + 0.2f, -slotEdge},
                      {lip, farStairTop},
                      terrace));

    // Down to the worn tread.
    constexpr auto betweenRails = Range {-1.04f, 1.04f};
    network.add(flightOf("far.stair",
                         Frame::at(at(0.f, farTread, farTreadDepth.to)),
                         farStairRun,
                         rise,
                         betweenRails.length(),
                         farStairSteps));
    network.add(level("far.tread", betweenRails, farTreadDepth, farTread));

    // Under the last tread. The branch's side is on the span's, step for step.
    const auto& plan = canalSpanPanel().plan();
    auto start = plan.treadEnd(0) + plan.run * (float) branchFirstStep;
    auto branch = Range {spanHalfWidth, branchOuter - 0.1f};
    auto flightWalk = Range {ledgeFront + 0.08f, spanReach - 0.08f};
    network.add(flightOf("under.branch",
                         Frame::at(at(branch.middle(),
                                      rise * (float) branchFirstStep,
                                      start)),
                         plan.run,
                         rise,
                         branch.length(),
                         branchSteps));
    network.add(level("under.landing",
                      {branch.from + 0.05f, branchOuter},
                      {ledgeFront, spanReach - 0.08f},
                      branchLevel));
    network.add(flightOf("under.stair",
                         {at(branchFlightFoot, underside, flightWalk.middle()),
                          {0.f, 1.f, 0.f},
                          {-1.f, 0.f, 0.f}},
                         branchFlightRun,
                         (branchLevel - underside) / (float) branchFlightSteps,
                         flightWalk.length(),
                         branchFlightSteps));
    network.add(level("under.foot",
                      {branchFlightFoot, ledgeEnd - gap},
                      {ledgeFront + 0.08f, spanReach},
                      underside));

    // The arches' rings stand a little proud of the wall.
    constexpr auto inFrontOfArches = farWall - 0.06f;
    constexpr auto behindArches = farWallBack + 0.06f;
    network.add(level("under.ledge",
                      {-spanHalfWidth, ledgeEnd - gap},
                      {spanReach, inFrontOfArches},
                      underside));

    // Only as far out as the last tread; the birds under the others hang too low.
    network.add(
        level("span.underside", across, {spanReach - 0.4f, spanReach}, underside));

    auto archNumber = 0;

    for (auto centre: arcadeCentres)
        network.add(level("under.arch." + std::to_string(archNumber++),
                          {centre - 0.66f, centre + 0.66f},
                          {inFrontOfArches, behindArches},
                          underside));

    network.add(level("under.garden",
                      {room.from + gap, room.to - gap},
                      {behindArches, roomBack - gap},
                      underside));

    if (spanBuilt)
    {
        auto width = spanHalfWidth * 2.f;
        auto top = plan.treadEnd(0) + plan.run * (float) (plan.treadCount - 1);
        network.add(level("span.foot", across, {0.f, plan.treadEnd(0)}, quay));
        network.add(flightOf("span.stair",
                             Frame::at(at(0.f, quay, plan.treadEnd(0))),
                             plan.run,
                             plan.rise,
                             width,
                             plan.treadCount - 1));
        network.add(level("span.head", across, {top, spanReach}, farTread));
    }

    network.joinMatchingEdges();
    return network;
}

Vector<CanalAnchor> canalAnchors()
{
    auto across = Vec3 {0.f, 0.f, -1.f};
    auto back = Vec3 {0.f, 0.f, 1.f};
    auto east = Vec3 {1.f, 0.f, 0.f};
    auto north = Vec3 {0.f, 0.f, -1.f};

    return {
        anchor("door.relativity", "towpath.west", at(lowDoor, quay, -9.2f), north),
        anchor("margin.desk", "towpath.west", at(westEnd + 1.3f, quay, -6.7f), east),
        anchor("service.ledge", "service.ledge", at(0.f, quay, -2.4f), across),
        anchor("spur", "spur", at(-1.85f, quay, 0.75f), east),
        anchor(
            "bridge.crown", "bridge.deck", at(6.3f, yard, bridge.middle()), north),
        anchor("mill.yard", "mill.yard", at(13.f, yard, bridge.middle()), east),
        anchor("exit.fields",
               "mill.shed",
               at(shedEntrance, yard, shedRoomDepth.from + 0.92f),
               north),
        anchor("terrace.stairhead", "terrace.walk", at(0.f, terrace, 7.4f), back),
        anchor("far.tread", "far.tread", at(0.f, farTread, 3.42f), back),
        anchor("underside.landing",
               "span.underside",
               at(0.f, underside, spanReach - 0.2f),
               north),
        anchor("underside.garden", "under.garden", at(3.f, underside, 7.f), north)};
}
} // namespace MissingFigure
