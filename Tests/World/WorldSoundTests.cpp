#include <World/FixedTimestep.h>
#include <World/StairStudy.h>
#include <World/WorldSound.h>

#include <NanoTest/NanoTest.h>

#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace WorldSoundTests
{
bool isNear(float value, float expected)
{
    return std::abs(value - expected) < 1.e-3f;
}

Audio::SoundEvent hear(const Frame& listener, const Vec3& position)
{
    return heardFrom(listener, {.position = position});
}

int footstepsAtFrameRate(double framesPerSecond, double seconds)
{
    auto place = StairStudy {};
    auto timestep = FixedTimestep {};
    auto count = 0;

    for (auto frame = 0; frame < (int) (framesPerSecond * seconds); ++frame)
    {
        auto steps = timestep.advance(1.0 / framesPerSecond);

        for (auto step = 0; step < steps; ++step)
            place.step({{0.f, 1.f}}, (float) FixedTimestep::secondsPerStep);

        count += (int) place.takeSounds().size();
    }

    return count;
}
} // namespace WorldSoundTests

auto tSoundPan = test("WorldSound/panFollowsTheWayTheListenerFaces") = []
{
    using namespace WorldSoundTests;

    auto east = Vec3 {4.f, 0.f, 0.f};
    auto up = Vec3 {0.f, 1.f, 0.f};

    auto facing = [&](const Vec3& forward)
    { return Frame::fromUpAndForward({}, up, forward); };

    check(isNear(hear(facing({0.f, 0.f, -1.f}), east).pan, 1.f));
    check(isNear(hear(facing({0.f, 0.f, 1.f}), east).pan, -1.f));
    check(isNear(hear(facing({1.f, 0.f, 0.f}), east).pan, 0.f));
    check(isNear(hear(facing({-1.f, 0.f, 0.f}), east).pan, 0.f));
};

auto tSoundSideways = test("WorldSound/panHoldsWhenUpIsSideways") = []
{
    using namespace WorldSoundTests;

    auto listener =
        Frame::fromUpAndForward({1.f, 1.f, 1.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, -1.f});

    // With +x up and facing -z, world down is on the right.
    check(isNear(hear(listener, {1.f, -2.f, 1.f}).pan, 1.f));
    check(isNear(hear(listener, {1.f, 4.f, 1.f}).pan, -1.f));
    check(isNear(hear(listener, {4.f, 1.f, 1.f}).pan, 0.f));
};

auto tSoundDistance = test("WorldSound/distanceIsFromTheListener") = []
{
    using namespace WorldSoundTests;

    auto sound = Vec3 {4.f, 2.f, 4.f};

    for (const auto& up: {Vec3 {0.f, 1.f, 0.f}, Vec3 {1.f, 0.f, 0.f}})
        for (const auto& forward: {Vec3 {0.f, 0.f, -1.f}, Vec3 {0.f, 0.f, 1.f}})
        {
            auto listener = Frame::fromUpAndForward({1.f, 2.f, 0.f}, up, forward);
            check(isNear(hear(listener, sound).distance, 5.f));
        }
};

auto tSoundClose = test("WorldSound/aSoundAtTheListenerIsInTheMiddle") = []
{
    using namespace WorldSoundTests;

    check(hear({}, {}).pan == 0.f);
    check(hear({}, {}).distance == 0.f);
    check(isNear(hear({}, {0.25f, 0.f, 0.f}).pan, 0.25f));
};

auto tSoundCarried = test("WorldSound/hearingKeepsKindGainAndVariation") = []
{
    auto event = heardFrom({},
                           {.kind = Audio::SoundKind::DoorLatch,
                            .position = {0.f, 0.f, -3.f},
                            .gain = 0.6f,
                            .variation = -0.4f});

    check(event.kind == Audio::SoundKind::DoorLatch);
    check(event.gain == 0.6f);
    check(event.variation == -0.4f);
};

auto tFootstepRate = test("StairStudy/footstepsFollowDistanceNotFrameRate") = []
{
    using namespace WorldSoundTests;

    // 2.4 m/s for 5 s is 12 m, and 17 whole paces of 0.7 m.
    for (auto framesPerSecond: {30.0, 60.0, 144.0, 240.0})
        check(footstepsAtFrameRate(framesPerSecond, 5.0) == 17);
};

auto tFootstepStill = test("StairStudy/standingStillIsSilent") = []
{
    auto place = StairStudy {};

    for (auto step = 0; step < 600; ++step)
        place.step({}, 1.f / 120.f);

    check(place.takeSounds().empty());
};

auto tFootstepDrain = test("StairStudy/takingSoundsEmptiesTheQueue") = []
{
    auto place = StairStudy {};

    for (auto step = 0; step < 120; ++step)
        place.step({{0.f, 1.f}}, 1.f / 120.f);

    auto sounds = place.takeSounds();

    check(sounds.size() == 3);
    check(place.takeSounds().empty());

    for (const auto& sound: sounds)
        check(sound.kind == Audio::SoundKind::FootstepStone);
};
