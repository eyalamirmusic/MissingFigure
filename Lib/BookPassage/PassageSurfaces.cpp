#include "PassageParts.h"

#include <algorithm>

namespace MissingFigure
{
namespace
{
constexpr auto wayLength = passageLength / (float) passageWayCount;
constexpr auto triggerLength = 0.8f;
constexpr auto triggerHeight = 2.4f;

float outerEdge(float along)
{
    return passageWidth(std::clamp(along, 0.f, passageLength)) - passageClearance;
}

float middleOf(float along)
{
    return (passageClearance + outerEdge(along)) * 0.5f;
}

// Straight between its two ends, which it shares exactly with its neighbours.
FloorPatch strip(const std::string& id, float from, float to)
{
    auto middle = (from + to) * 0.5f;
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame =
        passageSection(middle).movedTo(passageGroundPoint(middle, middleOf(middle)));

    auto add = [&](float along, float out)
    {
        auto local = floor.frame.pointToLocal(passageGroundPoint(along, out));
        floor.corners.add({local.x, -local.z});
    };

    add(from, outerEdge(from));
    add(from, passageClearance);
    add(to, passageClearance);
    add(to, outerEdge(to));
    return floor;
}

// The flight between two stations, as boxes one on another that are each as deep as
// the pieces in them.
void addFlightObstacles(BookPassage& passage, float from, float to)
{
    constexpr auto levels = Array<int, 5> {0, 4, 8, 13, upperBoardPiece + 1};

    auto start = passageSection(from).position;
    auto end = passageSection(to).position;
    auto frame =
        Frame::fromUpAndForward((start + end) * 0.5f, {0.f, 1.f, 0.f}, end - start);
    auto depth = std::min(passageDepth(from), passageDepth(to));

    auto addBlock = [&](int first, int last)
    {
        auto least = Vec2 {depth, 100.f};
        auto top = 0.f;

        for (auto piece = first; piece <= last; ++piece)
            for (auto along: {from, to})
                for (const auto& corner: pieceOutline(piece, along))
                {
                    least = {std::min(least.x, corner.x),
                             std::min(least.y, corner.y)};
                    top = std::max(top, corner.y);
                }

        auto centre =
            frame.pointAlong((least.x + depth) * 0.5f, (least.y + top) * 0.5f, 0.f);
        passage.cameraObstacles.add(
            {frame.movedTo(centre),
             {depth - least.x, top - least.y, length(end - start)}});
    };

    for (auto level = 0; level + 1 < levels.size(); ++level)
        addBlock(levels[level], levels[level + 1] - 1);

    addBlock(bindingPiece, bindingPiece);
}

PassageEnd endAt(const std::string& name, float along, bool facesBack, float scale)
{
    auto frame =
        passageSection(along).movedTo(passageGroundPoint(along, middleOf(along)));

    if (facesBack)
        frame.forward = -frame.forward;

    return {name,
            frame,
            {outerEdge(along) - passageClearance, triggerHeight, triggerLength},
            scale};
}
} // namespace

void addPassageSurfaces(BookPassage& passage)
{
    auto add = [&](const FloorPatch& floor)
    {
        passage.network.add(floor);
        addObstacle(passage.cameraObstacles, floor);
    };

    add(strip("passage.landing", -passageLandingLength, 0.f));

    for (auto way = 0; way < passageWayCount; ++way)
    {
        auto from = (float) way * wayLength;
        add(strip("passage.way." + std::to_string(way), from, from + wayLength));
        addFlightObstacles(passage, from, from + wayLength);
    }

    passage.network.joinMatchingEdges();

    constexpr auto half = triggerLength * 0.5f;
    passage.ends.add(
        endAt("passage.court", -passageLandingLength + half, true, 1.f));
    passage.ends.add(
        endAt("passage.desk", passageLength - half, false, passageDeskScale));
}
} // namespace MissingFigure
