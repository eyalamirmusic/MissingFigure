#include <Canal/PlayableCanal.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace StandingUpChecks
{
// Of walking, from where the panel lets go: a little while it peels off the paper, and
// then the change.
constexpr auto personWithin = 1.3f;

// Of the span, whose far end is at 3.2.
constexpr auto personBefore = 2.75f;

const Vec3 onward {0.f, 0.f, -1.f};
const Vec3 homeward {0.f, 0.f, 1.f};

struct Body
{
    explicit Body(PlayablePlace& place)
    {
        constexpr auto playerMeshes = 6;
        place.bendMeshes(1.f);

        for (const auto& instance: place.instances(1.f))
            if (instance.meshIndex < playerMeshes)
                for (const auto& vertex:
                     place.meshes().dynamicMeshes[instance.meshIndex].vertices)
                    points.add(instance.transform.pointToWorld(vertex.position));

        for (const auto& point: points)
        {
            top = std::max(top, point.y);
            middle += point / (float) points.size();
        }
    }

    Vector<Vec3> points;
    Vec3 middle;
    float top = -1.e6f;
};

// Metres a second of what is drawn.
struct Fastest
{
    void see(const Body& before, const Body& now, float seconds)
    {
        top = std::max(top, std::abs(now.top - before.top) / seconds);

        // Another form is another mesh, whose points lie elsewhere on the same body.
        if (now.points.size() == before.points.size())
            middle =
                std::max(middle, distance(now.middle, before.middle) / seconds);
    }

    float top = 0.f;
    float middle = 0.f;
};

struct Rider
{
    Rider(float ticksPerSecond, bool isReduced)
        : tick(1.f / ticksPerSecond)
    {
        constexpr auto longest = 90.f;
        auto walk = CanalPuzzleWalk {};
        const auto& puzzle = *canal.missingSpan();
        canal.setReducedRoll(isReduced);

        for (auto time = 0.f; time < longest && !puzzle.isBuilt(); time += tick)
            canal.step(walk.next(canal, puzzle, tick), tick);

        check(puzzle.isBuilt());
        check(form() == 1.f);
        body = Body {canal};
    }

    float form() const { return canal.playerForm(); }
    float reach() const { return -canal.walker().frame().position.z; }

    void go(const Vec3& way)
    {
        const auto& view = canal.heading();
        auto from = canal.walker().frame().position;
        auto before = form();
        canal.step({.move = {dot(way, view.right()), dot(way, view.forward)}}, tick);
        walked += distance(from, canal.walker().frame().position);
        steepest = std::max(steepest, std::abs(form() - before) / tick);
        isFalling = isFalling && form() <= before;

        auto now = Body {canal};
        fastest.see(body, now, tick);
        body = std::move(now);
    }

    void go(const Vec3& way, float seconds)
    {
        for (auto time = 0.f; time < seconds; time += tick)
            go(way);
    }

    // Until there is no more of the lizard left than this.
    void goUntil(const Vec3& way, float formLeft)
    {
        constexpr auto longest = 12.f;

        for (auto time = 0.f; time < longest && form() > formLeft; time += tick)
            go(way);

        check(form() <= formLeft);
    }

    void checkPerson(const char* what)
    {
        std::printf("Canal: %s at %.0f Hz, a person %.2f m on, %.2f m along the "
                    "span\n",
                    what,
                    1.f / tick,
                    walked,
                    reach());
        check(form() == 0.f);
        check(walked < personWithin);
        check(reach() < personBefore);
    }

    // To the end of a walk as a person, as tall as anyone.
    void checkSmooth(const Vec3& way, float seconds)
    {
        go(way, seconds);
        check(form() == 0.f);
        check(body.top - canal.walker().frame().position.y > 1.5f);

        std::printf("Canal: the form changes by %.2f a second at most; the top "
                    "moves %.2f m/s, the middle %.2f\n",
                    steepest,
                    fastest.top,
                    fastest.middle);

        // At 144 Hz a jump of a few centimetres is faster than any of these.
        check(steepest < 1.2f);
        check(isFalling);
        check(fastest.top < 4.f);
        check(fastest.middle < 3.f);
    }

    PlayableCanal canal {false};
    float tick;
    Body body {canal};
    Fastest fastest;
    float walked = 0.f;
    float steepest = 0.f;
    bool isFalling = true;
};

template <typename Check>
void inEveryWay(Check&& checkRider)
{
    for (auto rate: {30.f, 144.f})
        for (auto isReduced: {false, true})
        {
            auto rider = Rider {rate, isReduced};
            checkRider(rider);
        }
}
} // namespace StandingUpChecks

using namespace StandingUpChecks;

auto standingUpOnward = test("Canal/standsUpSoonOnTheNewSpan") = []
{
    inEveryWay(
        [](Rider& rider)
        {
            rider.goUntil(onward, 0.f);
            check(rider.canal.walker().patchId() == "span.stair");
            rider.checkPerson("onward");
            rider.checkSmooth(onward, 2.f);
        });
};

auto standingUpStill = test("Canal/staysAsItIsWhileItStandsOnTheSpan") = []
{
    inEveryWay(
        [](Rider& rider)
        {
            // Off the paper, but no less of a lizard.
            rider.go({}, 2.f);
            check(rider.form() == 1.f);
            check(rider.walked == 0.f);

            rider.goUntil(onward, 0.5f);
            rider.go({}, 1.f);
            auto form = rider.form();
            auto top = rider.body.top;
            check(form > 0.1f && form <= 0.5f);

            rider.go({}, 2.f);
            check(rider.form() == form);
            check(std::abs(rider.body.top - top) < 0.001f);

            rider.goUntil(onward, 0.f);
            rider.checkPerson("after a rest");
            rider.checkSmooth(onward, 2.f);
        });
};

auto standingUpBack = test("Canal/standsUpWhicheverWayItGoes") = []
{
    for (auto turnsAt: {0.5f, 1.f})
        inEveryWay(
            [turnsAt](Rider& rider)
            {
                rider.goUntil(onward, turnsAt);
                rider.goUntil(homeward, 0.f);
                rider.checkPerson("turning back");

                // Over the pier, which made a lizard of them before.
                rider.checkSmooth(homeward, 4.f);
                check(rider.reach() < 0.f);
            });
};
