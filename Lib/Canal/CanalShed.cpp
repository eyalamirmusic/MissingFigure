#include "CanalParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
constexpr auto inside = CanalFinish {0.7f, Medium::Wood};
constexpr auto frameTimber = CanalFinish {0.86f, Medium::Wood};
constexpr auto roofing = CanalFinish {0.42f};
constexpr auto iron = CanalFinish {0.1f};
constexpr auto shedFloor = StoneBond {0.72f, 1.05f, 0.88f, 0.035f};
constexpr auto below = yard - 0.3f;
constexpr auto proud = 0.04f;

// Its x runs along -d, its forward east.
constexpr auto alongShed =
    Frame {{0.f, 0.f, 0.f}, {0.f, 1.f, 0.f}, {1.f, 0.f, 0.f}};

// From `foot` up to the roof.
void addUnderRoof(CanalBuilder& builder, const Range& x, const Range& d, float foot)
{
    builder.inFrame(alongShed,
                    [&]
                    {
                        builder.addPrism({{-d.to, foot},
                                          {-d.from, foot},
                                          {-d.from, shedRoofAt(d.from)},
                                          {-d.to, shedRoofAt(d.to)}},
                                         x,
                                         inside);
                    });
}

// Upright boards on the frame's face. Their heads are hidden in the roof.
void addBoards(CanalBuilder& builder, const Frame& face, const Range& x, float foot)
{
    auto count = std::max(1, (int) std::lround(x.length() / 0.36f));
    auto width = x.length() / (float) count;

    builder.inFrame(
        face,
        [&]
        {
            for (auto index = 0; index < count; ++index)
            {
                auto from = x.from + width * (float) index;
                auto middle = builder.point(from + width * 0.5f, 0.f, 0.f);
                auto tone = 0.62f + 0.05f * (float) (index * 5 % 3 - 1);
                builder.addBlock({from, from + width},
                                 {foot, shedRoofAt(-middle.z) + shedRoof * 0.4f},
                                 {-proud, 0.02f},
                                 {tone, Medium::Wood});
            }
        });
}

void addShedBody(CanalBuilder& builder)
{
    constexpr auto left = shedEntrance - shedEntranceHalfWidth;
    constexpr auto right = shedEntrance + shedEntranceHalfWidth;
    constexpr auto front = Range {shedRoomDepth.to, shedDepth.to};
    constexpr auto beside = Range {shedRoomDepth.from, shedDepth.to};

    // Solid behind the room, for a passage to be cut out of.
    addUnderRoof(builder, shed, {shedDepth.from, shedRoomDepth.from}, below);
    addUnderRoof(builder, {shed.from, shedRoom.from}, beside, below);
    addUnderRoof(builder, {shedRoom.to, shed.to}, beside, below);
    addUnderRoof(builder, {shedRoom.from, left}, front, below);
    addUnderRoof(builder, {right, shedRoom.to}, front, below);
    addUnderRoof(builder, {left, right}, front, shedEntranceTop);
    addUnderRoof(builder, shedRoom, shedRoomDepth, shedCeiling);

    // On from the yard's paving.
    builder.addPaving(
        shedRoom, {shedRoomDepth.from - 0.01f, bridge.from}, yard, shedFloor);
}

void addShedBoards(CanalBuilder& builder)
{
    constexpr auto ground = yard - 0.2f;
    constexpr auto up = Vec3 {0.f, 1.f, 0.f};
    constexpr auto across = Range {shed.from - proud, shed.to + proud};
    constexpr auto entrance = Range {shedEntrance - shedEntranceHalfWidth,
                                     shedEntrance + shedEntranceHalfWidth};

    auto north = Frame {at(0.f, 0.f, shedDepth.to), up, {0.f, 0.f, 1.f}};
    auto south = Frame::at(at(0.f, 0.f, shedDepth.from));
    auto west = Frame {at(shed.from, 0.f, 0.f), up, {1.f, 0.f, 0.f}};
    auto east = Frame {at(shed.to, 0.f, 0.f), up, {-1.f, 0.f, 0.f}};

    addBoards(builder, north, {-entrance.from, -across.from}, ground);
    addBoards(builder, north, {-entrance.to, -entrance.from}, shedEntranceTop);
    addBoards(builder, north, {-across.to, -entrance.to}, ground);
    addBoards(builder, south, across, ground);
    addBoards(builder, west, {-shedDepth.to, -shedDepth.from}, ground);
    addBoards(builder, east, shedDepth, ground);

    builder.inFrame(
        alongShed,
        [&]
        {
            auto low = shedDepth.from - shedEaves;
            auto high = shedDepth.to + shedEaves;
            builder.addPrism({{-high, shedRoofAt(high)},
                              {-low, shedRoofAt(low)},
                              {-low, shedRoofAt(low) + shedRoof},
                              {-high, shedRoofAt(high) + shedRoof}},
                             {shed.from - shedEaves, shed.to + shedEaves},
                             roofing);
        });

    // The entrance's frame, through the wall between the ends of the parapet.
    constexpr auto reveal = 0.01f;
    constexpr auto depth = Range {shedRoomDepth.to - 0.02f, shedDepth.to + 0.1f};
    constexpr auto lintel = shedEntranceTop - reveal;

    builder.addBlock({entrance.from - shedPost, entrance.from + reveal},
                     {below, lintel},
                     depth,
                     frameTimber);
    builder.addBlock({entrance.to - reveal, entrance.to + shedPost},
                     {below, lintel},
                     depth,
                     frameTimber);
    builder.addBlock({entrance.from - shedPost, entrance.to + shedPost},
                     {lintel, lintel + shedPost},
                     depth,
                     frameTimber);
}

void addFieldsDoor(CanalBuilder& builder)
{
    constexpr auto reveal = 0.01f;
    constexpr auto post = 0.09f;
    constexpr auto jamb = fieldsDoorHalfWidth + reveal;
    constexpr auto lintel = fieldsDoorHeight + reveal;
    constexpr auto depth = Range {-0.05f, 0.02f};

    builder.inFrame(
        canalFieldsDoor(),
        [&]
        {
            builder.addBlock(
                {-jamb - post, -jamb}, {-0.1f, lintel}, depth, frameTimber);
            builder.addBlock(
                {jamb, jamb + post}, {-0.1f, lintel}, depth, frameTimber);
            builder.addBlock({-jamb - post, jamb + post},
                             {lintel, lintel + post},
                             depth,
                             frameTimber);

            // All of the leaf is inside what a passage cuts away.
            constexpr auto boards = 5;
            constexpr auto leaf = fieldsDoorHalfWidth - reveal;
            constexpr auto board = leaf * 2.f / (float) boards;
            constexpr auto top = fieldsDoorHeight - reveal;

            for (auto index = 0; index < boards; ++index)
            {
                auto from = -leaf + board * (float) index;
                builder.addBlock({from, from + board},
                                 {reveal, top},
                                 {-0.03f, 0.02f},
                                 {0.4f + 0.05f * (float) (index % 2), Medium::Wood});
            }

            for (auto share: {0.18f, 0.78f})
                builder.addBlock({-leaf + 0.03f, leaf - 0.2f},
                                 {top * share, top * share + 0.05f},
                                 {-0.04f, -0.02f},
                                 iron);

            builder.addBlock({leaf - 0.13f, leaf - 0.09f},
                             {0.93f, 1.03f},
                             {-0.045f, -0.02f},
                             iron);
        });
}
} // namespace

Frame canalFieldsDoor()
{
    return {at(shedEntrance, yard, shedRoomDepth.from),
            {0.f, 1.f, 0.f},
            {0.f, 0.f, 1.f}};
}

void addShed(CanalBuilder& builder)
{
    addShedBody(builder);
    addShedBoards(builder);
    addFieldsDoor(builder);
}
} // namespace MissingFigure
