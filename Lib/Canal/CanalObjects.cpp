#include "CanalParts.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
constexpr auto timber = CanalFinish {0.5f, Medium::Wood};
constexpr auto grass = CanalFinish {0.94f, Medium::Paper, true};
constexpr auto far = 190.f;

void addBoat(CanalBuilder& builder, const Frame& frame)
{
    constexpr auto length = 3.7f;
    constexpr auto stations = 14;
    constexpr auto board = 0.035f;

    builder.inFrame(
        frame,
        [&]
        {
            auto rings = Vector<Vector<Vec3>> {};

            for (auto station = 0; station <= stations; ++station)
            {
                auto along = (float) station / (float) stations * 2.f - 1.f;
                auto end = std::abs(along);
                auto beam = 0.09f + 0.57f * (1.f - std::pow(end, 2.6f));
                auto keel = -0.2f + 0.3f * end * end * end;
                auto rim = 0.36f + 0.2f * end * end;
                auto x = along * length * 0.5f;
                auto inside = std::max(beam - board, 0.03f);

                rings.add({{x, rim, beam},
                           {x, keel + 0.2f, beam * 0.93f},
                           {x, keel + 0.03f, beam * 0.6f},
                           {x, keel, -0.f},
                           {x, keel + 0.03f, -beam * 0.6f},
                           {x, keel + 0.2f, -beam * 0.93f},
                           {x, rim, -beam},
                           {x, rim, -inside},
                           {x, keel + 0.21f, -inside * 0.92f},
                           {x, keel + 0.07f, -inside * 0.58f},
                           {x, keel + 0.045f, 0.f},
                           {x, keel + 0.07f, inside * 0.58f},
                           {x, keel + 0.21f, inside * 0.92f},
                           {x, rim, inside}});
            }

            builder.addLoft(rings, {0.46f, Medium::Wood});

            // The posts its boards close on.
            for (auto x: {-length * 0.5f, length * 0.5f})
                builder.addBlock({x - 0.07f, x + 0.03f},
                                 {0.04f, 0.63f},
                                 {-0.05f, 0.05f},
                                 {0.7f, timber.medium});

            for (auto x: {-0.75f, 0.15f, 1.f})
                builder.addBlock({x - 0.12f, x + 0.12f},
                                 {0.16f, 0.2f},
                                 {-0.55f, 0.55f},
                                 {0.8f, timber.medium});

            for (auto side: {-0.16f, 0.2f})
                builder.addTube({{-1.35f, 0.24f, side * 0.6f}, {0.9f, 0.23f, side}},
                                0.02f,
                                {0.86f, timber.medium});
        });
}

void addMooringRing(CanalBuilder& builder, const Vec3& onWall, const Vec3& outward)
{
    builder.addTube(
        {onWall - outward * 0.05f, onWall + outward * 0.05f}, 0.028f, {0.2f});
    builder.addRing(
        onWall + outward * 0.05f - Vec3 {0.f, 0.11f, 0.f}, outward, 0.11f, 0.014f);
}

void addPoplar(CanalBuilder& builder, float x, float ground, float d, float height)
{
    builder.addTube({at(x, ground - 0.2f, d), at(x, ground + height * 0.5f, d)},
                    height * 0.016f,
                    {0.3f, timber.medium},
                    6);

    // Narrow at the foot, fullest a third of the way up, and drawn out to a tip.
    constexpr float middles[] = {0.3f, 0.42f, 0.53f, 0.66f, 0.79f};
    constexpr float halves[] = {0.17f, 0.24f, 0.26f, 0.24f, 0.21f};
    constexpr float widths[] = {0.062f, 0.08f, 0.078f, 0.062f, 0.036f};
    auto masses = Vector<CanalBuilder::LeafMass> {};
    auto seed = x * 1.7f + d * 0.9f;

    for (auto i = 0; i < 5; ++i)
    {
        auto wander = std::sin(seed * 3.1f + (float) i * 2.4f) * 0.022f * height;
        auto width = widths[i] * height * (1.f + 0.15f * std::sin(seed + (float) i));
        masses.add({at(x + wander, ground + height * middles[i], d - wander * 0.6f),
                    {width, height * halves[i], width},
                    seed + (float) i * 1.9f});
    }

    builder.addLeaves(masses, {0.56f, Medium::Cloth});
}

void addPollard(CanalBuilder& builder, float x, float ground, float d, float height)
{
    auto seed = x * 1.3f + d * 0.7f;
    auto lean = std::sin(seed) * 0.05f * height;
    auto head = at(x + lean, ground + height * 0.5f, d);
    auto bark = CanalFinish {0.3f, timber.medium};
    builder.addTube({at(x, ground - 0.2f, d), head}, height * 0.055f, bark, 7);
    builder.addBall(head, Vec3 {0.085f, 0.075f, 0.085f} * height, bark);

    // Cut back to its head, it throws up a shock of rods, each with its leaves.
    auto masses = Vector<CanalBuilder::LeafMass> {};

    for (auto i = 0; i < 5; ++i)
    {
        auto turn = twoPi * (float) i / 5.f + seed;
        auto spread = i == 0 ? 0.03f : 0.19f + 0.05f * std::sin(seed + (float) i);
        auto lift =
            i == 0 ? 0.37f : 0.24f + 0.06f * std::cos(seed * 2.f + (float) i);
        auto way = Vec3 {std::cos(turn) * spread, lift, std::sin(turn) * spread};
        auto tip = head + way * height;
        builder.addTube({head, tip}, height * 0.012f, bark, 5);
        masses.add({tip,
                    Vec3 {0.16f, 0.13f, 0.16f} * height,
                    seed + (float) i * 2.3f});
    }

    builder.addLeaves(masses, {0.62f, Medium::Cloth});
}

void addFarmhouse(CanalBuilder& builder,
                  const Frame& frame,
                  float width,
                  float depth)
{
    builder.inFrame(frame,
                    [&]
                    {
                        auto half = width * 0.5f;
                        auto wall = width * 0.36f;
                        builder.addBlock(
                            {-half, half}, {-0.2f, wall}, {0.f, depth}, {0.86f});
                        builder.addPrism({{-half - 0.3f, wall},
                                          {half + 0.3f, wall},
                                          {0.f, wall + width * 0.52f}},
                                         {-0.3f, depth + 0.3f},
                                         {0.42f});
                        builder.addBlock(
                            {-0.6f, 0.6f}, {-0.1f, 2.1f}, {-0.05f, 0.1f}, {0.3f});
                    });
}

void addChurch(CanalBuilder& builder, float x, float ground, float d)
{
    builder.inFrame(
        Frame::at(at(x, ground, d)),
        [&]
        {
            builder.addBlock({-2.5f, 2.5f}, {-0.5f, 15.f}, {-2.5f, 2.5f}, {0.7f});
            builder.addBlock({-2.9f, 2.9f}, {15.f, 15.7f}, {-2.9f, 2.9f}, {0.9f});

            auto spire = Vector<Vector<Vec3>> {};

            for (const auto& [half, height]:
                 {Vec2 {2.4f, 15.7f}, Vec2 {1.3f, 19.f}, Vec2 {0.06f, 29.f}})
                spire.add({{-half, height, -half},
                           {half, height, -half},
                           {half, height, half},
                           {-half, height, half}});

            builder.addLoft(spire, {0.45f});

            for (auto side: {-0.9f, 0.9f})
                builder.addBlock({side - 0.45f, side + 0.45f},
                                 {10.f, 13.4f},
                                 {-2.56f, -2.4f},
                                 {0.2f});

            builder.addBlock({2.5f, 17.f}, {-0.5f, 7.f}, {-3.5f, 3.5f}, {0.8f});
            builder.inFrame({at(x + 2.4f, ground, d),
                             {0.f, 1.f, 0.f},
                             {1.f, 0.f, 0.f}},
                            [&]
                            {
                                builder.addPrism(
                                    {{-3.9f, 7.f}, {3.9f, 7.f}, {0.f, 12.f}},
                                    {0.f, 15.f},
                                    {0.45f});
                            });
        });
}

// A cut with water in it: a line across the land, fainter the farther off it is.
void addDitch(CanalBuilder& builder, const Range& x, const Range& d, float ground)
{
    constexpr auto nearest = 25.f;
    constexpr auto farthest = 110.f;

    // Too low, and with sides too gentle, for a lip that would be drawn as an edge.
    constexpr auto lip = 0.03f;
    constexpr auto bank = 0.3f;

    auto away = std::min(std::abs(d.from), std::abs(d.to));
    auto share = clamp01((away - nearest) / (farthest - nearest));
    auto finish =
        CanalFinish {mix(0.4f, 0.66f, share), Medium::Paper, true};

    auto isAcross = x.length() > d.length();
    auto width = isAcross ? d.length() : x.length();
    auto length = isAcross ? x.length() : d.length();
    auto start = isAcross ? Frame {at(x.from, ground, d.middle()),
                                   {0.f, 1.f, 0.f},
                                   {1.f, 0.f, 0.f}}
                          : Frame::at(at(x.middle(), ground, d.from));
    auto half = width * 0.5f;

    builder.inFrame(start,
                    [&]
                    {
                        builder.addPrism({{-half - bank, -0.1f},
                                          {half + bank, -0.1f},
                                          {half + bank, 0.f},
                                          {half, lip},
                                          {-half, lip},
                                          {-half - bank, 0.f}},
                                         {0.f, length},
                                         finish);
                    });
}
} // namespace

void addCountry(CanalBuilder& builder)
{
    // The high land beyond the garden, east past the lane, and west of the walls.
    auto high = terrace - 0.05f;
    auto low = yard - 0.08f;
    auto towpath = -0.06f;

    builder.addBlock(
        {westEnd, eastEnd}, {bed, high}, {northEnd + 0.04f, far}, grass);
    builder.addBlock({eastEnd, far}, {bed, high}, {-18.5f, far}, grass);
    builder.addBlock({-far, westEnd}, {bed, high}, {farWall + 0.05f, far}, grass);
    builder.addBlock({eastWall + 0.05f, far}, {bed, low}, {-far, -18.5f}, grass);
    builder.addBlock(
        {-far, pierSide - 0.05f}, {bed, towpath}, {-far, -18.5f}, grass);
    builder.addBlock(
        {-far, westEnd}, {bed, towpath}, {-18.5f, westLip - 0.05f}, grass);

    // The canal's banks go on, edged in plain stone.
    auto edge = CanalFinish {0.93f};
    auto wall = CanalFinish {0.66f};
    auto addEdge = [&](const Range& x, const Range& d, float top)
    {
        // Flush: a lip this far off would be drawn as a row of dashes.
        builder.addBlock(x, {bed, top - 0.18f}, d, wall);
        builder.addBlock(x, {top - 0.18f, top}, d, edge);
    };

    addEdge({-far, westEnd}, {farWall, farWall + 0.5f}, terrace);
    addEdge({-far, westEnd}, {westLip - 0.4f, westLip}, quay);
    addEdge({pierSide - 0.4f, pierSide}, {-far, -18.5f}, quay);
    addEdge({eastWall, eastWall + 0.5f}, {-far, -18.5f}, yard);

    for (auto d: {27.f, 46.f, 74.f, 112.f})
        addDitch(builder, {-far, far}, {d, d + 0.6f + d * 0.012f}, high);

    for (auto x: {-96.f, -61.f, -38.f, -17.f, 4.f, 27.f, 52.f, 88.f})
    {
        // Between the ditches it meets, so that each stretch has a tone of its own.
        addDitch(builder, {x, x + 0.7f}, {27.95f, 46.f}, high);
        addDitch(builder, {x, x + 0.7f}, {47.15f, 74.f}, high);
        addDitch(builder, {x, x + 0.7f}, {75.48f, 112.f}, high);
        addDitch(builder, {x, x + 0.7f}, {113.94f, 160.f}, high);
    }

    for (auto d: {-44.f, -78.f, -120.f})
    {
        addDitch(builder, {-far, pierSide - 0.5f}, {d, d + 1.f}, towpath);
        addDitch(builder, {eastWall + 0.6f, far}, {d, d + 1.f}, low);
    }

    for (auto i = 0; i < 9; ++i)
    {
        auto along = (float) i;
        auto pollard = 3.6f + 0.3f * (float) (i % 3);
        auto tall = 13.f + (float) (i * 7 % 4);
        auto shorter = 12.f + (float) (i * 5 % 3);
        addPollard(builder, -46.f + along * 7.f, high, 25.4f, pollard);
        addPoplar(builder, 30.f + along * 6.5f, high, 72.f, tall);
        addPollard(builder, 13.f + 0.2f * along, low, -30.f - along * 9.f, 4.2f);
        addPoplar(builder, -1.5f, towpath, -34.f - along * 10.f, shorter);
        addPollard(builder, -24.f - along * 9.f, towpath, -7.f, 4.4f);
    }

    addChurch(builder, 22.f, high, 104.f);
    addFarmhouse(builder, Frame::at(at(-12.f, high, 58.f)), 9.f, 14.f);
    addFarmhouse(builder, Frame::at(at(14.f, high, 88.f)), 10.f, 12.f);
    addFarmhouse(builder, Frame::at(at(-70.f, high, 40.f)), 10.f, 16.f);
    addFarmhouse(builder,
                 {at(48.f, high, 12.f), {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}},
                 9.f,
                 13.f);
    addFarmhouse(builder,
                 {at(-22.f, towpath, -60.f), {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}},
                 9.f,
                 14.f);
    addFarmhouse(builder,
                 {at(30.f, low, -64.f), {0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}},
                 10.f,
                 14.f);
}

void addBoats(CanalBuilder& builder)
{
    auto mooring = Frame::at(at(-6.1f, water + 0.06f, westLip + 1.05f));
    addBoat(builder, mooring.turnedAbout({0.f, 1.f, 0.f}, radians(4.f)));

    // Its line, up to a ring in the wall.
    auto sag = Vector<Vec3> {};

    for (auto i = 0; i <= 10; ++i)
    {
        auto along = (float) i / 10.f;
        auto from = at(-7.85f, water + 0.55f, westLip + 0.93f);
        auto to = at(-9.1f, -0.62f, westLip + 0.06f);
        auto on = from + (to - from) * along;
        on.y -= 0.24f * std::sin(pi * along);
        sag.add(on);
    }

    builder.addTube(sag, 0.012f, {0.35f}, 6);
}

void addMooringRings(CanalBuilder& builder)
{
    auto towardFar = Vec3 {0.f, 0.f, -1.f};
    auto towardNear = Vec3 {0.f, 0.f, 1.f};
    auto towardWest = Vec3 {-1.f, 0.f, 0.f};

    for (auto x: {-9.1f, -4.6f})
        addMooringRing(builder, at(x, -0.5f, westLip), towardFar);

    for (auto x: {-11.f, -6.5f, 7.4f})
        addMooringRing(builder, at(x, 0.2f, farWall), towardNear);

    addMooringRing(builder, at(2.4f, -0.5f, 0.f), towardFar);
    addMooringRing(builder, at(eastWall, 0.4f, 1.2f), towardWest);
    addMooringRing(builder, at(eastWall, 0.4f, -5.2f), towardWest);
}

namespace
{
constexpr auto birdColumns = 4;
constexpr auto birdRows = 2;
constexpr auto birdCell = 1.14f;
constexpr auto birdArchRadius = 0.4f;
constexpr auto birdArchHeight = 1.16f;
constexpr auto firstBirdX = 0.75f;
constexpr auto firstBirdFoot = underside + 0.62f;
constexpr auto birdRowRise = 1.42f;
constexpr auto nicheDepth = 0.12f;
constexpr auto leavingColumn = 2;
constexpr auto leavingRow = 0;

WallOpening birdArch(int column, int row)
{
    auto foot = firstBirdFoot + birdRowRise * (float) row;
    return {firstBirdX + birdCell * (float) column,
            birdArchRadius,
            foot,
            foot + birdArchHeight,
            true};
}

// Seen from its back, climbing, the wings swept to fill a round arch. The origin is
// at the foot of the arch.
StarOutline birdOutline()
{
    auto half = Vector<Vec2> {{0.f, 0.17f},
                              {0.1f, 0.07f},
                              {0.075f, 0.36f},
                              {0.17f, 0.4f},
                              {0.24f, 0.34f},
                              {0.355f, 0.2f},
                              {0.37f, 0.55f},
                              {0.31f, 0.79f},
                              {0.2f, 0.93f},
                              {0.1f, 0.94f},
                              {0.058f, 0.98f},
                              {0.05f, 1.05f},
                              {0.f, 1.13f}};
    auto outline = StarOutline {{0.f, 0.68f}, half};

    for (auto i = half.size() - 2; i > 0; --i)
        outline.corners.add({-half[i].x, half[i].y});

    return outline;
}

void addReliefBird(CanalBuilder& builder)
{
    auto white = CanalFinish {1.f, Medium::Paper};
    builder.addRelief(birdOutline(), 0.f, 0.025f, 0.085f, white);

    // Three feathers a wing, and the eyes: raised lines, closed like the rest.
    auto ink = CanalFinish {0.1f, Medium::Paper};

    for (auto side: {-1.f, 1.f})
    {
        for (auto feather = 0; feather < 3; ++feather)
        {
            auto lane = (float) feather;
            auto root = Vec2 {0.15f + lane * 0.066f, 0.74f - lane * 0.03f};
            auto middle = Vec2 {0.16f + lane * 0.073f, 0.56f - lane * 0.06f};
            auto tip = Vec2 {0.17f + lane * 0.072f, 0.44f - lane * 0.07f};
            builder.addTube({{side * root.x, root.y, 0.074f},
                             {side * middle.x, middle.y, 0.068f},
                             {side * tip.x, tip.y, 0.048f}},
                            0.006f,
                            ink,
                            6);
        }

        builder.addBall(
            {side * 0.024f, 1.02f, 0.043f}, {0.008f, 0.012f, 0.008f}, ink);
    }
}
} // namespace

Frame reliefBirdFrame()
{
    auto arch = birdArch(leavingColumn, leavingRow);
    return Frame::at(at(arch.centre, arch.foot, roomBack + nicheDepth));
}

MeshData buildReliefBird()
{
    auto mesh = MeshData {};
    auto builder = CanalBuilder {mesh};
    addReliefBird(builder);
    return mesh;
}

void addBirdWall(CanalBuilder& builder)
{
    auto openings = Vector<WallOpening> {};
    auto thickness = Range {roomBack, roomBack + 0.42f};

    for (auto row = 0; row < birdRows; ++row)
        for (auto column = 0; column < birdColumns; ++column)
            openings.add(birdArch(column, row));

    auto wider = openings;

    for (auto& opening: wider)
    {
        opening.halfWidth += 0.05f;
        opening.top += 0.05f;
    }

    builder.addStones({room.from, room.to},
                      {underside - 0.1f, roomCeiling + 0.01f},
                      thickness,
                      {0.3f, 0.75f, 0.6f, 0.05f},
                      wider);

    for (auto row = 0; row < birdRows; ++row)
    {
        for (auto column = 0; column < birdColumns; ++column)
        {
            auto arch = birdArch(column, row);
            auto isLeaving = row == leavingRow && column == leavingColumn;
            auto half = birdArchRadius + 0.06f;
            builder.addArchRing(arch, thickness, 0.13f, {0.95f}, 13);

            // Dark ground behind the birds; the one that leaves has a pale niche.
            auto recess = isLeaving ? 0.39f : nicheDepth;
            auto ground = Range {roomBack + recess, roomBack + 0.44f};
            builder.addBlock({arch.centre - half, arch.centre + half},
                             {arch.foot - 0.01f, arch.top + 0.06f},
                             ground,
                             {isLeaving ? 0.97f : 0.2f});
            builder.addBlock({arch.centre - half - 0.1f, arch.centre + half + 0.1f},
                             {arch.foot - 0.07f, arch.foot + 0.002f},
                             {roomBack - 0.06f, thickness.to},
                             {0.97f});

            if (!isLeaving)
                builder.inFrame(
                    Frame::at(at(arch.centre, arch.foot, roomBack + nicheDepth)),
                    [&] { addReliefBird(builder); });
        }
    }
}
} // namespace MissingFigure
