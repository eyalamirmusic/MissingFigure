#include "../Play/CameraReport.h"

#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace CalmCourtChecks
{
struct Change
{
    float fastestTurn = 0.f;
    float unseen = 0.f;
    float cramped = 0.f;
    float nearestWall = 100.f;
};

// From the first step up a cove until the walk is done and the view has come to rest.
Change changeOfGravity(const Vector<RouteStop>& stops, bool isReduced, float rate)
{
    constexpr auto longest = 150.f;
    constexpr auto resting = 5.f;

    auto place = PlayableRelativity {};
    auto walk = GuidedWalk {stops};
    auto tick = 1.f / rate;
    auto firstUp = place.walker().frame().up;
    auto hasLeft = false;
    auto rested = 0.f;
    auto result = Change {};
    place.setReducedRoll(isReduced);

    for (auto time = 0.f; time < longest && rested < resting; time += tick)
    {
        auto before = place.cameraView(1.f).frame;
        place.step({walk.move(place)}, tick);
        rested += walk.isDone() ? tick : 0.f;
        hasLeft |= dot(place.walker().frame().up, firstUp) < 0.999f;

        if (!hasLeft)
            continue;

        auto view = place.cameraView(1.f);
        auto turned = radians(CameraWalks::degreesTurned(before, view.frame));
        auto eye = view.frame.position;
        auto head = place.walker().frame().pointAlong(0.f, 1.5f, 0.f);

        result.fastestTurn = std::max(result.fastestTurn, turned / tick);
        result.unseen += CameraWalks::showsPlayer(place, view) ? 0.f : tick;
        result.cramped += distance(eye, head) < 0.6f ? tick : 0.f;
        result.nearestWall =
            std::min(result.nearestWall, CameraWalks::nearestObstacle(place, eye));
    }

    check(walk.isDone());
    check(hasLeft);

    std::printf("court at %.0f Hz, reduced %d: at most %.2f rad/s, unseen %.2f s, "
                "cramped %.2f s, eye to walls %.3f m\n",
                rate,
                (int) isReduced,
                result.fastestTurn,
                result.unseen,
                result.cramped,
                result.nearestWall);
    return result;
}
} // namespace CalmCourtChecks

using namespace CalmCourtChecks;

auto tCalmCourt = test("CalmCamera/aChangeOfGravityNeverTurnsTheViewFast") = []
{
    for (const auto* stops: {&overTheCove(), &underTheRightFlight()})
        for (auto rate: {30.f, 144.f})
        {
            auto usual = changeOfGravity(*stops, false, rate);
            auto calm = changeOfGravity(*stops, true, rate);

            check(calm.fastestTurn <= usual.fastestTurn);
            check(calm.fastestTurn <= FollowCamera::calmTurn * 1.01f);
            check(calm.unseen <= usual.unseen);
            check(calm.cramped <= usual.cramped);
            check(calm.nearestWall > 0.1f);
        }
};
