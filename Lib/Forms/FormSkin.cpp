#include "FormSkin.h"

#include "SkinThinning.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <map>
#include <tuple>

namespace MissingFigure
{
namespace
{
// Where the two bodies' edges cross there are far more points than either has. Those
// that this many metres could not tell from their neighbours go.
constexpr auto thinnest = 0.0004f;

// Behind the head, by the lizard's stations.
constexpr auto nape = 0.17f;

struct Stretch
{
    float start = 0.f;
    float finish = 1.f;
};

// Of the stage, for the trunk from the tail forward, the tail itself, the head, and
// the feet, which must first have gone over to where the lizard's are.
constexpr Stretch atTail {0.28f, 0.88f};
constexpr Stretch atSnout {0.33f, 1.f};
constexpr Stretch inTheTail {0.14f, 0.78f};
constexpr Stretch inTheHead {0.17f, 0.6f};
constexpr Stretch inTheFeet {0.37f, 0.96f};

Stretch between(const Stretch& from, const Stretch& to, float amount)
{
    return {mix(from.start, to.start, amount), mix(from.finish, to.finish, amount)};
}

SurfaceMatch matchOf(const WeldedMesh& person,
                     const FigureSkeleton& skeleton,
                     const MeshData& lizard,
                     const LizardModel& model)
{
    auto bodies = matchBodies(person, skeleton, lizard, model);
    return matchSurfaces(bodies.person, bodies.lizard);
}

// Takes directions out of a frame, its axes worked out once.
struct Turned
{
    explicit Turned(const Frame& frame)
        : right(frame.right())
        , up(frame.up)
        , forward(frame.forward)
    {
    }

    Vec3 operator()(const Vec3& value) const
    {
        return right * value.x + up * value.y - forward * value.z;
    }

    Vec3 right;
    Vec3 up;
    Vec3 forward;
};

// The same for the same point, 0 to 1.
float scattered(int index)
{
    auto bits = (std::uint32_t) index * 2654435761u;
    bits ^= bits >> 15;
    return (float) (bits & 0xffffu) / 65535.f;
}

bool isOwnPoint(const SkinPlace& place)
{
    return place.shares[0] > 0.99999f;
}
} // namespace

FormSkin::FormSkin(const MeshData& person,
                   const FigureSkeleton& skeleton,
                   const MeshData& standing,
                   const LizardLook& lizardLook)
    : welded(person)
{
    auto model = buildLizardModel(lizardLook);
    auto match = matchOf(welded, skeleton, standing, model);
    forkVertices = forkOf(model);
    places = match.points;

    addCorners(person, match.triangles);
    thin(standing);

    pointOfLizardVertex.resize(standing.vertices.size(), 0);

    for (auto point = 0; point < places.size(); ++point)
        if (isOwnPoint(places[point].second))
            pointOfLizardVertex[places[point].second.points[0]] = point;

    personPoints.resize(welded.points.size());
    positions.resize(places.size());
    normals.resize(places.size());
    timePoints(model);
    findNeck(skeleton);
}

void FormSkin::addCorners(const MeshData& person,
                          const Vector<MatchedTriangle>& matched)
{
    using Key = std::tuple<int, int, int, int>;
    auto known = std::map<Key, std::uint32_t> {};

    for (const auto& triangle: matched)
    {
        for (auto point: triangle.points)
        {
            const auto& place = places[point].first;
            auto corner = Corner {.point = point};

            for (auto slot = 0; slot < 3; ++slot)
            {
                // The one of the point's vertices that this side of a seam uses.
                corner.personVertices[slot] = welded.vertexOf[place.points[slot]];

                for (auto side = 0; side < 3; ++side)
                {
                    auto vertex = (int) person.indices[triangle.first * 3 + side];

                    if (welded.pointOf[vertex] == place.points[slot])
                        corner.personVertices[slot] = vertex;
                }
            }

            const auto& vertices = corner.personVertices;
            auto [found, isNew] =
                known.try_emplace({point, vertices[0], vertices[1], vertices[2]},
                                  (std::uint32_t) corners.size());

            if (isNew)
                corners.add(corner);

            indices.add(found->second);
        }
    }
}

void FormSkin::thin(const MeshData& standing)
{
    auto skin = SkinToThin {};

    // Every point either body has of its own stays, and so both ends of the change.
    for (const auto& place: places)
    {
        skin.onFirst.add(place.first.in(welded.points));
        auto onLizard = Vec3 {};

        for (auto slot = 0; slot < 3; ++slot)
            onLizard += standing.vertices[place.second.points[slot]].position
                        * (place.second.shares[slot] * FormSkinSource::usualScale);

        skin.onSecond.add(onLizard);
        skin.isKept.add(isOwnPoint(place.first) || isOwnPoint(place.second) ? 1 : 0);
    }

    for (const auto& corner: corners)
        skin.pointOf.add(corner.point);

    for (auto index = 0; index < indices.size(); index += 3)
        skin.triangles.add({(int) indices[index],
                            (int) indices[index + 1],
                            (int) indices[index + 2]});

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
    indices.clear();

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
            indices.add((std::uint32_t) index);
        }

        triangles.add(points);
    }
}

void FormSkin::timePoints(const LizardModel& model)
{
    // How far down the animal each vertex is, a leg counting as where it hangs.
    auto along = Vector<float> {};

    // And how far down a leg, from the trunk to the toes.
    auto downLimb = Vector<float> {};

    for (const auto& vertex: model.vertices)
    {
        auto row = vertex.blendRow;
        downLimb.add(0.f);

        for (const auto& limb: model.limbs)
            if (row >= limb.firstBlendRow
                && row < limb.firstBlendRow + limb.rows.size())
            {
                downLimb.back() =
                    (float) (row - limb.firstBlendRow) / (float) limb.rows.size();
                row = limb.rootTrunkRow;
                break;
            }

        along.add(model.trunkRows[row].along);
    }

    for (auto point = 0; point < places.size(); ++point)
    {
        const auto& place = places[point].second;
        auto station = 0.f;
        auto onLimb = 0.f;

        for (auto slot = 0; slot < 3; ++slot)
        {
            station += along[place.points[slot]] * place.shares[slot];
            onLimb += downLimb[place.points[slot]] * place.shares[slot];
        }

        auto fromTail = 1.f - station;

        // The tail is well out before the legs it hangs between have changed, and
        // the head has a snout before the arms are legs.
        auto inTail = easeBetween(lizardHipStation, 0.85f, station);
        auto inHead =
            easeBetween(lizardShoulderStation, nape, station) * (1.f - onLimb);
        auto stretch = between(atTail, atSnout, fromTail);
        stretch = between(stretch, inTheTail, inTail);
        stretch = between(stretch, inTheHead, inHead);
        stretch = between(stretch, inTheFeet, easeBetween(0.f, 0.8f, onLimb));

        // Skin is so much paler than cloth that it takes longer to darken.
        timings.add({.start = stretch.start,
                     .finish = stretch.finish,
                     .turning = mix(mix(0.36f, 0.46f, fromTail), 0.36f, inHead)
                                + 0.1f * (scattered(point) - 0.5f),
                     .toning = mix(0.13f, 0.18f, inHead),
                     .lift = easeBetween(lizardHipStation, 0.75f, station)
                             * easeBetween(1.5f, 0.6f, station),
                     .carried = inHead});
    }
}

void FormSkin::findNeck(const FigureSkeleton& skeleton)
{
    // Above the collar and under the chin.
    constexpr auto low = 1.455f;
    constexpr auto high = 1.495f;

    for (auto point = 0; point < places.size(); ++point)
    {
        const auto& place = places[point].first;
        auto height = place.in(welded.points).y / skeleton.scale();

        if (isOwnPoint(place) && height > low && height < high)
            neck.add(point);
    }
}

void FormSkin::addTo(MeshData& mesh) const
{
    mesh.vertices.resize(corners.size());
    mesh.indices = indices;
}

Vec3 FormSkin::pointAtLizardVertex(int vertex) const
{
    return positions[pointOfLizardVertex[vertex]];
}

Vec3 FormSkin::normalAtLizardVertex(int vertex) const
{
    return normals[pointOfLizardVertex[vertex]];
}

Vec3 FormSkin::forkNormal() const
{
    auto sum = normalAtLizardVertex(forkVertices.stem)
               + normalAtLizardVertex(forkVertices.parting);

    for (const auto& branch: forkVertices.branches)
        for (auto vertex: branch)
            sum += normalAtLizardVertex(vertex);

    return normalize(sum);
}

Vec3 FormSkin::forkNormalAt(int vertex) const
{
    auto whole = forkNormal();
    auto own = normalAtLizardVertex(vertex);
    return normalize(whole + own * (2.f * clamp01(dot(whole, own))));
}

Vec3 FormSkin::onLizard(const FormSkinSource& source, int point) const
{
    const auto& place = places[point].second;
    auto result = Vec3 {};

    for (auto slot = 0; slot < 3; ++slot)
        result += source.lizard.vertices[place.points[slot]].position
                  * place.shares[slot];

    return result * source.lizardScale;
}

Vec3 FormSkin::neckOffset(const FormSkinSource& source, float stage) const
{
    // It goes as the shoulders do.
    auto shoulders = between(atTail, atSnout, 1.f - lizardShoulderStation);
    auto left = 1.f - easeBetween(shoulders.start, shoulders.finish, stage);

    if (neck.empty() || left <= 0.f)
        return {};

    auto person = Vec3 {};
    auto lizard = Vec3 {};

    for (auto point: neck)
    {
        person += places[point].first.in(personPoints);
        lizard += onLizard(source, point);
    }

    auto share = 1.f / (float) neck.size();
    return (person * share - source.lizardFrame.pointToWorld(lizard * share)) * left;
}

void FormSkin::placePoints(const FormSkinSource& source, float stage)
{
    const auto& person = source.person.vertices;
    auto turned = Turned {source.lizardFrame};

    for (auto point = 0; point < personPoints.size(); ++point)
        personPoints[point] =
            person[welded.vertexOf[point]].position * source.personScale;

    auto toNeck = neckOffset(source, stage);

    for (auto index = 0; index < positions.size(); ++index)
    {
        const auto& timing = timings[index];
        auto amount = easeBetween(timing.start, timing.finish, stage);
        auto personPlace =
            amount < 1.f ? places[index].first.in(personPoints) : Vec3 {};
        auto lizardPlace = Vec3 {};

        if (amount > 0.f)
        {
            lizardPlace =
                source.lizardFrame.position + turned(onLizard(source, index));
            lizardPlace.y += source.tailLift * timing.lift;
            lizardPlace += toNeck * timing.carried;
        }

        positions[index] = lerp(personPlace, lizardPlace, amount);
    }
}

void FormSkin::writeMesh(const FormSkinSource& source, float stage, MeshData& mesh)
{
    const auto& person = source.person.vertices;
    const auto& lizard = source.lizard.vertices;
    auto turned = Turned {source.lizardFrame};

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
        normal = normalize(normal);

    // The two bodies' own normals keep the hems and folds of each at its end.
    auto fromForm =
        easeBetween(0.f, 0.12f, stage) * (1.f - easeBetween(0.9f, 1.f, stage));

    for (auto index = 0; index < corners.size(); ++index)
    {
        const auto& corner = corners[index];
        const auto& place = places[corner.point];
        const auto& timing = timings[corner.point];
        auto amount = easeBetween(timing.start, timing.finish, stage);
        auto scales = easeBetween(
            timing.turning - timing.toning, timing.turning + timing.toning, stage);

        auto onPerson = MeshVertex {.tone = 0.f};
        auto onLizard = MeshVertex {.tone = 0.f};

        for (auto slot = 0; slot < 3; ++slot)
        {
            const auto& cloth = person[corner.personVertices[slot]];
            auto share = place.first.shares[slot];
            onPerson.normal += cloth.normal * share;
            onPerson.markDirection += cloth.markDirection * share;
            onPerson.surface += cloth.surface * share;
            onPerson.tone += cloth.tone * share;

            const auto& scale = lizard[place.second.points[slot]];
            share = place.second.shares[slot];
            onLizard.normal += scale.normal * share;
            onLizard.markDirection += scale.markDirection * share;
            onLizard.surface += scale.surface * share;
            onLizard.tone += scale.tone * share;
        }

        auto normal =
            lerp(normalize(lerp(onPerson.normal, turned(onLizard.normal), amount)),
                 normals[corner.point],
                 fromForm);

        // Where a fold has the two against each other, either will do.
        normal = lengthSquared(normal) > 1.e-4f ? normalize(normal)
                                                : normalize(onPerson.normal);

        // Each point's marks are those of cloth until it turns, and then of scales:
        // anything between the two would lie along neither body.
        auto isScale = scales >= 0.5f;
        auto marks =
            across(isScale ? turned(onLizard.markDirection) : onPerson.markDirection,
                   normal);

        auto& vertex = mesh.vertices[index];
        vertex.position = positions[corner.point];
        vertex.normal = normal;
        vertex.markDirection = lengthSquared(marks) > 1.e-8f
                                   ? normalize(marks)
                                   : anyPerpendicular(normal);
        vertex.surface =
            isScale ? onLizard.surface * source.lizardScale : onPerson.surface;
        vertex.tone = mix(onPerson.tone, onLizard.tone, scales);
        vertex.mediumId = isScale ? (std::uint32_t) Medium::Scales
                                  : person[corner.personVertices[0]].mediumId;
        vertex.objectId = person[corner.personVertices[0]].objectId;
    }
}
} // namespace MissingFigure
