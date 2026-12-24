#include "GardenBird.h"

#include "CanalLayout.h"
#include "CanalPlan.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
using namespace CanalPlan;

namespace
{
// Between its shoulders, above the foot of its arch. It turns about this.
constexpr auto middleHeight = 0.68f;

constexpr auto comesNear = 2.7f;

struct FlightKey
{
    float seconds = 0.f;

    // Of its middle, in the plan's x, y and d.
    Vec3 place;
};

// Straight out until its wings are clear of the arch, then through the room and the
// east arch, over the foot bridge and past the wheel.
const Vector<FlightKey>& flightKeys()
{
    static const auto keys = []
    {
        auto start = canalLayout().birdFrame.pointAlong(0.f, middleHeight, 0.f);
        auto from = Vec3 {start.x, start.y, -start.z};
        return Vector<FlightKey> {{0.f, from},
                                  {0.6f, from + Vec3 {0.f, 0.005f, -0.13f}},
                                  {1.1f, from + Vec3 {0.f, 0.03f, -0.38f}},
                                  {1.6f, {3.25f, 0.85f, 8.5f}},
                                  {2.2f, {3.95f, 1.3f, 7.95f}},
                                  {2.8f, {4.7f, 1.4f, 7.15f}},
                                  {3.4f, {5.f, 1.2f, 6.05f}},
                                  {4.f, {4.93f, 0.92f, 4.7f}},
                                  {4.6f, {5.05f, 0.95f, 3.f}},
                                  {5.5f, {5.6f, 1.45f, -0.4f}},
                                  {7.f, {6.f, 2.6f, -7.4f}},
                                  {9.f, {6.1f, 3.5f, -17.5f}},
                                  {12.f, {5.6f, 4.2f, -34.f}},
                                  {17.f, {5.f, 5.f, -65.f}},
                                  {22.f, {6.5f, 5.8f, -98.f}},
                                  {GardenBird::flight, {9.f, 6.5f, -132.f}}};
    }();

    return keys;
}

Vec3 slopeAt(const Vector<FlightKey>& keys, int key)
{
    if (key == 0)
        return {};

    const auto& before = keys[key - 1];
    const auto& after = keys[std::min(key + 1, keys.size() - 1)];
    return (after.place - before.place) * (1.f / (after.seconds - before.seconds));
}

Vec3 planPlaceAt(float seconds)
{
    const auto& keys = flightKeys();
    auto now = std::clamp(seconds, 0.f, GardenBird::flight);
    auto key = 0;

    while (key + 2 < keys.size() && keys[key + 1].seconds <= now)
        ++key;

    const auto& from = keys[key];
    const auto& to = keys[key + 1];
    auto length = to.seconds - from.seconds;
    auto t = (now - from.seconds) / length;
    auto t2 = t * t;
    auto t3 = t2 * t;
    return from.place * (2.f * t3 - 3.f * t2 + 1.f)
           + slopeAt(keys, key) * (length * (t3 - 2.f * t2 + t))
           + to.place * (3.f * t2 - 2.f * t3)
           + slopeAt(keys, key + 1) * (length * (t3 - t2));
}

Vec3 middleAt(float seconds)
{
    auto place = planPlaceAt(seconds);
    return at(place.x, place.y, place.z);
}

Vec3 speedAt(float seconds)
{
    constexpr auto near = 0.02f;
    return (middleAt(seconds + near) - middleAt(seconds - near)) * (0.5f / near);
}

struct WingPose
{
    // Out from the body in its own plane, and up from that.
    float spread = 0.f;
    float lift = 0.f;
};

constexpr auto strokesPerSecond = 2.1f;
constexpr auto widestStroke = 0.6f;

// 1 between the two times, easing over `soft` at either end.
float during(float seconds, float from, float to, float soft)
{
    return easeBetween(from, from + soft, seconds)
           * (1.f - easeBetween(to - soft, to, seconds));
}

// A few strokes to leave, none through the arch, a few more to climb, then a glide.
float strokeAt(float seconds)
{
    return widestStroke * during(seconds, 1.2f, 3.5f, 0.5f)
           + 0.5f * during(seconds, 4.9f, 9.f, 0.9f)
           + 0.35f * during(seconds, 12.f, 14.5f, 0.8f);
}

WingPose wingsAt(float seconds)
{
    auto peeling = 0.4f * during(seconds, 0.05f, 1.7f, 0.8f);
    auto gliding = 0.16f * easeBetween(1.f, 2.f, seconds);
    auto beat = std::sin(twoPi * strokesPerSecond * seconds);
    return {0.4f * easeBetween(1.1f, 2.f, seconds)
                + 0.6f * easeBetween(4.5f, 5.6f, seconds),
            peeling + gliding + strokeAt(seconds) * beat};
}

// When the wings start down for the time after `index` others.
float downstroke(int index)
{
    return ((float) index + 0.25f) / strokesPerSecond;
}
} // namespace

Frame GardenBird::frameAt(float seconds)
{
    if (seconds <= 0.f)
        return canalLayout().birdFrame;

    constexpr auto sky = Vec3 {0.f, 1.f, 0.f};
    constexpr auto outOfWall = Vec3 {0.f, 0.f, 1.f};

    // It climbs the wall it hung on, rolls level and leans into its turns.
    auto head = sky;
    auto turning = easeBetween(1.f, 2.2f, seconds);

    if (turning > 0.f)
        head =
            normalize(sky * (1.f - turning) + normalize(speedAt(seconds)) * turning);

    constexpr auto around = 0.35f;
    auto pull =
        (speedAt(seconds + around) - speedAt(seconds - around)) * (0.5f / around);
    pull.y = 0.f;
    auto level = normalize(sky + pull * 0.09f);
    auto rolling = easeBetween(1.3f, 2.6f, seconds);
    auto back = outOfWall * (1.f - rolling) + level * rolling;
    auto frame = Frame::fromUpAndForward({}, head, -back);
    return frame.movedTo(middleAt(seconds) - frame.up * middleHeight);
}

MeshData GardenBird::meshAt(float seconds)
{
    if (seconds >= flight)
        return {};

    auto mesh = canalLayout().bird;

    if (seconds <= 0.f)
        return mesh;

    constexpr auto shoulder = Vec2 {0.07f, 0.86f};
    auto wings = wingsAt(seconds);

    // Lost in the distance rather than put out.
    auto size = 1.f - easeBetween(flight - 5.f, flight, seconds);

    for (auto& vertex: mesh.vertices)
    {
        auto& place = vertex.position;
        auto side = place.x < 0.f ? -1.f : 1.f;
        auto share = easeBetween(0.045f, 0.17f, std::abs(place.x));
        auto spreading = turnZ(side * wings.spread * share);
        auto lifting = turnY(-side * wings.lift * share);
        auto hinge = Vec3 {side * shoulder.x, shoulder.y, 0.f};
        auto turned = lifting * spreading;

        place = hinge + turned * (place - hinge);
        vertex.normal = turned * vertex.normal;
        vertex.markDirection = turned * vertex.markDirection;

        auto middle = Vec3 {0.f, middleHeight, 0.f};
        place = middle + (place - middle) * size;
    }

    return mesh;
}

void GardenBird::step(const Vec3& player, float seconds)
{
    elapsedBefore = elapsed;

    // Not from the garden above it.
    auto isInRoom = -player.z > farWallBack && player.y < quay
                    && player.x > room.from && player.x < room.to;
    auto away = player - canalLayout().birdFrame.position;
    away.y = 0.f;

    if (isAway() || isCalled || (isInRoom && length(away) < comesNear))
        elapsed = std::min(elapsed + seconds, flight);
}

void GardenBird::addSounds(Vector<WorldSound>& sounds) const
{
    constexpr auto peelGain = 0.6f;
    constexpr auto strokeGain = 0.9f;

    // Too slight a stroke to hear, and too far away.
    constexpr auto faintest = 0.1f;
    constexpr auto heardUntil = 9.f;

    if (!isMoving())
        return;

    if (elapsedBefore <= 0.f)
        sounds.add({.kind = Audio::SoundKind::PageRustle,
                    .position = middleAt(0.f),
                    .gain = peelGain,
                    .variation = 0.2f});

    for (auto index = 0; downstroke(index) < heardUntil; ++index)
    {
        auto time = downstroke(index);
        auto strength = strokeAt(time);

        if (elapsedBefore < time && time <= elapsed && strength > faintest)
            sounds.add({.kind = Audio::SoundKind::WingBeat,
                        .position = middleAt(time),
                        .gain = strokeGain * strength / widestStroke,
                        .variation = 0.3f});
    }
}
} // namespace MissingFigure
