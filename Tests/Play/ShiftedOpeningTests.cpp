#include "CameraReport.h"

#include <Play/PlayPlace.h>

#include <NanoTest/NanoTest.h>

#include <optional>

using namespace nano;
using namespace MissingFigure;

namespace ShiftedOpenings
{
using namespace CameraWalks;

constexpr auto openingShift = -0.415f;

// From where the study is usually seen, but level, the ground brought in by the shift.
CameraView levelView()
{
    auto usual = playStudySetup().openingCamera;
    auto view = usual.toView();
    view.frame = usual.heading().movedTo(view.frame.position);
    view.verticalShift = openingShift;
    return view;
}

PlayableSetup shiftedSetup()
{
    auto setup = playStudySetup();
    setup.inhabitants.clear();
    setup.openingCamera = orbitFrom(levelView(), {0.f, 1.f, 0.f}, 12.f);
    return setup;
}

// Far enough to leave the opening behind, and home again.
const Vector<RouteStop>& roundTheFloor()
{
    static const auto stops = Vector<RouteStop> {{"floor", {0.f, 3.f}},
                                                 {"floor", {0.f, -2.f}},
                                                 {"floor", {0.f, 3.f}},
                                                 {"floor", {-0.6f, -1.6f}}};
    return stops;
}

Vec3 middleOf(const CameraView& view)
{
    return normalize(view.pointAt({}, 1.f, pictureAspect) - view.frame.position);
}

bool isAt(const CameraView& view, const CameraView& expected, float allowed)
{
    return nearlyEqual(view.frame, expected.frame, allowed)
           && std::abs(view.verticalFov - expected.verticalFov) < allowed
           && std::abs(view.verticalShift - expected.verticalShift) < allowed;
}

// How fast the picture changes from one drawn frame to the next, per second.
struct PictureWatch
{
    explicit PictureWatch(const CameraView& first)
        : last(first)
    {
    }

    void see(const CameraView& now, float seconds)
    {
        auto apart = length(middleOf(now) - middleOf(last));

        turning = std::max(turning, apart / seconds);
        shifting = std::max(
            shifting, std::abs(now.verticalShift - last.verticalShift) / seconds);
        moving = std::max(
            moving, distance(now.frame.position, last.frame.position) / seconds);
        last = now;
    }

    void print(const char* name) const
    {
        std::printf("%-12s turning %.3f, shifting %.3f, moving %.3f a second\n",
                    name,
                    turning,
                    shifting,
                    moving);
    }

    CameraView last;
    float turning = 0.f;
    float shifting = 0.f;
    float moving = 0.f;
};

bool showsHead(const PlayablePlace& place, const CameraView& view)
{
    auto head = place.walker().frame().pointAlong(0.f, 1.5f, 0.f);
    auto local = view.frame.pointToLocal(head);
    auto ahead = -local.z;
    auto halfHeight = std::tan(view.verticalFov * 0.5f);

    return ahead > 0.f && std::abs(local.y / ahead - view.middleRise()) < halfHeight
           && std::abs(local.x / ahead) < halfHeight * pictureAspect;
}

// Draws at a frame rate until `next` gives no more input.
template <typename Next>
PictureWatch
    draw(PlayablePlace& place, FixedTimestep& timestep, int rate, Next&& next)
{
    auto watch = PictureWatch {place.cameraView(timestep.blend())};
    auto isPlaying = true;
    auto isShown = true;

    while (isPlaying)
    {
        auto steps = timestep.advance(1.0 / (double) rate);

        for (auto step = 0; step < steps && isPlaying; ++step)
        {
            auto input = std::optional<PlayerInput> {next()};
            isPlaying = input.has_value();

            if (isPlaying)
                place.step(*input, walkStep);
        }

        auto view = place.cameraView(timestep.blend());
        watch.see(view, 1.f / (float) rate);
        isShown = isShown && showsHead(place, view);
    }

    check(isShown);
    return watch;
}

auto walkingOn(PlayablePlace& place, const Vector<RouteStop>& stops)
{
    constexpr auto longest = 60 * 120;

    return [&place, walk = GuidedWalk {stops}, steps = 0]() mutable
    {
        auto input = std::optional<PlayerInput> {};

        if (!walk.isDone() && ++steps < longest)
            input = PlayerInput {.move = walk.move(place)};

        return input;
    };
}

auto keeping(const PlayerInput& input, float seconds)
{
    return [input, left = (int) std::lround(seconds / walkStep)]() mutable
    { return left-- > 0 ? std::optional<PlayerInput> {input} : std::nullopt; };
}
} // namespace ShiftedOpenings

using namespace ShiftedOpenings;

auto tShiftedOrbit = test("Play/anOrbitKeepsThePicturesShift") = []
{
    auto view = levelView();
    auto orbit = orbitFrom(view, {0.f, 1.f, 0.f}, 12.f);
    check(orbit.verticalShift == openingShift);
    check(isAt(orbit.toView(), view, 1.e-5f));
};

auto tShiftedOpening = test("Play/aShiftedOpeningEasesToTheWalkingViewAndBack") = []
{
    for (auto rate: {30, 144})
    {
        auto place = PlayablePlace {shiftedSetup()};
        auto timestep = FixedTimestep {};

        auto composed = place.description().openingCamera.toView();
        check(place.cameraView(0.f).verticalShift == openingShift);
        check(place.cameraView(1.f).verticalShift == openingShift);
        check(isAt(place.cameraView(1.f), composed, 1.e-5f));

        draw(place, timestep, rate, keeping({}, 1.f));
        check(isAt(place.cameraView(1.f), composed, 1.e-5f));

        auto checkSmooth = [](const PictureWatch& watch, const char* name)
        {
            watch.print(name);
            check(watch.turning < 2.f);
            check(watch.shifting < 0.8f);
            check(watch.moving < 16.f);
        };

        checkSmooth(draw(place, timestep, rate, walkingOn(place, roundTheFloor())),
                    "walking");
        check(place.cameraView(1.f).verticalShift == 0.f);
        check(place.cameraView(1.f).verticalFov == radians(45.f));

        // Round to the composed heading as well, which takes longest.
        checkSmooth(draw(place, timestep, rate, keeping({.isStudying = true}, 6.f)),
                    "studying");
        check(isAt(place.cameraView(1.f), composed, 0.01f));
        check(place.cameraView(1.f).verticalShift == openingShift);

        checkSmooth(draw(place, timestep, rate, keeping({}, 3.f)), "released");
        check(place.cameraView(1.f).verticalShift == 0.f);
    }
};

// The shift going turns the middle of the picture as much as the camera does.
auto tShiftedCalm = test("Play/aShiftedPictureTurnsCalmly") = []
{
    // From close by it comes round corners quickly, here while there is still a shift.
    auto setup = shiftedSetup();
    setup.followDistance = 1.5f;
    setup.openingCamera.setTarget({-0.6f, 1.35f, 1.6f});
    setup.openingCamera.setYawAndPitch(0.f, 0.f);
    setup.openingCamera.setDistance(3.f);

    auto stops = Vector<RouteStop> {{"floor", {-0.6f, 1.2f}},
                                    {"floor", {1.4f, 1.2f}},
                                    {"floor", {1.4f, -2.f}},
                                    {"floor", {-0.6f, -2.f}}};

    auto fastest = [&](bool isReduced)
    {
        auto place = PlayablePlace {setup};
        place.setReducedRoll(isReduced);

        auto walk = walkingOn(place, stops);
        auto last = middleOf(place.cameraView(1.f));
        auto result = 0.f;

        while (auto input = walk())
        {
            place.step(*input, walkStep);
            auto view = place.cameraView(1.f);
            auto now = middleOf(view);

            if (view.verticalShift != 0.f)
                result = std::max(result, length(now - last) / walkStep);

            last = now;
        }

        check(place.cameraView(1.f).verticalShift == 0.f);
        return result;
    };

    auto usual = fastest(false);
    auto calm = fastest(true);
    std::printf("usual %.3f, calm %.3f radians a second\n", usual, calm);
    check(usual > FollowCamera::calmTurn);
    check(calm < FollowCamera::calmTurn * 1.01f);
};
