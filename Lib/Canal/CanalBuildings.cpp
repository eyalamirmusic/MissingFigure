#include "CanalParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
constexpr auto surround = CanalFinish {0.96f};
constexpr auto joinery = CanalFinish {0.93f, Medium::Wood};
constexpr auto planks = CanalFinish {0.34f, Medium::Wood};
constexpr auto darkGlass = CanalFinish {0.14f, Medium::Glass};
constexpr auto veneer = 0.14f;

struct FrontOpening
{
    bool isDoor = false;
    WallOpening opening;
};

// One side of a building: its frame is at the left foot, looking at it.
struct FrontWall
{
    float width = 4.f;
    float eaves = 5.f;
    bool hasGable = true;
    float brickTone = 0.7f;
    float foot = 0.f;
    Vector<FrontOpening> openings {};
};

constexpr auto gableStep = 0.55f;
constexpr auto gableInset = 0.42f;

int gableStepCount(float width)
{
    return (int) std::floor((width * 0.5f - 0.35f) / gableInset);
}

void addWindow(CanalBuilder& builder, const WallOpening& opening)
{
    auto x = Range {opening.centre - opening.halfWidth,
                    opening.centre + opening.halfWidth};
    auto y = Range {opening.foot, opening.top};
    auto bar = 0.055f;
    auto glazing = Range {0.07f, veneer + 0.02f};

    builder.addBlock(x, y, {0.1f, veneer + 0.03f}, darkGlass);

    for (auto side: {Range {x.from, x.from + bar},
                     Range {x.to - bar, x.to},
                     Range {opening.centre - 0.022f, opening.centre + 0.022f}})
        builder.addBlock(side, y, glazing, joinery);

    for (auto part: {0.f, 0.333f, 0.667f, 1.f})
    {
        auto middle = y.from + bar * 0.5f + (y.length() - bar) * part;
        auto half = part == 0.f || part == 1.f ? bar * 0.5f : 0.018f;
        builder.addBlock({x.from + 0.01f, x.to - 0.01f},
                         {middle - half, middle + half},
                         {glazing.from + 0.006f, glazing.to},
                         joinery);
    }

    builder.addBlock({x.from - 0.12f, x.to + 0.12f},
                     {y.from - 0.12f, y.from},
                     {-0.07f, veneer},
                     surround);
    builder.addBlock({x.from - 0.1f, x.to + 0.1f},
                     {y.to, y.to + 0.2f},
                     {-0.02f, veneer},
                     surround);
}

void addDoor(CanalBuilder& builder, const WallOpening& opening)
{
    auto x = Range {opening.centre - opening.halfWidth,
                    opening.centre + opening.halfWidth};
    auto y = Range {opening.foot, opening.top};
    auto jamb = 0.16f;

    builder.addBlock({x.from - jamb, x.from}, y, {-0.05f, veneer}, surround);
    builder.addBlock({x.to, x.to + jamb}, y, {-0.05f, veneer}, surround);
    builder.addBlock({x.from - jamb - 0.05f, x.to + jamb + 0.05f},
                     {y.to, y.to + 0.24f},
                     {-0.09f, veneer},
                     surround);
    builder.addBlock(
        {x.from, x.to}, {y.from, y.from + 0.03f}, {-0.04f, veneer}, surround);

    constexpr auto boards = 6;
    auto board = x.length() / (float) boards;

    for (auto i = 0; i < boards; ++i)
    {
        auto from = x.from + board * (float) i;
        auto tone = planks.tone + (i % 2 == 0 ? 0.f : 0.05f);
        builder.addBlock({from, from + board},
                         {y.from + 0.03f, y.to},
                         {0.09f, veneer + 0.03f},
                         {tone, planks.medium});
    }

    for (auto height: {0.2f, 0.78f})
        builder.addBlock({x.from + 0.02f, x.to - 0.12f},
                         {y.from + y.length() * height,
                          y.from + y.length() * height + 0.05f},
                         {0.07f, 0.1f},
                         {0.12f});

    builder.addRing({x.to - 0.16f, y.from + y.length() * 0.5f, -0.075f},
                    {0.f, 0.f, 1.f},
                    0.05f,
                    0.01f);
}

void addFront(CanalBuilder& builder, const Frame& frame, const FrontWall& front)
{
    auto brick = StoneBond {0.22f, 0.58f, front.brickTone + 0.1f, 0.06f};
    auto cuts = Vector<WallOpening> {};

    for (const auto& each: front.openings)
    {
        auto cut = each.opening;

        // The bricks end behind a door's surround, not in the same plane.
        if (each.isDoor)
        {
            cut.halfWidth += 0.02f;
            cut.top += 0.02f;
        }

        cuts.add(cut);
    }

    builder.inFrame(
        frame,
        [&]
        {
            builder.addStones({0.f, front.width},
                              {front.foot, front.eaves},
                              {0.f, veneer},
                              brick,
                              cuts);

            for (const auto& each: front.openings)
            {
                if (each.isDoor)
                    addDoor(builder, each.opening);
                else
                    addWindow(builder, each.opening);
            }

            if (!front.hasGable)
                return;

            for (auto step = 0; step < gableStepCount(front.width); ++step)
            {
                auto inset = gableInset * (float) step;
                auto x = Range {inset, front.width - inset};
                auto y = Range {front.eaves + gableStep * (float) step,
                                front.eaves + gableStep * (float) (step + 1)};
                builder.addStones(x, {y.from, y.to - 0.09f}, {0.f, 0.3f}, brick);
                builder.addBlock({x.from - 0.04f, x.to + 0.04f},
                                 {y.to - 0.09f, y.to},
                                 {-0.05f, 0.35f},
                                 surround);
            }
        });
}

// Between the two gables, with the ridge along the frame's forward.
void addRoof(CanalBuilder& builder,
             const Frame& frame,
             float width,
             float depth,
             float eaves)
{
    auto steps = (float) gableStepCount(width);
    auto slope = gableStep / gableInset;
    auto ridge = eaves + std::min(steps * gableStep - 0.2f, width * 0.5f * slope);
    auto half = (ridge - eaves) / slope;
    constexpr auto rows = 9;

    builder.inFrame(
        frame,
        [&]
        {
            auto middle = width * 0.5f;
            builder.addPrism({{middle - half, eaves - 0.01f},
                              {middle + half, eaves - 0.01f},
                              {middle, ridge}},
                             {0.28f, depth - 0.28f},
                             {0.4f});

            // Tiles, lapped a row at a time.
            for (auto side: {-1.f, 1.f})
            {
                for (auto row = 0; row < rows; ++row)
                {
                    auto on = [&](float share, float lift)
                    {
                        return Vec2 {middle + side * half * (1.03f - 1.03f * share),
                                     eaves + (ridge - eaves) * share + lift};
                    };

                    auto low = (float) row / (float) rows;
                    auto high = (float) (row + 1) / (float) rows;
                    auto outline = Vector<Vec2> {on(low, 0.02f),
                                                 on(low, 0.1f),
                                                 on(high, 0.05f),
                                                 on(high, 0.f)};

                    if (side < 0.f)
                        std::reverse(outline.begin(), outline.end());

                    builder.addPrism(outline,
                                     {0.29f, depth - 0.29f},
                                     {0.42f + 0.05f * (float) (row % 2)});
                }
            }
        });
}

FrontOpening
    window(float centre, float foot, float width = 0.85f, float height = 1.45f)
{
    return {false, {centre, width * 0.5f, foot, foot + height, false}};
}

FrontOpening door(float centre, float foot, float width, float height)
{
    return {true, {centre, width * 0.5f, foot, foot + height, false}};
}

Frame turnedTo(const Vec3& position, const Vec3& forward)
{
    return {position, {0.f, 1.f, 0.f}, forward};
}

constexpr auto towardNear = Vec3 {0.f, 0.f, 1.f};
constexpr auto towardFar = Vec3 {0.f, 0.f, -1.f};
constexpr auto towardEast = Vec3 {1.f, 0.f, 0.f};
constexpr auto towardWest = Vec3 {-1.f, 0.f, 0.f};

// A house whose front looks north over the towpath; x is its west side.
struct House
{
    Range x;
    float depth = 7.f;
    FrontWall front;
};

void addHouse(CanalBuilder& builder, const House& house)
{
    auto width = house.x.length();
    auto eaves = house.front.eaves;
    auto back = houseFront - house.depth;

    builder.addBlock({house.x.from + 0.02f, house.x.to - 0.02f},
                     {-0.1f, eaves},
                     {back + veneer - 0.02f, houseFront - veneer + 0.02f},
                     {0.62f});

    auto front = house.front;
    front.width = width;
    auto northFrame = turnedTo(at(house.x.to, 0.f, houseFront), towardNear);
    addFront(builder, northFrame, front);

    // The back is plain but finished.
    auto rear = FrontWall {.width = width, .eaves = eaves, .brickTone = 0.76f};
    rear.openings.add(window(width * 0.3f, 2.9f));
    rear.openings.add(window(width * 0.7f, 2.9f));
    addFront(builder, turnedTo(at(house.x.from, 0.f, back), towardFar), rear);
    addRoof(builder, northFrame, width, house.depth, eaves);
}

// Tall, blank and pale: the way in from the desk.
void addMarginWall(CanalBuilder& builder)
{
    auto margin = canalDeskMargin();
    auto half = margin.corners[1].x;
    auto tall = margin.corners[2].y;
    auto middle = margin.frame.position;
    auto length = Range {houseFront - 0.3f, westLip - 0.05f};

    builder.inFrame(
        {at(westEnd + 0.35f, 0.f, 0.f), {0.f, 1.f, 0.f}, towardWest},
        [&]
        {
            builder.addStones(
                length, {-0.1f, 4.3f}, {0.f, 0.7f}, {0.42f, 1.05f, 0.82f, 0.05f});
            builder.addStones({length.from - 0.03f, length.to + 0.06f},
                              {4.3f, 4.46f},
                              {-0.07f, 0.77f},
                              {0.2f, 1.2f, 0.95f, 0.03f});

            // The sheet, held by a thin black rule a hand inside its edge.
            auto x = -middle.z;
            builder.addBlock({x - half, x + half},
                             {middle.y - tall, middle.y + tall},
                             {-0.03f, 0.01f},
                             {1.f, Medium::Paper});

            auto rule = 0.012f;
            auto inset = 0.22f;
            auto left = x - half + inset;
            auto right = x + half - inset;
            auto low = middle.y - tall + inset;
            auto high = middle.y + tall - inset;
            auto ink = CanalFinish {0.08f, Medium::Paper};
            auto depth = Range {-0.033f, -0.02f};
            builder.addBlock({left, right}, {high - rule, high}, depth, ink);

            // The rule breaks off for a doorway, drawn a little heavier.
            constexpr auto line = 0.03f;
            constexpr auto reveal = 0.01f;
            auto jamb = shoreDoorHalfWidth + reveal;
            auto lintel = shoreDoorHeight + reveal;
            auto foot = middle.y - tall;
            builder.addBlock(
                {left, x - jamb - line}, {low, low + rule}, depth, ink);
            builder.addBlock(
                {x + jamb + line, right}, {low, low + rule}, depth, ink);
            builder.addBlock({x - jamb - line, x - jamb}, {foot, lintel}, depth, ink);
            builder.addBlock({x + jamb, x + jamb + line}, {foot, lintel}, depth, ink);
            builder.addBlock({x - jamb - line, x + jamb + line},
                             {lintel, lintel + line},
                             depth,
                             ink);

            // All of the leaf is inside what a passage cuts away.
            auto leaf = shoreDoorHalfWidth - reveal;
            builder.addBlock({x - leaf, x + leaf},
                             {foot, shoreDoorHeight - reveal},
                             {-0.036f, -0.02f},
                             {0.8f, Medium::Paper});
            builder.addBlock({x + leaf - 0.13f, x + leaf - 0.09f},
                             {0.93f, 0.97f},
                             {-0.06f, -0.03f},
                             ink);
            builder.addBlock(
                {left, left + rule}, {low + rule, high - rule}, depth, ink);
            builder.addBlock(
                {right - rule, right}, {low + rule, high - rule}, depth, ink);
        });
}

// Against the back of that wall, lower than it is.
void addLeanTo(CanalBuilder& builder)
{
    constexpr auto thick = 0.12f;
    constexpr auto eaves = 0.2f;
    constexpr auto slope = (leanToHigh - leanToLow) / (leanTo.to - leanTo.from);

    builder.addPrism({{leanTo.from, -0.2f},
                      {leanTo.to, -0.2f},
                      {leanTo.to, leanToHigh},
                      {leanTo.from, leanToLow}},
                     leanToDepth,
                     {0.72f});
    builder.addPrism({{leanTo.from - eaves, leanToLow - slope * eaves},
                      {leanTo.to, leanToHigh},
                      {leanTo.to, leanToHigh + thick},
                      {leanTo.from - eaves, leanToLow - slope * eaves + thick}},
                     {leanToDepth.from - eaves, leanToDepth.to + eaves},
                     {0.45f});
}
} // namespace

FloorPatch canalDeskMargin()
{
    auto patch = FloorPatch {};
    patch.id = "margin.desk.sheet";
    patch.frame = {at(sheetFace, 1.92f, shoreDoor), towardEast, {0.f, 1.f, 0.f}};
    patch.corners = FloorPatch::rectangle(3.4f, 3.7f);
    return patch;
}

Frame canalShoreDoor()
{
    return turnedTo(at(sheetFace, quay, shoreDoor), towardWest);
}

void addHouses(CanalBuilder& builder)
{
    // The first holds the low door, seen from the towpath at its true height.
    auto doorHouse =
        House {{-9.1f, -4.3f}, 7.f, {.eaves = 5.1f, .brickTone = 0.66f}};
    auto doorCentre = doorHouse.x.to - lowDoor;
    doorHouse.front.openings = {door(doorCentre, 0.f, 1.05f, 1.72f),
                                window(0.95f, 0.85f),
                                window(4.05f, 0.85f, 0.7f),
                                window(0.95f, 3.2f),
                                window(2.4f, 3.2f),
                                window(3.85f, 3.2f)};

    auto tallHouse =
        House {{-13.6f, -9.1f}, 7.6f, {.eaves = 6.7f, .brickTone = 0.76f}};
    tallHouse.front.openings = {door(1.1f, 0.f, 1.f, 2.2f),
                                window(2.9f, 0.85f, 1.f),
                                window(1.1f, 3.1f),
                                window(2.25f, 3.1f),
                                window(3.4f, 3.1f),
                                window(1.6f, 5.1f, 0.8f, 1.2f),
                                window(2.9f, 5.1f, 0.8f, 1.2f)};

    auto lastHouse =
        House {{-4.3f, houseSide}, 6.4f, {.eaves = 4.3f, .brickTone = 0.82f}};
    lastHouse.front.openings = {window(1.2f, 0.85f, 1.05f),
                                door(2.55f, 0.f, 1.f, 2.2f),
                                window(3.9f, 0.85f, 1.05f),
                                window(1.5f, 2.95f, 0.8f, 1.1f),
                                window(3.4f, 2.95f, 0.8f, 1.1f)};

    addHouse(builder, tallHouse);
    addHouse(builder, doorHouse);
    addHouse(builder, lastHouse);
    addMarginWall(builder);
    addLeanTo(builder);
}

// Its gable looks west over the canal, where the wheel hangs.
void addMill(CanalBuilder& builder)
{
    auto width = mill.length();
    auto depth = millBack - eastWall;
    auto eaves = yard + 6.f;
    auto high = terrace;

    builder.addBlock({eastWall + veneer - 0.02f, millBack - veneer + 0.02f},
                     {bed, eaves},
                     {mill.from + 0.02f, mill.to - 0.02f},
                     {0.7f});

    auto canalFront = FrontWall {width, eaves, true, 0.8f, water - 0.25f};
    canalFront.openings = {window(1.5f, yard + 1.f),
                           window(6.3f, yard + 1.f),
                           window(1.5f, yard + 3.7f),
                           window(3.9f, yard + 3.7f),
                           window(6.3f, yard + 3.7f)};
    auto canalFrame = turnedTo(at(eastWall, 0.f, mill.to), towardEast);
    addFront(builder, canalFrame, canalFront);

    auto laneFront = FrontWall {width, eaves, true, 0.78f, yard - 0.1f};
    laneFront.openings = {door(1.4f, yard, 1.1f, 2.1f),
                          window(3.3f, yard + 3.7f),
                          window(5.3f, yard + 3.7f)};
    addFront(
        builder, turnedTo(at(millBack, 0.f, mill.from), towardWest), laneFront);

    auto yardFront = FrontWall {depth - 0.04f, eaves, false, 0.84f, yard - 0.1f};
    yardFront.openings = {door(2.9f, yard, 1.8f, 2.4f),
                          window(1.f, yard + 0.9f),
                          window(5.2f, yard + 0.9f),
                          window(1.6f, yard + 3.7f),
                          window(4.4f, yard + 3.7f)};
    addFront(builder,
             turnedTo(at(eastWall + 0.02f, 0.f, mill.from - 0.1f), towardFar),
             yardFront);

    auto gardenFront = FrontWall {depth - 0.04f, eaves, false, 0.72f, high - 0.1f};
    gardenFront.openings = {window(1.4f, high + 0.9f), window(4.6f, high + 0.9f)};
    addFront(builder,
             turnedTo(at(millBack - 0.02f, 0.f, mill.to + 0.1f), towardNear),
             gardenFront);

    addRoof(builder, canalFrame, width, depth, eaves);

    // A chimney, and the hoist's beam over the canal.
    builder.addStones({13.2f, 13.9f},
                      {eaves + 1.f, eaves + 5.6f},
                      {-13.2f, -12.6f},
                      {0.2f, 0.36f, 0.72f, 0.08f});
    builder.addBlock({13.12f, 13.98f},
                     {eaves + 5.6f, eaves + 5.74f},
                     {-13.28f, -12.52f},
                     {0.94f});

    // The wheel's outer bearing, on a pier of its own.
    auto axle = millWheelFrame().position;
    builder.addStones({7.05f, 7.5f},
                      {water - 0.25f, axle.y - 0.14f},
                      {-axle.z - 0.4f, -axle.z + 0.4f},
                      {0.3f, 0.45f, 0.84f, 0.05f});
    builder.addBlock({7.1f, 7.45f},
                     {axle.y - 0.14f, axle.y + 0.16f},
                     {-axle.z - 0.2f, -axle.z + 0.2f},
                     {0.4f, Medium::Wood});
}

Frame millWheelFrame()
{
    return Frame::at(at(8.2f, 0.42f, mill.middle()));
}

MeshData buildMillWheel()
{
    constexpr auto radius = 2.25f;
    constexpr auto segments = 32;
    constexpr auto paddles = 16;
    auto wood = CanalFinish {0.5f, Medium::Wood};
    auto mesh = MeshData {};
    auto builder = CanalBuilder {mesh};

    builder.addTube(
        {{-0.95f, 0.f, 0.f}, {0.95f, 0.f, 0.f}}, 0.13f, {0.36f, wood.medium}, 12);

    // Local x runs along forward here, so depth is across the wheel.
    builder.inFrame(
        {{}, {0.f, 1.f, 0.f}, {-1.f, 0.f, 0.f}},
        [&]
        {
            auto on = [](float angle, float reach)
            { return Vec2 {std::cos(angle) * reach, std::sin(angle) * reach}; };

            auto beam = [&](float angle,
                            const Range& reach,
                            float halfThick,
                            const Range& depth,
                            const CanalFinish& finish)
            {
                auto side = on(angle + halfPi, halfThick);
                builder.addPrism({on(angle, reach.from) - side,
                                  on(angle, reach.to) - side,
                                  on(angle, reach.to) + side,
                                  on(angle, reach.from) + side},
                                 depth,
                                 finish);
            };

            for (auto edge: {-0.46f, 0.38f})
            {
                auto depth = Range {edge, edge + 0.08f};

                for (auto segment = 0; segment < segments; ++segment)
                {
                    auto from = twoPi * (float) segment / (float) segments;
                    auto to = twoPi * (float) (segment + 1) / (float) segments;
                    builder.addPrism({on(from, radius - 0.42f),
                                      on(from, radius - 0.16f),
                                      on(to, radius - 0.16f),
                                      on(to, radius - 0.42f)},
                                     depth,
                                     wood);
                }

                for (auto spoke = 0; spoke < 8; ++spoke)
                    beam(twoPi * (float) spoke / 8.f,
                         {0.1f, radius - 0.4f},
                         0.05f,
                         {edge + 0.01f, edge + 0.07f},
                         {0.58f, wood.medium});
            }

            for (auto paddle = 0; paddle < paddles; ++paddle)
                beam(twoPi * ((float) paddle + 0.5f) / (float) paddles,
                     {radius - 0.5f, radius},
                     0.022f,
                     {-0.45f, 0.45f},
                     {0.72f, wood.medium});
        });

    return mesh;
}
} // namespace MissingFigure
