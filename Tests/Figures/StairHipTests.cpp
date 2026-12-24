#include <Figures/Figure.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace StairHipChecks
{
constexpr auto treads = 9;

struct Stair
{
    float run = 0.3f;
    float rise = 0.18f;

    float length() const { return run * (float) treads; }

    float height(float along) const
    {
        auto tread = (int) std::floor(along / run) + 1;
        return rise * (float) std::clamp(tread, 0, treads);
    }

    // The even slope a body is carried on.
    float carried(float along) const
    {
        return rise / run * std::clamp(along + 0.5f * run, 0.f, length());
    }

    // Up the stair is -z.
    Frame bodyAt(float across, float along, const Vec3& forward) const
    {
        return Frame::fromUpAndForward(
            {across, carried(along), -along}, {0.f, 1.f, 0.f}, forward);
    }
};

struct Extremes
{
    void include(const Extremes& other)
    {
        rise = std::max(rise, other.rise);
        fall = std::max(fall, other.fall);
        lowest = std::min(lowest, other.lowest);
        slide = std::max(slide, other.slide);
        sink = std::max(sink, other.sink);
    }

    void print(const Stair& stair, const char* way, float rate) const
    {
        std::printf("  %.2f by %.2f %s at %3.0f Hz: hips up %.2f, down %.2f m/s, "
                    "lowest %.2f m, ball slides %.1f mm, sinks %.1f mm\n",
                    stair.run,
                    stair.rise,
                    way,
                    rate,
                    rise,
                    fall,
                    lowest,
                    slide * 1000.f,
                    sink * 1000.f);
    }

    void check(float fastestFall) const
    {
        nano::check(fall < fastestFall);
        nano::check(rise < Gait::fastestHipRise + 0.05f);
        nano::check(lowest > 0.55f);
        nano::check(slide < 0.002f);
        nano::check(sink < 0.002f);
    }

    // Of the hips in the world, metres a second, and how low over the slope.
    float rise = 0.f;
    float fall = 0.f;
    float lowest = 10.f;

    // Of the ball of a planted foot, from where it came down and into the tread.
    float slide = 0.f;
    float sink = 0.f;
};

// Follows the bones of someone taken along a stair.
class Climber
{
public:
    Climber(const Stair& stairToUse, const Frame& start)
        : stair(stairToUse)
    {
        figure.placeAt(start, [&](float forward, float right)
                       { return groundFrom(start, forward, right); });
        hips = hipsNow();
    }

    void advance(const Frame& frame, float seconds)
    {
        figure.advance(frame,
                       seconds,
                       [&](float forward, float right)
                       { return groundFrom(frame, forward, right); });

        auto before = hips;
        hips = hipsNow();

        auto speed = (hips - before) / seconds;
        worst.rise = std::max(worst.rise, speed);
        worst.fall = std::max(worst.fall, -speed);
        worst.lowest = std::min(worst.lowest, hips - frame.position.y);

        followFeet();
    }

    const Extremes& extremes() const { return worst; }

private:
    struct Mark
    {
        bool isSet = false;
        Vec3 at;
    };

    float groundFrom(const Frame& frame, float forward, float right) const
    {
        auto place = frame.pointAlong(right, 0.f, forward);
        return stair.height(-place.z) - frame.position.y;
    }

    float hipsNow() const
    {
        auto joints = figure.skeleton().place(figure.pose());
        return figure.frame().pointToWorld(joints.position(Joint::Pelvis)).y;
    }

    void followFeet()
    {
        auto joints = figure.skeleton().place(figure.pose());

        for (auto side: {Side::Left, Side::Right})
        {
            auto state = figure.gait().foot(side);
            auto& mark = marks[(int) side];
            auto isDown = !state.isSwinging && state.pitch <= 0.f;
            auto ball = figure.frame().pointToWorld(
                joints.position(jointOn(side, Joint::LeftToes)));

            if (isDown && mark.isSet)
                worst.slide = std::max(worst.slide, length(ball - mark.at));
            else
                mark.at = ball;

            mark.isSet = isDown;

            // The foot's own tread: a shoe may reach a little under the next nose.
            auto under = ball.y - figure.skeleton().ballHeight();

            if (isDown)
                worst.sink =
                    std::max(worst.sink, state.placement.position.y - under);
        }
    }

    Stair stair;
    Figure figure;
    float hips = 0.f;
    PerSide<Mark> marks {};
    Extremes worst;
};

// From one level to the other, at an angle across the stair.
Extremes walked(
    const Stair& stair, bool isUp, float rate, float speed, float before, float angle)
{
    auto way = isUp ? 1.f : -1.f;
    auto forward = Vec3 {std::sin(angle), 0.f, -way * std::cos(angle)};
    auto along = isUp ? -before : stair.length() + before;
    auto end = isUp ? stair.length() + 1.5f : -1.5f;

    auto bodyNow = [&]
    { return stair.bodyAt(-along * forward.x / forward.z, along, forward); };

    auto climber = Climber {stair, bodyNow()};

    while ((end - along) * way > 0.f)
    {
        along += way * speed * std::cos(angle) / rate;
        climber.advance(bodyNow(), 1.f / rate);
    }

    return climber.extremes();
}

// Stands on the stair looking some other way, then turns and goes, as a player does.
Extremes setOff(const Stair& stair, bool isUp, float rate, float from, float turn)
{
    constexpr auto acceleration = 5.f;
    constexpr auto turning = 8.f;
    constexpr auto walkingSpeed = 1.1f;

    auto way = isUp ? 1.f : -1.f;
    auto seconds = 1.f / rate;
    auto along = from;
    auto angle = turn;
    auto speed = 0.f;

    auto bodyNow = [&]
    {
        return stair.bodyAt(
            0.f, along, {std::sin(angle), 0.f, -way * std::cos(angle)});
    };

    auto climber = Climber {stair, bodyNow()};

    while (along > -1.f && along < stair.length() + 1.f)
    {
        speed = std::min(walkingSpeed, speed + acceleration * seconds);
        angle -= std::clamp(angle, -turning * seconds, turning * seconds);
        along += way * speed * seconds;
        climber.advance(bodyNow(), seconds);
    }

    return climber.extremes();
}

const auto stairs = Array<Stair, 5> {Stair {0.3f, 0.18f},
                                     Stair {0.27f, 0.17f},
                                     Stair {0.32f, 0.17f},
                                     Stair {0.25f, 0.2f},
                                     Stair {0.42f, 0.2f}};
} // namespace StairHipChecks

auto tStairHipWalk = test("Figures/theHipsComeDownEvenlyOnTheStairs") = []
{
    using namespace StairHipChecks;

    for (const auto& stair: stairs)
        for (auto isUp: {true, false})
            for (auto rate: {30.f, 144.f})
            {
                auto worst = Extremes {};

                for (auto speed: {0.5f, 0.8f, 1.1f, 1.4f})
                    for (auto angle: {0.f, 0.5f})
                        for (auto start = 0; start < 6; ++start)
                            worst.include(walked(stair,
                                                 isUp,
                                                 rate,
                                                 speed,
                                                 1.5f + 0.1f * (float) start,
                                                 angle));

                worst.print(stair, isUp ? "up" : "down", rate);

                // The steepest stair alone carries a body down at 1.1 m/s.
                worst.check(2.4f);
            }
};

auto tStairHipSetOff = test("Figures/theHipsComeDownEvenlySettingOffOnAStair") = []
{
    using namespace StairHipChecks;

    for (const auto& stair: stairs)
        for (auto isUp: {true, false})
            for (auto rate: {30.f, 144.f})
            {
                auto worst = Extremes {};

                for (auto turn: {-2.4f, -1.2f, 0.f, 1.2f, 2.4f})
                    for (auto start = 0; start < 12; ++start)
                        worst.include(setOff(stair,
                                             isUp,
                                             rate,
                                             stair.run * (3.f + (float) start / 4.f),
                                             turn));

                worst.print(stair, isUp ? "off up" : "off down", rate);

                // A tread chosen in the middle of a step leaves less time for it.
                worst.check(3.6f);
            }
};
