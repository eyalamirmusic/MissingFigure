#include "BirdChange.h"

#include <BirdForm/BirdShape.h>
#include <Figures/Curves.h>
#include <Figures/Figure.h>
#include <Forms/SkinThinning.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace MissingFigure
{
namespace
{
// Where the two bodies' edges cross there are far more points than either has. Those
// that this many metres could not tell from their neighbours go.
constexpr auto thinnest = 0.0006f;

struct Stretch
{
    float start = 0.f;
    float finish = 1.f;
};

// Of the progress. The wings are drawn out of raised arms, then the neck; the legs
// close into the tail once they trail.
constexpr Stretch inTheWing {0.12f, 0.78f};
constexpr Stretch inTheTrunk {0.25f, 0.88f};
constexpr Stretch inTheNeck {0.24f, 0.88f};
constexpr Stretch inTheTail {0.4f, 1.f};

Stretch between(const Stretch& from, const Stretch& to, float amount)
{
    return {mix(from.start, to.start, amount), mix(from.finish, to.finish, amount)};
}

bool isOwnPoint(const SkinPlace& place)
{
    return place.shares[0] > 0.99999f;
}

// The bird's neck bent down from its root, for a bird of length 1.
class NeckBend
{
public:
    static constexpr auto root = 0.4f;

    explicit NeckBend(float angle)
    {
        auto place = Vec3 {0.f, 0.f, root - BirdShape::middle};

        for (auto index = 0; index < count; ++index)
        {
            nodes[index] = {place, turnAt(angle, (float) index)};
            place += turnAt(angle, (float) index + 0.5f) * Vec3 {0.f, 0.f, -spacing};
        }
    }

    void bend(MeshVertex& vertex, float length) const
    {
        auto rest = vertex.position / length;
        auto along = root - BirdShape::middle - rest.z;

        if (along <= 0.f)
            return;

        auto place = std::min(along / spacing, (float) count - 1.001f);
        auto index = (int) place;
        auto share = place - (float) index;
        auto turn = slerp(nodes[index].turn, nodes[index + 1].turn, share);
        auto middle = lerp(nodes[index].place, nodes[index + 1].place, share);

        vertex.position = (middle + turn * Vec3 {rest.x, rest.y, 0.f}) * length;
        vertex.normal = turn * vertex.normal;
        vertex.markDirection = turn * vertex.markDirection;
    }

private:
    struct Node
    {
        Vec3 place;
        Quat turn;
    };

    static Quat turnAt(float angle, float node)
    {
        return turnX(-angle * easeBetween(0.f, 0.3f, node * spacing));
    }

    static constexpr int count = 33;
    static constexpr float spacing = 0.42f / (float) (count - 1);

    Array<Node, count> nodes;
};

void add(MeshVertex& sum, const MeshVertex& vertex, float share)
{
    sum.normal += vertex.normal * share;
    sum.markDirection += vertex.markDirection * share;
    sum.surface += vertex.surface * share;
    sum.tone += vertex.tone * share;
}

Vec3 unitOr(const Vec3& value, const Vec3& otherwise)
{
    return lengthSquared(value) > 1.e-8f ? normalize(value) : otherwise;
}

float counterpartTone(float tone, const BirdLook& look, const BirdLook& counterpart)
{
    for (auto part: {&BirdLook::featherTone,
                     &BirdLook::cutTone,
                     &BirdLook::beakTone,
                     &BirdLook::eyeRingTone,
                     &BirdLook::pupilTone})
        if (tone == look.*part)
            return counterpart.*part;

    return tone;
}
} // namespace

BirdChange::BirdChange(const FigureLook& personLook,
                       const BirdLook& birdLook,
                       const std::optional<BirdLook>& counterpart)
    : body(personLook)
    , model(birdLook)
    , welded(body.restMesh())
    , birdLength(birdLook.length)
{
    const auto& birdSkin = model.skin();
    auto skins =
        matchPersonAndBird(welded, body.skeleton(), birdSkin, birdLook.length);
    auto match = matchSurfaces(skins.person, skins.bird);
    places = match.points;

    vertexOfBirdPoint.resize(birdSkin.points.size(), 0);

    for (auto vertex = 0; vertex < birdSkin.vertices.size(); ++vertex)
        vertexOfBirdPoint[birdSkin.vertices[vertex].point] = vertex;

    for (const auto& vertex: birdSkin.vertices)
        counterpartTones.add(counterpartTone(
            vertex.tone, birdLook, counterpart.value_or(birdLook)));

    addCorners(match);
    thin();
    timePoints();

    personPoints.resize(welded.points.size());
    birdPoints.resize(birdSkin.points.size());
    positions.resize(places.size());
    normals.resize(places.size());
    amounts.resize(places.size());
    update(0.f, standing());
}

void BirdChange::addCorners(const SurfaceMatch& match)
{
    using Sides = std::tuple<int, int, int>;
    auto known = std::map<std::tuple<int, Sides, Sides>, int> {};

    const auto& person = body.restMesh();
    const auto& birdSkin = model.skin();

    // Of the vertices at a body's points, those that this triangle of it uses.
    auto sidesOf = [](const SkinPlace& place,
                      const Vector<std::uint32_t>& indices,
                      int triangle,
                      const Vector<int>& usual,
                      auto pointOf)
    {
        auto result = Array<int, 3> {};

        for (auto slot = 0; slot < 3; ++slot)
        {
            result[slot] = usual[place.points[slot]];

            for (auto side = 0; side < 3; ++side)
            {
                auto vertex = (int) indices[triangle * 3 + side];

                if (pointOf(vertex) == place.points[slot])
                    result[slot] = vertex;
            }
        }

        return result;
    };

    for (const auto& triangle: match.triangles)
        for (auto point: triangle.points)
        {
            const auto& place = places[point];
            auto corner = Corner {
                .point = point,
                .onPerson = sidesOf(place.first,
                                    person.indices,
                                    triangle.first,
                                    welded.vertexOf,
                                    [&](int vertex)
                                    { return welded.pointOf[vertex]; }),
                .onBird = sidesOf(place.second,
                                  birdSkin.indices,
                                  triangle.second,
                                  vertexOfBirdPoint,
                                  [&](int vertex)
                                  { return birdSkin.vertices[vertex].point; })};

            const auto& p = corner.onPerson;
            const auto& b = corner.onBird;
            auto [found, isNew] = known.try_emplace(
                {point, {p[0], p[1], p[2]}, {b[0], b[1], b[2]}}, corners.size());

            if (isNew)
                corners.add(corner);

            mesh.indices.add((std::uint32_t) found->second);
        }
}

void BirdChange::thin()
{
    auto skin = SkinToThin {};

    // Every point either body has of its own stays, and so both ends of the change.
    for (const auto& place: places)
    {
        skin.onFirst.add(place.first.in(welded.points));
        skin.onSecond.add(place.second.in(model.skin().points));
        skin.isKept.add(isOwnPoint(place.first) || isOwnPoint(place.second) ? 1 : 0);
    }

    for (const auto& corner: corners)
        skin.pointOf.add(corner.point);

    for (auto index = 0; index < mesh.indices.size(); index += 3)
        skin.triangles.add({(int) mesh.indices[index],
                            (int) mesh.indices[index + 1],
                            (int) mesh.indices[index + 2]});

    thinSkin(skin, thinnest);

    // Only what is still used, numbered afresh.
    auto oldPlaces = places;
    auto oldCorners = corners;
    auto newPoints = Vector<int> {};
    auto newCorners = Vector<int> {};
    newPoints.resize(oldPlaces.size(), -1);
    newCorners.resize(oldCorners.size(), -1);
    places.clear();
    corners.clear();
    mesh.indices.clear();

    for (const auto& triangle: skin.triangles)
    {
        auto points = Array<int, 3> {};

        for (auto side = 0; side < 3; ++side)
        {
            auto corner = oldCorners[triangle[side]];
            auto& point = newPoints[corner.point];

            if (point < 0)
            {
                point = places.size();
                places.add(oldPlaces[corner.point]);
            }

            auto& index = newCorners[triangle[side]];

            if (index < 0)
            {
                index = corners.size();
                corner.point = point;
                corners.add(corner);
            }

            points[side] = point;
            mesh.indices.add((std::uint32_t) index);
        }

        triangles.add(points);
    }

    mesh.vertices.resize(corners.size());
}

void BirdChange::timePoints()
{
    for (auto point = 0; point < places.size(); ++point)
    {
        auto place = places[point].second.in(model.skin().points) / birdLength;
        auto along = place.z + BirdShape::middle;
        auto outward = std::abs(place.x);

        auto inWing = easeBetween(0.06f, 0.24f, outward);
        auto inNeck = 1.f - easeBetween(0.3f, 0.46f, along);
        auto inTail = easeBetween(0.6f, 0.84f, along);

        auto stretch = between(inTheTrunk, inTheNeck, inNeck);
        stretch = between(stretch, inTheTail, inTail);
        stretch = between(stretch, inTheWing, inWing);

        // The ink comes in from the wing tips and over the back, and runs out to the
        // beak and the tail. Were it to turn anywhere all at once, it would be in
        // patches there.
        auto fromMiddle = along - BirdShape::middle;
        auto inking = 0.62f + (fromMiddle > 0.f ? 0.32f : -0.2f) * fromMiddle
                      - 0.6f * std::clamp(place.y, -0.07f, 0.07f);
        inking = mix(inking, 0.54f, inWing);
        inking -= 0.14f * easeBetween(0.2f, 0.9f, outward);

        timings.add({.start = stretch.start,
                     .finish = stretch.finish,
                     .inking = inking});
    }
}

BirdStance BirdChange::standing() const
{
    auto figure = Figure {{.stature = body.skeleton().stature()}};
    figure.placeAt({});

    auto scale = body.skeleton().scale();
    return {.walk = figure.pose(),
            .bird = {},
            .birdFrame = Frame::at({0.f, 1.6f * scale, 0.f})};
}

RisingPose BirdChange::risingPose(float progress, const BirdStance& stance) const
{
    return poseOnTheWayUp(body.skeleton(),
                          stance.walk,
                          stance.birdFrame,
                          stance.bird,
                          birdLength,
                          clamp01(progress));
}

Frame BirdChange::birdFrameAt(float progress, const BirdStance& stance) const
{
    return risingPose(progress, stance).bird;
}

const MeshData& BirdChange::update(float progress,
                                   const BirdStance& stance,
                                   const InkDivide& divide)
{
    progress = clamp01(progress);
    auto pose = risingPose(progress, stance);
    body.deform(pose.person, personMesh);
    placeBird(pose, stance.bird);
    placePoints(progress);
    findNormals();
    writeVertices(progress, divide);
    return mesh;
}

void BirdChange::placeBird(const RisingPose& pose, const BirdPose& birdPose)
{
    model.deform(birdPose, birdMesh);
    const auto& birdSkin = model.skin();
    auto neck = NeckBend {pose.neckBend};

    for (auto index = 0; index < birdMesh.vertices.size(); ++index)
    {
        auto& vertex = birdMesh.vertices[index];

        if (pose.neckBend > 0.f
            && birdSkin.wingShares[birdSkin.vertices[index].point] == 0.f)
            neck.bend(vertex, birdLength);

        vertex.position = pose.bird.pointToWorld(vertex.position);
        vertex.normal = pose.bird.directionToWorld(vertex.normal);
        vertex.markDirection = pose.bird.directionToWorld(vertex.markDirection);
    }
}

void BirdChange::placePoints(float progress)
{
    for (auto point = 0; point < personPoints.size(); ++point)
        personPoints[point] = personMesh.vertices[welded.vertexOf[point]].position;

    for (auto point = 0; point < birdPoints.size(); ++point)
        birdPoints[point] = birdMesh.vertices[vertexOfBirdPoint[point]].position;

    for (auto point = 0; point < places.size(); ++point)
    {
        const auto& timing = timings[point];
        amounts[point] = easeBetween(timing.start, timing.finish, progress);
        positions[point] = lerp(places[point].first.in(personPoints),
                                places[point].second.in(birdPoints),
                                amounts[point]);
    }
}

void BirdChange::findNormals()
{
    for (auto& normal: normals)
        normal = {};

    for (const auto& points: triangles)
    {
        const auto& a = positions[points[0]];
        auto area = cross(positions[points[1]] - a, positions[points[2]] - a);

        for (auto point: points)
            normals[point] += area;
    }

    for (auto& normal: normals)
        normal = unitOr(normal, {0.f, 1.f, 0.f});
}

void BirdChange::writeVertices(float progress, const InkDivide& divide)
{
    constexpr auto toning = 0.18f;

    for (auto index = 0; index < corners.size(); ++index)
    {
        const auto& corner = corners[index];
        const auto& place = places[corner.point];
        const auto& timing = timings[corner.point];
        auto amount = amounts[corner.point];
        auto ink = easeBetween(
            timing.inking - toning, timing.inking + toning, progress);

        auto onPerson = MeshVertex {.tone = 0.f};
        auto onBird = MeshVertex {.tone = 0.f};

        for (auto slot = 0; slot < 3; ++slot)
        {
            add(onPerson,
                personMesh.vertices[corner.onPerson[slot]],
                place.first.shares[slot]);
            add(onBird,
                birdMesh.vertices[corner.onBird[slot]],
                place.second.shares[slot]);
        }

        if (divide.isBeyond(positions[corner.point]))
        {
            onBird.tone = 0.f;

            for (auto slot = 0; slot < 3; ++slot)
                onBird.tone += counterpartTones[corner.onBird[slot]]
                               * place.second.shares[slot];
        }

        // The two bodies' own normals keep the hems and feathers of each at its end.
        auto fromForm =
            easeBetween(0.f, 0.15f, amount) * (1.f - easeBetween(0.8f, 1.f, amount));
        const auto& formed = normals[corner.point];
        auto own = unitOr(amount < 0.5f ? onPerson.normal : onBird.normal, formed);
        auto normal = unitOr(lerp(own, formed, fromForm), formed);

        // Marks are those of cloth until a point turns, and then of feathers:
        // anything between the two would lie along neither body.
        auto isFeather = ink >= 0.5f;
        const auto& marked = isFeather ? onBird : onPerson;
        const auto& cloth = personMesh.vertices[corner.onPerson[0]];

        auto& vertex = mesh.vertices[index];
        vertex.position = positions[corner.point];
        vertex.normal = normal;
        vertex.markDirection =
            unitOr(across(marked.markDirection, normal), anyPerpendicular(normal));
        vertex.surface = marked.surface;
        vertex.tone = mix(onPerson.tone, onBird.tone, ink);
        vertex.mediumId =
            isFeather ? (std::uint32_t) Medium::Woodcut : cloth.mediumId;
        vertex.objectId = cloth.objectId;
    }
}
} // namespace MissingFigure
