#include "LeadingFlock.h"

#include <Figures/Curves.h>

#include <cmath>

namespace MissingFigure
{
namespace
{
// Of the leader, ahead of who follows. The rest are behind it: right, up, back.
constexpr auto lead = 34.f;
constexpr Vec3 places[] = {{0.f, 0.f, 0.f},
                           {-4.5f, 0.6f, 4.f},
                           {4.8f, -0.5f, 5.f},
                           {-9.f, 1.2f, 9.f},
                           {9.4f, 0.3f, 10.f}};

constexpr auto fastest = 26.f;

Vec3 between(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, float t)
{
    return (b * 2.f + (c - a) * t + (a * 2.f - b * 5.f + c * 4.f - d) * (t * t)
            + (b * 3.f - a - c * 3.f + d) * (t * t * t))
           * 0.5f;
}
} // namespace

FlockWay::FlockWay(const Vector<Vec3>& through)
{
    constexpr auto fine = 200;

    auto last = through.size() - 1;
    auto place = through[0];
    places.add(place);

    for (auto piece = 0; piece < last; ++piece)
        for (auto step = 1; step <= fine; ++step)
        {
            auto next = between(through[std::max(piece - 1, 0)],
                                through[piece],
                                through[piece + 1],
                                through[std::min(piece + 2, last)],
                                (float) step / (float) fine);

            if (distance(next, places.back()) >= spacing)
                places.add(places.back()
                           + normalize(next - places.back()) * spacing);
        }
}

Vec3 FlockWay::at(float along) const
{
    auto place = std::clamp(along / spacing, 0.f, (float) places.size() - 1.001f);
    auto index = (int) place;
    return lerp(places[index], places[index + 1], place - (float) index);
}

Vec3 FlockWay::directionAt(float along) const
{
    constexpr auto reach = 4.f;
    auto middle = std::clamp(along, reach, length() - reach);
    return normalize(at(middle + reach) - at(middle - reach));
}

float FlockWay::nearestTo(const Vec3& place) const
{
    auto nearest = 0;

    for (auto index = 1; index < places.size(); ++index)
        if (distance(places[index], place) < distance(places[nearest], place))
            nearest = index;

    return (float) nearest * spacing;
}

LeadingFlock::LeadingFlock(const BirdLook& look, const Vector<Vec3>& through)
    : line(through)
    , model(look)
    , bird(model.meshAt({}))
{
}

void LeadingFlock::step(const Vec3& follower,
                        bool isWanted,
                        float limit,
                        float seconds)
{
    constexpr auto comeSeconds = 1.2f;
    constexpr auto easeSeconds = 0.5f;

    before = now;
    now.seconds += seconds;

    auto toShare = isWanted ? 1.f : 0.f;
    auto most = seconds / comeSeconds;
    now.share += std::clamp(toShare - now.share, -most, most);

    if (now.share == 0.f)
    {
        now.along = 0.f;
        before.along = 0.f;
        speed = 0.f;
        return;
    }

    auto wanted = std::min(line.nearestTo(follower) + lead, limit);
    auto wish = std::clamp((wanted - now.along) * 1.2f, 0.f, fastest);
    auto eased = 1.f - std::exp(-seconds / easeSeconds);
    speed += (wish - speed) * eased;
    now.along = std::min(now.along + speed * seconds, std::max(limit, now.along));

    // Harder to hold a place than to glide on.
    auto effort = mix(0.75f, 0.35f, clamp01(speed / 16.f));
    now.effort += (effort - now.effort) * eased;
}

void LeadingFlock::bend(float blend,
                        const Vector<Vec3>& placesToAvoid,
                        MeshData& mesh)
{
    constexpr auto clearance = 5.f;
    constexpr auto dwindling = 6.f;

    mesh.vertices.clear();
    mesh.indices.clear();

    auto share = ease(mix(before.share, now.share, blend));

    if (share <= 0.f)
        return;

    auto along = mix(before.along, now.along, blend);
    auto seconds = mix(before.seconds, now.seconds, blend);
    auto effort = mix(before.effort, now.effort, blend);
    auto index = 0u;

    for (const auto& place: places)
    {
        auto way = line.directionAt(along - place.z);
        auto level = normalize(Vec3 {way.x, 0.f, way.z});
        auto up = normalize(Vec3 {0.f, 1.f, 0.f} - way * way.y);
        auto frame = Frame::fromUpAndForward(line.at(along), up, way);
        auto right = cross(level, {0.f, 1.f, 0.f});

        // The first of the way is where they gather, so the rest hang behind it.
        frame.position = line.at(along - place.z) + right * place.x
                         + Vec3 {0.f, place.y, 0.f}
                         - way * std::max(place.z - along, 0.f);

        auto size = share;

        for (const auto& avoided: placesToAvoid)
            size *= clamp01((distance(frame.position, avoided) - clearance)
                            / dwindling);

        auto beats = seconds + 0.23f * (float) index * birdBeatSeconds;
        model.deform(birdPoseAt(beats, effort), bird);

        for (auto& vertex: bird.vertices)
            vertex.position = vertex.position * size;

        auto first = mesh.vertices.size();
        mesh.append(bird, frame);

        for (auto vertex = first; vertex < mesh.vertices.size(); ++vertex)
            mesh.vertices[vertex].objectId += index;

        ++index;
    }
}
} // namespace MissingFigure
