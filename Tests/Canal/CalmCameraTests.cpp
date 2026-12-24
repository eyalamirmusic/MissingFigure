#include <Canal/PlayableCanal.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace CalmCameraChecks
{
constexpr auto aspect = 16.f / 9.f;

float angleBetween(const Frame& before, const Frame& after)
{
    auto turned = (before.inverse() * after).rotation();
    return 2.f * std::atan2(length(turned.xyz()), std::abs(turned.w));
}

// How far from the middle of the picture, 1 being its edge; behind it is far out.
float offCentre(const CameraView& view, const Vec3& position)
{
    auto clip = view.viewProjectionMatrix(aspect)
                * Vec4 {position.x, position.y, position.z, 1.f};

    if (clip.w <= 0.f)
        return 100.f;

    return std::max(std::abs(clip.x), std::abs(clip.y)) / clip.w;
}

void walkToTheFold(PlayableCanal& canal, float tick)
{
    constexpr auto longest = 60.f;

    auto walk = CanalPuzzleWalk {};
    const auto& puzzle = *canal.missingSpan();

    for (auto time = 0.f; time < longest && puzzle.phase() != BridgePhase::Folding;
         time += tick)
        canal.step(walk.next(canal, puzzle, tick), tick);

    check(puzzle.phase() == BridgePhase::Folding);
}

// From the press until the view has long come to rest over the finished stair.
struct Ride
{
    float fastestTurn = 0.f;
    float fastestEye = 0.f;
    float mostOffCentre = 0.f;
    float unseen = 0.f;
    float nearestWall = 100.f;

    // Of the last step: radians a second, and how far the horizon is from level.
    float endTurn = 0.f;
    float endTilt = 0.f;
};

Ride ride(bool isReduced, float ticksPerSecond)
{
    constexpr auto longest = 60.f;
    constexpr auto resting = 8.f;

    // The middle of a lizard, which the player is.
    constexpr auto middle = 0.15f;

    auto canal = PlayableCanal {false};
    auto tick = 1.f / ticksPerSecond;
    canal.setReducedRoll(isReduced);
    walkToTheFold(canal, tick);

    auto result = Ride {};
    auto before = canal.cameraView(1.f).frame;
    auto rested = 0.f;

    for (auto time = 0.f; time < longest && rested < resting; time += tick)
    {
        canal.step({}, tick);

        auto view = canal.cameraView(1.f);
        auto body = canal.playerFrame();
        auto off = offCentre(view, body.position + body.up * middle);
        auto turn = angleBetween(before, view.frame) / tick;
        auto eye = distance(before.position, view.frame.position) / tick;

        result.fastestTurn = std::max(result.fastestTurn, turn);
        result.fastestEye = std::max(result.fastestEye, eye);
        result.mostOffCentre = std::max(result.mostOffCentre, off);
        result.unseen += off > 1.f || !canal.isPlayerDrawn(1.f) ? tick : 0.f;

        for (const auto& obstacle: canal.description().cameraObstacles)
            result.nearestWall = std::min(result.nearestWall,
                                          obstacle.distanceTo(view.frame.position));

        before = view.frame;
        result.endTurn = turn;
        rested += canal.missingSpan()->isBuilt() ? tick : 0.f;
    }

    result.endTilt = std::abs(dot(before.right(), canal.playerFrame().up));

    std::printf("fold at %.0f Hz, reduced %d: at most %.2f rad/s, eye %.2f m/s, off "
                "centre %.2f, unseen %.2f s, eye to walls %.3f m\n",
                ticksPerSecond,
                (int) isReduced,
                result.fastestTurn,
                result.fastestEye,
                result.mostOffCentre,
                result.unseen,
                result.nearestWall);
    return result;
}
} // namespace CalmCameraChecks

using namespace CalmCameraChecks;

auto tCalmFold = test("CalmCamera/theFoldNeverTurnsTheViewFast") = []
{
    for (auto ticksPerSecond: {30.f, 144.f})
    {
        auto usual = ride(false, ticksPerSecond);
        auto calm = ride(true, ticksPerSecond);

        check(calm.fastestTurn <= usual.fastestTurn);
        check(calm.fastestTurn <= FollowCamera::calmTurn * 1.01f);
        check(calm.unseen == 0.f);
        check(calm.nearestWall > 0.1f);

        // Late, but there.
        check(calm.endTurn < radians(1.f));
        check(calm.endTilt < radians(1.f));
    }
};

auto tCalmLook = test("CalmCamera/lookingRoundIsNeverHeldBack") = []
{
    // Radians a step, many times as fast as the view may turn by itself.
    constexpr auto looked = 0.1f;

    auto canal = PlayableCanal {false};
    auto tick = 1.f / 30.f;
    canal.setReducedRoll(true);
    walkToTheFold(canal, tick);

    for (auto step = 0; step < 60; ++step)
    {
        canal.step({}, tick);

        auto before = canal.cameraView(1.f).frame;
        canal.look({looked, 0.f});
        auto after = canal.cameraView(1.f).frame;
        check(std::abs(angleBetween(before, after) - looked) < 2.e-3f);

        // And not taken back.
        canal.step({}, tick);
        check(angleBetween(after, canal.cameraView(1.f).frame)
              <= FollowCamera::calmTurn * tick * 1.01f);
    }
};
