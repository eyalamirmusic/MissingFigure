#pragma once

#include <Core/Frame.h>

// Where everything is: x along the canal, y up, and d across it from the lip of the
// pier, which is -z.
namespace MissingFigure::CanalPlan
{
struct Range
{
    constexpr float length() const { return to - from; }
    constexpr float middle() const { return (from + to) * 0.5f; }

    float from = 0.f;
    float to = 0.f;
};

inline Vec3 at(float x, float y, float d)
{
    return {x, y, -d};
}

constexpr auto rise = 0.17f;

constexpr auto bed = -2.4f;
constexpr auto water = -1.45f;
constexpr auto quay = 0.f;
constexpr auto yard = rise * 6.f;
constexpr auto terrace = rise * 18.f;

constexpr auto spanReach = 3.2f;
constexpr auto spanHalfWidth = 1.15f;
constexpr auto farTread = rise * 8.f;
constexpr auto underside = farTread - 2.15f;

// The stair on the far bank.
constexpr auto farTreadDepth = Range {spanReach, spanReach + 0.42f};
constexpr auto farStairRun = 0.3f;
constexpr auto farStairSteps = 10;
constexpr auto farStairTop = farTreadDepth.to + farStairRun * 10.f;
constexpr auto stairSlot = 1.17f;

// The banks' faces.
constexpr auto westLip = -4.f;
constexpr auto pierSide = 3.5f;
constexpr auto spur = Range {-2.75f, -1.22f};
constexpr auto spurReach = 1.4f;

// The corbel from the spur to the margin of the panel's front, low enough for the
// finished stair to lie over it.
constexpr auto corbel = Range {-1.22f, -spanHalfWidth + 0.2f};
constexpr auto corbelDepth = Range {0.08f, 0.5f};
constexpr auto corbelTop = -0.045f;
constexpr auto farWall = 4.6f;
constexpr auto farWallBack = 5.1f;
constexpr auto eastWall = 9.f;
constexpr auto westEnd = -13.8f;
constexpr auto eastEnd = 18.f;
constexpr auto northEnd = 10.7f;

// The gate the panel stands in.
constexpr auto post = Range {1.2f, 1.62f};
constexpr auto postDepth = Range {-0.5f, -0.01f};
constexpr auto postHeight = 4.64f;

// The way in under the last tread: a few steps beside the span, a landing, and a
// flight down along the far wall.
constexpr auto branchFirstStep = 3;
constexpr auto branchSteps = 3;
constexpr auto branchOuter = 2.f;
constexpr auto branchLevel = rise * 6.f;
constexpr auto branchFlightRun = 0.27f;
constexpr auto branchFlightSteps = 11;
constexpr auto branchFlightFoot = branchOuter + branchFlightRun * 11.f;
constexpr auto ledgeEnd = 5.95f;
constexpr auto ledgeFront = 2.4f;
constexpr auto room = Range {-2.2f, 6.2f};
constexpr auto roomBack = 9.2f;
constexpr auto roomCeiling = 2.66f;

constexpr auto arcadeRadius = 0.85f;
constexpr auto arcadeCrown = 1.5f;
constexpr float arcadeCentres[] = {0.f, 2.5f, 4.9f};

// The bridge and the climb behind the mill.
constexpr auto bridge = Range {-18.1f, -15.7f};
constexpr auto bridgeFoot = 2.4f;
constexpr auto bridgeRun = 0.3f;
constexpr auto bridgeDeck = bridgeFoot + bridgeRun * 6.f;
constexpr auto lane = Range {15.6f, 17.6f};
constexpr auto laneRun = 0.32f;
constexpr auto laneFirstFoot = -11.f;
constexpr auto laneFirstTop = laneFirstFoot + laneRun * 6.f;
constexpr auto laneSecondFoot = -6.9f;
constexpr auto laneSecondTop = laneSecondFoot + laneRun * 6.f;
constexpr auto mill = Range {-15.2f, -7.4f};
constexpr auto millBack = 15.4f;

constexpr auto houseFront = -9.9f;
constexpr auto houseSide = 0.6f;
constexpr auto lowDoor = -7.f;

// The sheet at the west end, the doorway drawn on it, and the lean-to behind its wall,
// which is there to hold a passage.
constexpr auto sheetFace = westEnd + 0.38f;
constexpr auto shoreDoor = -6.7f;
constexpr auto shoreDoorHalfWidth = 0.525f;
constexpr auto shoreDoorHeight = 1.9f;
constexpr auto leanTo = Range {westEnd - 5.1f, westEnd - 0.25f};
constexpr auto leanToDepth = Range {-12.1f, -5.5f};
constexpr auto leanToLow = 2.75f;
constexpr auto leanToHigh = 4.f;

// The field shed behind the mill yard's parapet: a gap, a small room, and at its back
// the door to the fields. All behind and east of that door holds a passage.
constexpr auto yardParapet = Range {-18.45f, -18.11f};
constexpr auto shed = Range {9.6f, 15.8f};
constexpr auto shedDepth = Range {-25.4f, -18.45f};
constexpr auto shedRoom = Range {9.75f, 12.3f};
constexpr auto shedRoomDepth = Range {-20.35f, -18.65f};
constexpr auto shedCeiling = yard + 2.45f;
constexpr auto shedLow = yard + 2.55f;
constexpr auto shedHigh = yard + 3.f;
constexpr auto shedRoof = 0.1f;
constexpr auto shedEaves = 0.2f;

// Its open entrance, and the door in line with it.
constexpr auto shedEntrance = 10.6f;
constexpr auto shedEntranceHalfWidth = 0.6f;
constexpr auto shedEntranceTop = yard + 2.1f;
constexpr auto shedPost = 0.12f;
constexpr auto fieldsDoorHalfWidth = 0.525f;
constexpr auto fieldsDoorHeight = 1.9f;

// The underside of its roof.
constexpr float shedRoofAt(float d)
{
    return shedLow
           + (shedHigh - shedLow) * (d - shedDepth.from) / shedDepth.length();
}
} // namespace MissingFigure::CanalPlan
