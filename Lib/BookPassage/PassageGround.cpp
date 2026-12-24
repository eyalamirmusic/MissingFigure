#include "PassageParts.h"
#include "PassageSweep.h"

#include <algorithm>

namespace MissingFigure
{
namespace
{
constexpr auto slabThickness = 0.2f;
constexpr auto flagLength = 0.7f;
constexpr auto bandsPerFlag = 7;

// Sides of the outline: under, the far edge, the ground beneath the flight, then the
// rows of flagstones from the flight outward, and the near edge.
constexpr auto rowCount = 4;
constexpr auto hiddenSide = 2;
constexpr auto firstRow = hiddenSide + 1;
constexpr auto sideCount = firstRow + rowCount + 1;

bool isTop(int side)
{
    return side >= hiddenSide && side < firstRow + rowCount;
}

PieceOutline groundOutline(float along)
{
    auto inside = std::clamp(along, 0.f, passageLength);
    auto width = passageWidth(inside);
    auto depth = passageDepth(inside) + 0.1f;

    auto outline = PieceOutline {
        {-width, -slabThickness}, {depth, -slabThickness}, {depth, 0.f}, {0.f, 0.f}};

    for (auto row = 1; row <= rowCount; ++row)
        outline.add({-width * (float) row / (float) rowCount, 0.f});

    return outline;
}

float centreOfFlag(int flag)
{
    return -passageLandingLength + ((float) flag + 0.5f) * flagLength;
}

float groundTone(int side, int flag)
{
    if (!isTop(side))
        return 0.6f;

    auto uneven = 0.08f * unevenness(side * 31 + flag * 7);
    auto worn = passageEase(centreOfFlag(flag), 0.2f, 0.7f);
    return mixed(0.8f + uneven, passagePageTone, worn);
}

Medium groundMedium(int side, int flag)
{
    auto share = centreOfFlag(flag) / passageLength;
    auto changes = 0.5f + 0.1f * unevenness(side * 17 + flag * 3);
    return share < changes ? Medium::Stone : Medium::Paper;
}
} // namespace

void addPassageGround(BookPassage& passage)
{
    auto alongs = passageStations(
        -passageLandingLength, passageLength, flagLength / (float) bandsPerFlag);
    auto flagOf = [](int band) { return band / bandsPerFlag; };
    auto sweep = Sweep {};

    for (auto along: alongs)
    {
        sweep.frames.add(passageSection(along));
        sweep.outlines.add(groundOutline(along));
    }

    sweep.toneAt = [&](const SweepPlace& place)
    { return groundTone(place.side, flagOf(place.band)); };
    sweep.endToneAt = [](bool isLast) { return isLast ? 0.7f : 0.6f; };
    sweep.mediumAt = [&](int band, int side)
    { return groundMedium(side, flagOf(band)); };
    sweep.marksOf = [](int side)
    { return isTop(side) || side == 0 ? SweepMarks::Inward : SweepMarks::Upward; };
    sweep.faceOf = [&](int band, int side) { return isTop(side) ? flagOf(band) : 0; };
    sweep.objectId = passageGroundId;

    static_assert(sideCount == 8);

    auto first = passage.mesh.indices.size();
    addSweep(passage.mesh, sweep);
    passage.solids.add({"ground", first, passage.mesh.indices.size() - first});
}
} // namespace MissingFigure
