#include "CanalParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
constexpr auto earth = CanalFinish {0.8f};
constexpr auto coping = StoneBond {0.4f, 1.1f, 0.95f, 0.03f};
constexpr auto wallBond = StoneBond {0.32f, 0.8f, 0.9f, 0.05f};
constexpr auto parapetBond = StoneBond {0.24f, 0.7f, 0.92f, 0.04f};
constexpr auto floorBond = StoneBond {0.72f, 1.05f, 0.93f, 0.035f};

// Below this a wall is under water, and one block does.
constexpr auto wallFoot = water - 0.25f;
constexpr auto copingHeight = 0.18f;
constexpr auto copingLip = 0.09f;

// Faces the way of the frame's backward, its face on the frame, from below the water
// up to a coping.
void addQuayWall(CanalBuilder& builder,
                 const Frame& face,
                 const Range& x,
                 float top,
                 float depth,
                 const Vector<WallOpening>& openings = {},
                 float lip = copingLip)
{
    builder.inFrame(face,
                    [&]
                    {
                        builder.addStones(x,
                                          {wallFoot, top - copingHeight},
                                          {0.f, depth},
                                          wallBond,
                                          openings);
                        builder.addStones(x,
                                          {top - copingHeight, top},
                                          {-lip, depth},
                                          {copingHeight, 1.2f, 0.95f, 0.03f});
                    });
}

// The wall seen from the south, west, north or east of it.
Frame facingSouth(float d)
{
    return Frame::at(at(0.f, 0.f, d));
}

// Its x runs along -x.
Frame facingNorth(float d)
{
    return {at(0.f, 0.f, d), {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}};
}

// Its x runs along -d.
Frame facingWest(float x)
{
    return {at(x, 0.f, 0.f), {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}};
}

// Its x runs along d.
Frame facingEast(float x)
{
    return {at(x, 0.f, 0.f), {0.f, 1.f, 0.f}, {-1.f, 0.f, 0.f}};
}

// Low and coped, standing on `foot`.
void addParapet(CanalBuilder& builder,
                const Frame& face,
                const Range& x,
                float foot,
                float height,
                float depth = 0.34f)
{
    builder.inFrame(
        face,
        [&]
        {
            auto top = foot + height;
            builder.addStones(x, {foot, top - 0.1f}, {0.f, depth}, parapetBond);


            // Flush: from across the canal the dark under a lip is less than a pixel
            // high, and is drawn as a row of dashes.
            builder.addStones(x, {top - 0.1f, top}, {0.f, depth}, coping);
        });
}

// Cantilevered over the water: the flight, the worn tread it ends in, its corbels.
void addFarStair(CanalBuilder& builder)
{
    auto flight = StairFlight {.run = farStairRun,
                               .rise = rise,
                               .width = spanHalfWidth * 2.f,
                               .stepCount = farStairSteps,
                               .thickness = 0.18f};
    builder.addStair(Frame::at(at(0.f, farTread, farTreadDepth.to)), flight, {0.9f});

    // Feet have hollowed it, more to one side, but never its very edge.
    auto wear = [](float x, float d)
    {
        auto along = (d - farTreadDepth.from) / farTreadDepth.length();
        auto across = (x + 0.12f) / 0.8f;
        auto deep = std::max(0.f, 1.f - across * across);
        return deep * deep * std::sin(pi * std::clamp(along, 0.f, 1.f));
    };

    builder.addSheet(
        {.xs = canalSteps(-spanHalfWidth, spanHalfWidth, 0.1f),
         .ds = canalSteps(farTreadDepth.from, farTreadDepth.to, 0.06f),
         .bottom = farTread - 0.205f,
         .heightAt = [wear](float x, float d)
         { return farTread - 0.022f * wear(x, d); },
         .toneAt = [wear](float x, float d) { return 0.88f + 0.1f * wear(x, d); },
         .marksAt = [](float, float) { return Vec2 {1.f, 0.f}; }});

    // The profile is drawn in d and y, so it is seen from the west.
    for (auto x: {-0.95f, 0.65f})
        builder.inFrame(facingEast(x),
                        [&]
                        {
                            builder.addPrism({{3.75f, 1.19f},
                                              {farWall + 0.02f, 1.17f},
                                              {farWall + 0.02f, 1.7f}},
                                             {-0.3f, 0.f},
                                             {0.72f});
                        });

    for (auto x: {-1.1f, 1.1f})
        builder.addRail({at(x, farTread, farTreadDepth.from + 0.07f),
                         at(x, farTread + rise * 2.f, farTreadDepth.to + 0.45f),
                         at(x, farTread + rise * 4.f, farTreadDepth.to + 1.05f)});

    // Cheeks between the garden's edge and the flight, so the room below stays shut.
    for (auto x: {-stairSlot, stairSlot + 0.3f})
        builder.inFrame(facingEast(x),
                        [&]
                        {
                            auto top = roomCeiling + 0.01f;
                            builder.addPrism({{farWallBack - 0.01f, 1.93f},
                                              {farStairTop - 0.24f, top - 0.03f},
                                              {farStairTop - 0.24f, top},
                                              {farWallBack - 0.01f, top}},
                                             {0.f, 0.3f},
                                             {0.84f});
                        });

    // Where the stair sinks into the garden, the parapet turns in along it.
    auto side = Range {farWall + 0.36f, farStairTop - 0.1f};
    addParapet(builder, facingEast(-stairSlot), side, terrace, 0.6f, 0.3f);
    addParapet(builder,
               facingWest(stairSlot),
               {-side.to, -side.from},
               terrace,
               0.6f,
               0.3f);
}

// Steps beside the span that nothing else reaches, down to the garden's underside.
void addBranch(CanalBuilder& builder)
{
    const auto& plan = canalSpanPanel().plan();
    auto inner = spanHalfWidth + 0.005f;
    auto width = branchOuter - inner;
    auto middle = (inner + branchOuter) * 0.5f;
    auto start = plan.treadEnd(0) + plan.run * (float) branchFirstStep;
    auto level = rise * (float) branchFirstStep;

    builder.addStair(Frame::at(at(middle, level, start)),
                     {.run = plan.run,
                      .rise = rise,
                      .width = width,
                      .stepCount = branchSteps,
                      .thickness = 0.16f},
                     {0.88f});

    builder.inFrame(facingEast(inner + 0.2f),
                    [&]
                    {
                        builder.addPrism({{ledgeFront + 0.02f, -0.35f},
                                          {ledgeFront + 0.02f, 0.72f},
                                          {start + 0.1f, 0.36f}},
                                         {0.2f - width + 0.15f, 0.05f},
                                         {0.74f});
                    });

    builder.addStones({inner, branchOuter},
                      {underside, branchLevel - 0.14f},
                      {ledgeFront, spanReach},
                      wallBond);
    builder.addPaving({inner, branchOuter},
                      {ledgeFront, spanReach},
                      branchLevel,
                      floorBond,
                      0.14f);

    auto foot =
        Frame {at(branchFlightFoot, underside, (ledgeFront + spanReach) * 0.5f),
               {0.f, 1.f, 0.f},
               {-1.f, 0.f, 0.f}};
    builder.addStair(foot,
                     {.run = branchFlightRun,
                      .rise = (branchLevel - underside) / (float) branchFlightSteps,
                      .width = spanReach - ledgeFront,
                      .stepCount = branchFlightSteps,
                      .underside = StairUnderside::Solid},
                     {0.86f});

    for (auto d: {ledgeFront + 0.06f, spanReach - 0.06f})
        builder.addRail({at(inner + 0.06f, branchLevel, d),
                         at(branchOuter - 0.04f, branchLevel, d),
                         at(branchOuter + 1.5f, underside + 0.905f, d),
                         at(branchFlightFoot, underside, d)});

    builder.addRail({at(branchOuter - 0.06f, level + rise, start + 0.1f),
                     at(branchOuter - 0.06f, branchLevel, ledgeFront + 0.06f)});
}

Vector<WallOpening> arcade()
{
    auto openings = Vector<WallOpening> {};

    for (auto centre: arcadeCentres)
        openings.add({centre, arcadeRadius, underside, arcadeCrown, true});

    return openings;
}

void addUndersideRoom(CanalBuilder& builder)
{
    auto floorTop = underside - 0.12f;

    // The ledge and the room's floor.
    builder.addStones(
        {-1.3f, ledgeEnd}, {wallFoot, floorTop}, {ledgeFront, 2.8f}, wallBond);
    builder.addBlock(
        {-1.28f, ledgeEnd - 0.02f}, {bed, floorTop}, {2.7f, farWall}, earth);
    builder.addPaving({-1.32f, ledgeEnd + 0.02f},
                      {ledgeFront - 0.04f, farWall},
                      underside,
                      floorBond);
    builder.addBlock(
        {room.from, room.to}, {bed, floorTop}, {farWall + 0.1f, 9.7f}, earth);
    builder.addPaving(room, {farWallBack, roomBack}, underside, floorBond);

    // Its ceiling is the garden, left open where the stair comes through.
    auto deck = Range {roomCeiling, terrace - 0.12f};
    auto stone = CanalFinish {0.62f};
    builder.addBlock({room.from, -stairSlot}, deck, {farWallBack, northEnd}, stone);
    builder.addBlock({stairSlot, room.to}, deck, {farWallBack, northEnd}, stone);
    builder.addBlock({-stairSlot, stairSlot}, deck, {farStairTop, northEnd}, stone);

    for (auto x: {-1.75f, 1.5f, 3.7f, 5.8f})
        builder.addBlock({x - 0.14f, x + 0.14f},
                         {roomCeiling - 0.26f, roomCeiling + 0.01f},
                         {farWallBack - 0.01f, roomBack + 0.01f},
                         {0.68f});
}
} // namespace

void addNearBank(CanalBuilder& builder)
{
    auto ground = Range {bed, -0.12f};
    builder.addBlock(
        {westEnd, pierSide - 0.3f}, ground, {-18.5f, westLip - 0.3f}, earth);
    builder.addBlock({-pierSide + 0.3f, pierSide - 0.3f},
                     ground,
                     {westLip - 0.31f, -0.3f},
                     earth);

    addQuayWall(builder, facingNorth(westLip), {pierSide, -westEnd}, quay, 0.3f);
    addQuayWall(builder, facingWest(-pierSide), {0.f, -westLip + 0.3f}, quay, 0.3f);
    addQuayWall(builder, facingEast(pierSide), {-18.5f, 0.f}, quay, 0.3f);

    // Flush under the panel, which hangs just in front of it.
    addQuayWall(builder,
                facingNorth(0.f),
                {-pierSide + 0.3f, pierSide - 0.3f},
                quay,
                0.3f,
                {},
                0.f);

    // Laid in one go, then the pier's own.
    builder.addPaving(
        {westEnd, pierSide - 0.3f}, {-18.1f, westLip - 0.3f}, 0.f, floorBond);
    builder.addPaving({-pierSide + 0.3f, pierSide - 0.3f},
                      {westLip - 0.3f, -0.3f},
                      0.f,
                      floorBond);

    // The spur.
    builder.addStones(spur,
                      {wallFoot, -copingHeight},
                      {0.f, spurReach},
                      {0.32f, 0.64f, 0.8f, 0.06f});
    builder.addPaving({spur.from - 0.04f, spur.to},
                      {0.001f, spurReach + 0.04f},
                      0.f,
                      {0.52f, 0.7f, 0.95f, 0.03f},
                      copingHeight);

    builder.addBlock(
        {corbel.from + 0.001f, corbel.to}, {-0.3f, corbelTop}, corbelDepth, {0.9f});

    // Curbs on its open sides; the side toward the panel stays clear.
    addParapet(builder,
               facingSouth(spurReach - 0.18f),
               {spur.from, spur.to},
               0.f,
               0.42f,
               0.18f);
    addParapet(builder,
               facingWest(spur.from),
               {-spurReach + 0.18f, 0.35f},
               0.f,
               0.42f,
               0.18f);

    // The gate the panel stands in.
    for (auto side: {-1.f, 1.f})
    {
        auto x = side < 0.f ? Range {-post.to, -post.from} : post;
        builder.addStones(
            x, {0.f, postHeight}, postDepth, {0.36f, 0.42f, 0.88f, 0.05f});
        builder.addBlock({x.from - 0.04f, x.to + 0.04f},
                         {0.f, 0.2f},
                         {postDepth.from - 0.04f, postDepth.to - 0.001f},
                         {0.8f});
    }

    builder.addStones({-post.to - 0.08f, post.to + 0.08f},
                      {postHeight, postHeight + 0.3f},
                      {postDepth.from - 0.05f, postDepth.to},
                      {0.3f, 0.65f, 0.93f, 0.03f});

    addParapet(
        builder, facingNorth(-0.08f), {-pierSide, -post.to}, 0.f, 0.85f, 0.3f);
    addParapet(builder,
               facingWest(-pierSide),
               {0.05f, -westLip + 0.05f},
               0.f,
               0.42f,
               0.28f);

    // South, where the towpath leaves the picture.
    addParapet(builder, facingSouth(-18.45f), {houseSide, pierSide}, 0.f, 1.f);
}

void addFarBank(CanalBuilder& builder)
{
    auto openings = arcade();
    auto notch = openings;
    notch.add({0.f, stairSlot, 1.76f, terrace + 1.f, false});

    builder.addStones({westEnd, eastWall + 0.5f},
                      {wallFoot, terrace - copingHeight},
                      {farWall, farWallBack},
                      wallBond,
                      [&]
                      {
                          // The rings hide the stones' slanting ends.
                          auto wider = notch;

                          for (auto i = 0; i < 3; ++i)
                          {
                              wider[i].halfWidth += 0.1f;
                              wider[i].top += 0.1f;
                          }

                          return wider;
                      }());

    for (const auto& opening: openings)
        builder.addArchRing(opening, {farWall, farWallBack}, 0.24f, {0.93f});

    for (auto x: {Range {westEnd, -stairSlot}, Range {stairSlot, eastWall + 0.5f}})
        builder.addStones(x,
                          {terrace - copingHeight, terrace},
                          {farWall - copingLip, farWallBack},
                          {copingHeight, 1.2f, 0.95f, 0.03f});

    // The ground behind, left out where the room is.
    auto ground = Range {bed, terrace - 0.12f};
    builder.addBlock({westEnd, room.from}, ground, {farWallBack, northEnd}, earth);
    builder.addBlock({room.to, eastEnd}, ground, {farWallBack, northEnd}, earth);
    builder.addBlock({room.from, room.to},
                     {bed, roomCeiling},
                     {roomBack + 0.4f, northEnd},
                     earth);

    builder.addPaving(
        {westEnd, -stairSlot}, {farWallBack, farStairTop}, terrace, floorBond);
    builder.addPaving(
        {stairSlot, eastEnd - 0.4f}, {farWallBack, farStairTop}, terrace, floorBond);
    builder.addPaving({westEnd, eastEnd - 0.4f},
                      {farStairTop, northEnd - 0.3f},
                      terrace,
                      floorBond);

    auto face = facingSouth(farWall + 0.02f);
    addParapet(builder, face, {westEnd, -stairSlot}, terrace, 0.6f);
    addParapet(builder, face, {stairSlot, eastWall}, terrace, 0.6f);
    addParapet(builder,
               facingSouth(northEnd - 0.3f),
               {westEnd, eastEnd - 0.4f},
               terrace,
               0.8f);

    addUndersideRoom(builder);
    addFarStair(builder);
    addBranch(builder);
}

void addEastBank(CanalBuilder& builder)
{
    auto back = eastWall + 0.5f;

    // From the bend to the mill, then the yard's lip.
    addQuayWall(builder, facingWest(eastWall), {-farWall, -mill.to}, terrace, 0.5f);
    addQuayWall(builder, facingWest(eastWall), {-mill.from, 18.5f}, yard, 0.5f);
    addParapet(
        builder, facingWest(eastWall + 0.02f), {-farWall, -mill.to}, terrace, 0.6f);

    auto high = Range {bed, terrace - 0.12f};
    builder.addBlock({back, lane.from}, high, {mill.to, farWallBack}, earth);
    builder.addBlock(
        {lane.from, eastEnd}, high, {laneSecondTop, farWallBack}, earth);
    builder.addPaving(
        {back, lane.from}, {mill.to, laneSecondTop}, terrace, floorBond);
    builder.addPaving(
        {back, eastEnd - 0.4f}, {laneSecondTop, farWallBack}, terrace, floorBond);

    // The yard, and the lane that climbs behind the mill.
    auto stairs = [&](float foot, float height)
    {
        builder.addStair(Frame::at(at(lane.middle(), height, foot)),
                         {.run = laneRun,
                          .rise = rise,
                          .width = lane.length(),
                          .stepCount = 6,
                          .underside = StairUnderside::Solid},
                         {0.9f});
    };

    auto low = Range {bed, yard - 0.12f};
    auto landing = yard + rise * 6.f;
    builder.addBlock({back, eastEnd}, low, {-18.5f, laneSecondTop}, earth);
    builder.addPaving({back, lane.to}, bridge, yard, floorBond);
    builder.addPaving(lane, {bridge.to, laneFirstFoot}, yard, floorBond);
    stairs(laneFirstFoot, yard);
    builder.addBlock(lane,
                     {yard - 0.13f, landing - 0.12f},
                     {laneFirstTop, laneSecondTop},
                     earth);
    builder.addPaving(lane, {laneFirstTop, laneSecondFoot}, landing, floorBond);
    stairs(laneSecondFoot, landing);

    // Outside the lane the fields lie high; inside, the garden ends in a low wall.
    builder.inFrame(facingWest(lane.to),
                    [&]
                    {
                        builder.addStones({-laneSecondTop, 18.5f},
                                          {yard - 0.12f, terrace + 0.7f},
                                          {0.f, 0.4f},
                                          wallBond);
                        builder.addStones({-laneSecondTop, 18.5f},
                                          {terrace + 0.7f, terrace + 0.8f},
                                          {0.f, 0.4f},
                                          coping);
                    });
    addParapet(builder,
               facingWest(lane.to),
               {-northEnd, -laneSecondTop},
               terrace,
               0.8f,
               0.4f);
    addParapet(builder,
               facingSouth(mill.to + 0.03f),
               {millBack, lane.from},
               terrace,
               0.6f,
               0.3f);
}

void addYardParapet(CanalBuilder& builder)
{
    constexpr auto gap = shedEntranceHalfWidth + shedPost;

    for (const auto& x: {Range {eastWall, shedEntrance - gap},
                         Range {shedEntrance + gap, lane.to}})
        addParapet(builder, facingSouth(yardParapet.from), x, yard, 0.95f);
}

void addBridge(CanalBuilder& builder)
{
    // An arch in brick from bank to bank; the steps on the near side ride on it.
    auto opening = WallOpening {6.3f, 2.f, wallFoot, 0.62f, true};
    auto wider = opening;
    wider.halfWidth += 0.1f;
    wider.top += 0.1f;

    auto brick = StoneBond {0.24f, 0.62f, 0.86f, 0.07f};
    builder.addStones(
        {pierSide + 0.001f, bridgeDeck}, {wallFoot, 0.f}, bridge, brick);
    builder.addStones({bridgeDeck, eastWall - 0.001f},
                      {wallFoot, yard - 0.12f},
                      bridge,
                      brick,
                      {wider});
    builder.addArchRing(opening, bridge, 0.26f, {0.92f}, 21);
    builder.addPaving({bridgeDeck, eastWall + 0.5f}, bridge, yard, floorBond);

    builder.addStair({at(bridgeFoot, 0.f, bridge.middle()),
                      {0.f, 1.f, 0.f},
                      {1.f, 0.f, 0.f}},
                     {.run = bridgeRun,
                      .rise = rise,
                      .width = bridge.length(),
                      .stepCount = 6,
                      .underside = StairUnderside::Solid},
                     {0.9f});

    // Parapets that follow the steps down to the towpath.
    for (auto d: {bridge.from - 0.3f, bridge.to})
    {
        auto sides = Range {d, d + 0.3f};
        builder.addStones(
            {bridgeDeck, eastWall}, {yard - 0.3f, yard + 0.72f}, sides, parapetBond);
        builder.addBlock({bridgeDeck, eastWall},
                         {yard + 0.72f, yard + 0.82f},
                         {sides.from - 0.04f, sides.to + 0.04f},
                         {0.95f});

        auto footTop = 0.72f;
        builder.addPrism({{bridgeFoot, 0.f},
                          {bridgeDeck, 0.f},
                          {bridgeDeck, yard + footTop},
                          {bridgeFoot, footTop}},
                         sides,
                         {0.86f});
        builder.addPrism({{bridgeFoot - 0.02f, footTop},
                          {bridgeDeck, yard + footTop},
                          {bridgeDeck, yard + footTop + 0.1f},
                          {bridgeFoot - 0.02f, footTop + 0.1f}},
                         {sides.from - 0.04f, sides.to + 0.04f},
                         {0.95f});
        builder.addStones({bridgeFoot - 0.34f, bridgeFoot},
                          {0.f, 0.94f},
                          {sides.from - 0.03f, sides.to + 0.03f},
                          {0.3f, 0.5f, 0.9f, 0.03f});
    }
}

namespace
{
Vec2 waterFlow(float x, float d)
{
    auto past = Vec2 {std::max(0.f, x - pierSide), std::max(0.f, d)};

    if (past.x <= 0.f)
        return {1.f, 0.f};

    if (past.y <= 0.f)
        return {0.f, -1.f};

    return normalize(Vec2 {past.y, -past.x});
}

float outsideOf(float x, float d, const Range& alongX, const Range& alongD)
{
    auto dx = std::max({alongX.from - x, x - alongX.to, 0.f});
    auto dd = std::max({alongD.from - d, d - alongD.to, 0.f});
    return std::hypot(dx, dd);
}

float distanceToBank(float x, float d)
{
    constexpr auto away = 400.f;

    return std::min({std::abs(farWall - d),
                     std::abs(eastWall - x),
                     outsideOf(x, d, {-away, pierSide}, {-away, westLip}),
                     outsideOf(x, d, {-pierSide, pierSide}, {westLip, 0.f}),
                     outsideOf(x, d, spur, {0.f, spurReach}),
                     outsideOf(x, d, {-1.3f, ledgeEnd}, {ledgeFront, farWall})});
}

// Metres down the current and out from the inside of the bend.
Vec2 alongFlow(float x, float d)
{
    auto past = Vec2 {std::max(0.f, x - pierSide), std::max(0.f, d)};

    if (past.x <= 0.f)
        return {x - pierSide, d};

    auto middle = 3.f;
    auto quarter = middle * halfPi;

    if (past.y <= 0.f)
        return {quarter - d, past.x};

    return {std::atan2(past.x, past.y) * middle, std::hypot(past.x, past.y)};
}

// Darkest where the banks shut out the sky, with long slow ripples of it between.
float waterTone(float x, float d)
{
    auto open = std::clamp(distanceToBank(x, d) / 2.2f, 0.f, 1.f);
    auto tone = 0.2f + 0.62f * open * (2.f - open);
    auto flow = alongFlow(x, d);
    auto wander =
        0.7f * std::sin(flow.x * 0.9f) + 0.5f * std::sin(flow.x * 2.1f + 1.f);
    auto ripple = std::sin(flow.y * 8.5f + wander)
                  * std::sin(flow.x * 1.1f + flow.y * 2.3f + 0.6f);
    auto underBridge = outsideOf(x, d, {-90.f, 90.f}, bridge);
    auto shade = std::clamp(0.45f + underBridge * 0.4f, 0.45f, 1.f);
    return std::clamp((tone + 0.2f * ripple) * shade, 0.08f, 1.f);
}

void joinSteps(Vector<float>& steps, const Vector<float>& more)
{
    for (auto step: more)
        if (steps.empty() || step > steps.back() + 1.e-3f)
            steps.add(step);
}
} // namespace

MeshData buildCanalWater()
{
    auto mesh = MeshData {};
    auto builder = CanalBuilder {mesh};
    auto sheet = CanalBuilder::Sheet {};
    sheet.bottom = water - 0.3f;
    sheet.heightAt = [](float, float) { return water; };
    sheet.toneAt = waterTone;
    sheet.marksAt = waterFlow;

    // Not glass: nothing is drawn under it, and the current is told in lines.
    sheet.medium = Medium::Wood;

    joinSteps(sheet.xs, canalSteps(-190.f, -30.f, 20.f));
    joinSteps(sheet.xs, canalSteps(-30.f, -14.f, 2.f));
    joinSteps(sheet.xs, canalSteps(-14.f, eastWall + 0.2f, 0.4f));
    sheet.ds = canalSteps(westLip - 0.2f, farWall + 0.2f, 0.15f);
    builder.addSheet(sheet);

    sheet.xs = canalSteps(pierSide - 0.2f, eastWall + 0.2f, 0.15f);
    sheet.ds = {};
    joinSteps(sheet.ds, canalSteps(-190.f, -30.f, 20.f));
    joinSteps(sheet.ds, canalSteps(-30.f, -20.f, 2.f));
    joinSteps(sheet.ds, canalSteps(-20.f, westLip - 0.2f, 0.4f));
    builder.addSheet(sheet);
    return mesh;
}
} // namespace MissingFigure
