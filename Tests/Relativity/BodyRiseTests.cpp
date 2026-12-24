#include <Relativity/CourtGround.h>
#include <Relativity/PlayableRelativity.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace BodyRiseChecks
{
// Nobody else there, and as in the game a player who might change.
PlayableSetup emptyCourt()
{
    static const auto court = PlayableRelativity {};

    auto setup = PlayableSetup {};
    setup.network = playersGround();
    setup.start = court.description().start;
    setup.openingCamera = court.description().openingCamera;
    setup.playerForms = PlayerForms {.change = [](const Vec3&) { return 0.f; }};
    return setup;
}

Vector<RouteStop> backTo(const WalkerPose& start, const Vector<RouteStop>& stops)
{
    auto result = Vector<RouteStop> {};

    for (auto index = stops.size() - 2; index >= 0; --index)
        result.add(stops[index]);

    result.add({start.patch, start.position});
    return result;
}

struct Hips
{
    static Hips of(const Frame& body, const Figure& figure)
    {
        auto placed = figure.skeleton().place(figure.pose());
        auto local = placed.frame(Joint::Pelvis).position;
        return {body.up, body.pointToWorld(local), local.y};
    }

    Vec3 up;
    Vec3 position;
    float above = 0.f;
};

// There and back, metres a second, and how low the hips came over the ground.
struct Extremes
{
    float rise = 0.f;
    float fall = 0.f;
    float lowest = 10.f;
};

Extremes walkedHips(const Vector<RouteStop>& stops,
                    float rate,
                    const char* name,
                    bool isChanging)
{
    auto setup = emptyCourt();

    if (!isChanging)
        setup.playerForms.reset();

    auto place = PlayablePlace {std::move(setup)};
    auto start = place.walker().pose();
    auto result = Extremes {};

    auto hips = [&]
    {
        const auto* body = place.changingBody();
        return Hips::of(place.walker().frame(),
                        body ? body->walkingPerson() : place.playerFigure());
    };

    for (const auto& way: {stops, backTo(start, stops)})
    {
        auto guide = GuidedWalk {way};

        for (auto step = 0; step < (int) (150.f * rate); ++step)
        {
            auto input = PlayerInput {};
            input.move = guide.move(place);

            if (guide.isDone())
                break;

            auto before = hips();
            place.step(input, 1.f / rate);
            auto after = hips();
            auto rise = dot(after.position - before.position, after.up) * rate;

            result.rise = std::max(result.rise, rise);
            result.fall = std::max(result.fall, -rise);
            result.lowest = std::min(result.lowest, after.above);
        }

        check(guide.isDone());
    }

    std::printf("%s at %.0f Hz, %s: hips up %.2f, down %.2f m/s, lowest %.2f m\n",
                name,
                rate,
                isChanging ? "changing" : "person",
                result.rise,
                result.fall,
                result.lowest);
    return result;
}
} // namespace BodyRiseChecks

auto tBodyRise = test("Relativity/theHipsRiseEvenlyOnTheStairs") = []
{
    using namespace BodyRiseChecks;

    for (auto isChanging: {false, true})
        for (auto rate: {30.f, 60.f, 144.f})
        {
            auto look = [&](const Vector<RouteStop>& stops, const char* name)
            {
                auto hips = walkedHips(stops, rate, name, isChanging);
                check(hips.rise < 3.f);

                // Nor is a foot over an edge let down to where there is no ground.
                check(hips.lowest > 0.4f);
            };

            look(underTheRightFlight(), "third gravity");
            look(walkTo("exit.mill"), "mill");
            look(walkTo("garden"), "garden");
            look(walkTo("exit.book"), "book");
        }
};
