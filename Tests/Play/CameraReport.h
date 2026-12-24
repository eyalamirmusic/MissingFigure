#pragma once

#include <Play/GuidedWalk.h>
#include <World/FixedTimestep.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

// What the picture is like over a whole walk.
namespace CameraWalks
{
using namespace MissingFigure;

constexpr auto walkStep = (float) FixedTimestep::secondsPerStep;
constexpr auto pictureAspect = 16.f / 9.f;

inline float degreesTurned(const Frame& a, const Frame& b)
{
    auto turn = a.rotation().conjugate() * b.rotation();
    return 2.f * std::atan2(length(turn.xyz()), std::abs(turn.w)) * 180.f / pi;
}

inline float nearestObstacle(const PlayablePlace& place, const Vec3& point)
{
    auto least = 1.e6f;

    for (const auto& obstacle: place.description().cameraObstacles)
        least = std::min(least, obstacle.distanceTo(point));

    return least;
}

struct Coverage
{
    // Shares of the picture.
    float wall = 0.f;
    float player = 0.f;
};

inline Coverage coverageOf(const PlayablePlace& place, const CameraView& view)
{
    constexpr auto near = 0.5f;
    constexpr auto columns = 9;
    constexpr auto rows = 5;
    constexpr auto bodyRadius = 0.2f;
    constexpr auto share = 1.f / (float) (columns * rows);

    auto nearby = Vector<CameraObstacle> {};
    auto eye = view.frame.position;

    for (const auto& obstacle: place.description().cameraObstacles)
        if (obstacle.distanceTo(eye) < near)
            nearby.add(obstacle);

    auto feet = place.walker().frame();
    auto tall = std::tan(view.verticalFov * 0.5f);
    auto result = Coverage {};

    for (auto column = 0; column < columns; ++column)
        for (auto row = 0; row < rows; ++row)
        {
            auto x = 2.f * ((float) column + 0.5f) / (float) columns - 1.f;
            auto y = 2.f * ((float) row + 0.5f) / (float) rows - 1.f;
            auto ray =
                normalize(view.frame.forward
                          + view.frame.right() * (x * tall * pictureAspect)
                          + view.frame.up * (y * tall));

            if (clearDistance(nearby, eye, ray, near, 0.f) < near)
                result.wall += share;

            for (auto height: {0.2f, 0.5f, 0.8f, 1.1f, 1.4f, 1.6f})
            {
                auto way = feet.pointAlong(0.f, height, 0.f) - eye;

                if (dot(way, ray) > 0.f && length(cross(way, ray)) < bodyRadius)
                {
                    result.player += share;
                    break;
                }
            }
        }

    return result;
}

// Whether the head or the chest is in the picture.
inline bool showsPlayer(const PlayablePlace& place, const CameraView& view)
{
    auto feet = place.walker().frame();
    auto tall = std::tan(view.verticalFov * 0.5f);

    for (auto height: {1.55f, 1.3f, 1.f})
        for (auto aside: {-0.15f, 0.f, 0.15f})
        {
            auto body =
                feet.pointAlong(0.f, height, 0.f) + view.frame.right() * aside;
            auto local = view.frame.pointToLocal(body);

            if (local.z < 0.f && std::abs(local.y) < -local.z * tall
                && std::abs(local.x) < -local.z * tall * pictureAspect)
                return true;
        }

    return false;
}

struct CameraReport
{
    explicit CameraReport(const PlayablePlace& placeToWatch,
                          const Frame& toSteady = {})
        : place(placeToWatch)
        , last(toSteady * place.cameraView(1.f).frame)
        , everything(place.instances(1.f).size())
    {
    }

    // `toSteady` takes the place's coordinates to some that last, when those of the
    // place are exchanged on the way.
    void seeStep(const Frame& toSteady = {})
    {
        constexpr auto sampledEvery = 12;

        auto view = place.cameraView(1.f);
        auto now = view.frame;
        auto head = place.walker().frame().pointAlong(0.f, 1.5f, 0.f);

        seconds += walkStep;
        away = distance(now.position, head);
        clearance = std::min(clearance, nearestObstacle(place, now.position));
        isDrawn = place.instances(1.f).size() >= everything;

        now = toSteady * now;
        moved = distance(now.position, last.position);
        turned = degreesTurned(now, last);
        last = now;

        if (moved > mostMoved)
        {
            mostMoved = moved;
            movedAt = seconds;
        }

        if (turned > mostTurned)
        {
            mostTurned = turned;
            turnedAt = seconds;
        }

        closest = std::min(closest, away);
        cramped += away < 0.6f ? walkStep : 0.f;
        hidden += isDrawn ? 0.f : walkStep;
        unseen += showsPlayer(place, view) ? 0.f : walkStep;

        if (steps++ % sampledEvery != 0)
            return;

        coverage = coverageOf(place, view);
        ++samples;
        wall += coverage.wall;
        walled += coverage.wall > 0.5f ? walkStep * sampledEvery : 0.f;
        filled += coverage.player > 0.35f ? walkStep * sampledEvery : 0.f;
    }

    void seeFrame(float blend)
    {
        clearance = std::min(
            clearance,
            nearestObstacle(place, place.cameraView(blend).frame.position));
    }

    float wallShare() const { return wall / (float) std::max(samples, 1); }

    void print(const std::string& name) const
    {
        std::printf("%-18s %5.1f s | near %4.1f hidden %4.1f unseen %4.1f | wall "
                    "%4.1f%%, half %4.1f s | filled %4.1f s | %.3f m at %.1f, "
                    "%.2f deg at %.1f | clear %.3f, closest %.2f\n",
                    name.c_str(),
                    seconds,
                    cramped,
                    hidden,
                    unseen,
                    wallShare() * 100.f,
                    walled,
                    filled,
                    mostMoved,
                    movedAt,
                    mostTurned,
                    turnedAt,
                    clearance,
                    closest);
    }

    const PlayablePlace& place;
    Frame last;
    int everything = 0;

    // Of the last step.
    float moved = 0.f;
    float turned = 0.f;
    float away = 0.f;
    bool isDrawn = true;
    Coverage coverage;

    // Of them all; times are in seconds.
    float seconds = 0.f;
    float mostMoved = 0.f;
    float movedAt = 0.f;
    float mostTurned = 0.f;
    float turnedAt = 0.f;
    float clearance = 1.e6f;
    float closest = 1.e6f;

    // Nearer the head than 0.6 m, not drawn, and drawn outside the picture.
    float cramped = 0.f;
    float hidden = 0.f;
    float unseen = 0.f;

    // More than half wall, and more than a third player.
    float walled = 0.f;
    float filled = 0.f;

    int steps = 0;
    int samples = 0;
    float wall = 0.f;
};

// Walks without ever touching the view. `seen(blend)` once a frame. False when it
// does not get there.
template <typename Seen>
bool walkUnaided(PlayablePlace& place,
                 const Vector<RouteStop>& stops,
                 CameraReport& report,
                 int framesPerSecond,
                 Seen&& seen)
{
    constexpr auto longest = 200;

    auto walk = GuidedWalk {stops};
    auto timestep = FixedTimestep {};

    for (auto frame = 0; frame < longest * framesPerSecond; ++frame)
    {
        auto steps = timestep.advance(1.0 / (double) framesPerSecond);

        for (auto step = 0; step < steps; ++step)
        {
            place.step({walk.move(place)}, walkStep);
            report.seeStep();
        }

        report.seeFrame(timestep.blend());
        seen(timestep.blend());

        if (walk.isDone())
            return true;
    }

    return false;
}
} // namespace CameraWalks
