#include "BodyContours.h"

#include <Lizard/TileOutline.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <limits>
#include <map>
#include <queue>
#include <tuple>

namespace MissingFigure
{
namespace
{
// A place both bodies have on their lines, or one that only shows the person's the
// way round.
struct Landmark
{
    Vec3 onPerson;
    int onLizard = -1;
};

struct ToeCorners
{
    Array<float, 4> tips;
    Array<float, 5> valleys;
};

// Of the tile's outline, inside first, as the lizard's own toes are given.
constexpr ToeCorners foreToes[] = {
    {{16.f, 17.f, 18.f, 19.f}, {15.5f, 16.5f, 17.5f, 18.5f, 19.5f}},
    {{79.f, 78.f, 76.f, 73.f}, {79.5f, 78.5f, 77.f, 74.f, 72.3f}}};
constexpr ToeCorners hindToes[] = {
    {{32.f, 33.f, 35.f, 37.f}, {31.4f, 32.5f, 34.f, 36.f, 37.5f}},
    {{62.f, 60.f, 59.f, 58.f}, {62.5f, 61.f, 59.5f, 58.5f, 57.3f}}};

class LandmarkFinder
{
public:
    LandmarkFinder(const FigureSkeleton& skeletonToUse,
                   const LizardModel& modelToUse)
        : skeleton(skeletonToUse)
        , model(modelToUse)
    {
    }

    // Down the left side to the tail, then up the right.
    Vector<Landmark> find() const
    {
        auto left = side(Side::Left);
        auto right = side(Side::Right);
        auto result = Vector<Landmark> {{{0.f, 1.542f, -0.095f}, corner(3.5f)}};

        for (const auto& landmark: left)
            result.add(landmark);

        result.add({{0.f, 0.878f, 0.12f}, corner(50.f)});

        for (auto index = right.size() - 1; index >= 0; --index)
            result.add(right[index]);

        for (auto& landmark: result)
            landmark.onPerson *= skeleton.scale();

        return result;
    }

private:
    int corner(float place) const
    {
        auto target = tileOutlinePoint(place);
        auto nearest = model.contour.front();
        auto least = std::numeric_limits<float>::max();

        for (auto vertex: model.contour)
        {
            auto away =
                distance(model.flatPoints[model.vertices[vertex].flatPoint], target);

            if (away < least)
            {
                least = away;
                nearest = vertex;
            }
        }

        return nearest;
    }

    // The front or back of a leg, this far from the trunk to the toes.
    int onLimb(LizardLimb limb, float along, bool isFront) const
    {
        const auto& shape = model.limbs[(int) limb];
        auto row = (int) std::lround(along * (float) (shape.rows.size() - 1));
        const auto& ends = model.blendRows[shape.firstBlendRow + row];
        return isFront ? ends.first : ends.last;
    }

    Vector<Landmark> side(Side which) const
    {
        auto isLeft = which == Side::Left;
        auto sign = MissingFigure::signOf(which);
        auto down = skeleton.restArmDirection(which);
        auto outward = skeleton.restArmHinge(which) * sign;
        auto at = [&](float outside, float height, float back)
        { return Vec3 {sign * outside, height, back}; };
        auto onArm = [&](float along, float out, float back)
        {
            return at(0.158f, 1.375f, 0.004f) + down * along + outward * out
                   + Vec3 {0.f, 0.f, back};
        };

        auto fore = isLeft ? LizardLimb::LeftFore : LizardLimb::RightFore;
        auto hind = isLeft ? LizardLimb::LeftHind : LizardLimb::RightHind;
        const auto& fingers = foreToes[isLeft ? 0 : 1];
        const auto& toes = hindToes[isLeft ? 0 : 1];

        return {
            {at(0.067f, 1.525f, 0.f), corner(isLeft ? 6.5f : 0.f)},
            {at(0.0515f, 1.474f, 0.008f), corner(isLeft ? 8.5f : 85.f)},
            {at(0.100f, 1.430f, 0.f), -1},
            {onArm(0.035f, 0.f, -0.056f), onLimb(fore, 0.08f, true)},
            {onArm(0.280f, 0.f, -0.040f), onLimb(fore, 0.42f, true)},

            // Turned so that the middle of the wrist is where the cuff's mark is.
            {onArm(0.480f, 0.018f, -0.024f), onLimb(fore, 0.86f, true)},
            {thumbTip(which), corner(fingers.tips[0])},
            {onArm(0.632f, 0.f, -0.0405f), corner(fingers.valleys[1])},
            {onArm(0.709f, 0.f, -0.0255f), corner(fingers.tips[1])},
            {onArm(0.639f, 0.f, -0.017f), corner(fingers.valleys[2])},
            {onArm(0.720f, 0.f, 0.006f), corner(fingers.valleys[3])},
            {onArm(0.632f, 0.f, 0.0405f), corner(fingers.valleys[4])},
            {onArm(0.480f, -0.018f, 0.024f), onLimb(fore, 0.86f, false)},
            {onArm(0.280f, 0.f, 0.040f), onLimb(fore, 0.42f, false)},
            {onArm(0.070f, 0.f, 0.050f), onLimb(fore, 0.08f, false)},
            {at(0.150f, 1.240f, 0.02f), -1},
            {at(0.138f, 1.080f, 0.f), -1},
            {at(0.153f, 0.960f, -0.01f), corner(isLeft ? 27.f : 66.f)},
            {at(0.110f, 0.850f, -0.080f), -1},
            {at(0.030f, 0.780f, -0.050f), onLimb(hind, 0.1f, true)},
            {at(0.023f, 0.475f, 0.f), onLimb(hind, 0.42f, true)},
            {at(0.032f, 0.092f, 0.f), onLimb(hind, 0.82f, true)},
            {at(0.034f, 0.020f, -0.170f), corner(toes.tips[0])},
            {at(0.076f, 0.015f, -0.222f), corner(toes.valleys[2])},
            {at(0.121f, 0.020f, -0.170f), corner(toes.tips[3])},
            {at(0.122f, 0.092f, 0.f), onLimb(hind, 0.82f, false)},
            {at(0.137f, 0.475f, 0.f), onLimb(hind, 0.42f, false)},
            {at(0.163f, 0.785f, 0.02f), onLimb(hind, 0.1f, false)},
            {at(0.120f, 0.835f, 0.085f), -1},
            {at(0.045f, 0.835f, 0.112f), corner(isLeft ? 41.f : 56.f)},
        };
    }

    Vec3 thumbTip(Side which) const
    {
        auto sign = MissingFigure::signOf(which);
        auto down = skeleton.restArmDirection(which);
        auto outward = skeleton.restArmHinge(which) * sign;
        auto root = Vec3 {sign * 0.158f, 1.375f, 0.004f} + down * 0.571f
                    - outward * 0.003f + Vec3 {0.f, 0.f, -0.030f};
        auto along =
            normalize(down * 0.8f + Vec3 {0.f, 0.f, -0.62f} - outward * 0.18f);
        return root + along * 0.066f;
    }

    const FigureSkeleton& skeleton;
    const LizardModel& model;
};

// Walks along the edges of a mesh from one landmark to the next, never through a
// point twice.
class LineTracer
{
public:
    explicit LineTracer(const WeldedMesh& meshToUse)
        : mesh(meshToUse)
    {
        neighbours.resize(mesh.points.size());
        isTaken.resize(mesh.points.size(), 0);

        for (const auto& triangle: mesh.triangles)
            for (auto corner = 0; corner < 3; ++corner)
                neighbours[triangle[corner]].add(triangle[(corner + 1) % 3]);
    }

    int nearest(const Vec3& place) const
    {
        auto result = 0;

        for (auto point = 1; point < mesh.points.size(); ++point)
            if (distance(mesh.points[point], place)
                < distance(mesh.points[result], place))
                result = point;

        return result;
    }

    void take(int point) { isTaken[point] = 1; }

    // Without the first point.
    Vector<int> trace(int from, int to)
    {
        using Entry = std::pair<float, int>;

        auto start = mesh.points[from];
        auto line = mesh.points[to] - start;
        auto size = std::max(1.e-6f, lengthSquared(line));
        auto offLine = [&](int point)
        {
            auto offset = mesh.points[point] - start;
            auto along = std::clamp(dot(offset, line) / size, 0.f, 1.f);
            return length(offset - line * along);
        };

        auto costs = Vector<float> {};
        costs.resize(mesh.points.size(), std::numeric_limits<float>::max());
        auto before = Vector<int> {};
        before.resize(mesh.points.size(), -1);
        auto waiting =
            std::priority_queue<Entry, std::vector<Entry>, std::greater<>> {};

        costs[from] = 0.f;
        waiting.push({0.f, from});

        while (!waiting.empty())
        {
            auto [cost, point] = waiting.top();
            waiting.pop();

            if (point == to)
                break;

            if (cost > costs[point])
                continue;

            for (auto next: neighbours[point])
            {
                if (isTaken[next] != 0 && next != to)
                    continue;

                auto step = distance(mesh.points[point], mesh.points[next]);
                auto reached = cost + step * (1.f + 150.f * offLine(next));

                if (reached < costs[next])
                {
                    costs[next] = reached;
                    before[next] = point;
                    waiting.push({reached, next});
                }
            }
        }

        assert(before[to] >= 0);
        auto result = Vector<int> {};

        for (auto point = to; point != from && point >= 0; point = before[point])
        {
            result.insert(0, point);
            isTaken[point] = 1;
        }

        return result;
    }

private:
    const WeldedMesh& mesh;
    Vector<Vector<int>> neighbours;
    Vector<char> isTaken;
};

// Lengths round a loop, from its first point.
Vector<double> lengthsRound(const SkinToMatch& skin)
{
    auto result = Vector<double> {};
    auto sum = 0.0;

    for (auto index = 0; index < skin.loop.size(); ++index)
    {
        result.add(sum);
        auto next = skin.loop[(index + 1) % skin.loop.size()];
        sum += std::max(1.e-5f,
                        distance(skin.points[skin.loop[index]], skin.points[next]));
    }

    result.add(sum);
    return result;
}

// Gives the points between two marks their share of the way, by length.
Vector<double> placesBetween(const SkinToMatch& skin, const Vector<int>& marks)
{
    auto lengths = lengthsRound(skin);
    auto result = Vector<double> {};
    result.resize(skin.loop.size());

    for (auto index = 0; index < marks.size(); ++index)
    {
        auto from = marks[index];
        auto to = index + 1 < marks.size() ? marks[index + 1] : skin.loop.size();
        assert(to > from);

        for (auto place = from; place < to; ++place)
        {
            auto share =
                (lengths[place] - lengths[from]) / (lengths[to] - lengths[from]);
            result[place] = ((double) index + share) / (double) marks.size();
        }
    }

    return result;
}
} // namespace

WeldedMesh::WeldedMesh(const MeshData& mesh)
{
    auto known = std::map<std::tuple<float, float, float>, int> {};

    for (auto vertex = 0; vertex < mesh.vertices.size(); ++vertex)
    {
        const auto& position = mesh.vertices[vertex].position;
        auto [found, isNew] =
            known.try_emplace({position.x, position.y, position.z}, points.size());

        if (isNew)
        {
            points.add(position);
            vertexOf.add(vertex);
        }

        pointOf.add(found->second);
    }

    for (auto index = 0; index < mesh.indices.size(); index += 3)
        triangles.add({pointOf[(int) mesh.indices[index]],
                       pointOf[(int) mesh.indices[index + 1]],
                       pointOf[(int) mesh.indices[index + 2]]});
}

MatchedBodies matchBodies(const WeldedMesh& person,
                          const FigureSkeleton& skeleton,
                          const MeshData& lizard,
                          const LizardModel& model)
{
    auto result = MatchedBodies {};
    auto landmarks = LandmarkFinder {skeleton, model}.find();

    result.person.points = person.points;
    result.person.triangles = person.triangles;

    for (const auto& vertex: lizard.vertices)
        result.lizard.points.add(vertex.position);

    for (auto index = 0; index < lizard.indices.size(); index += 3)
        result.lizard.triangles.add({(int) lizard.indices[index],
                                     (int) lizard.indices[index + 1],
                                     (int) lizard.indices[index + 2]});

    // The lizard's own outline, begun at the snout.
    auto begin =
        std::find(model.contour.begin(), model.contour.end(), landmarks[0].onLizard);

    for (auto from = begin; from != model.contour.end(); ++from)
        result.lizard.loop.add(*from);

    for (auto from = model.contour.begin(); from != begin; ++from)
        result.lizard.loop.add(*from);

    auto tracer = LineTracer {person};
    auto ends = Vector<int> {};

    for (const auto& landmark: landmarks)
    {
        ends.add(tracer.nearest(landmark.onPerson));
        tracer.take(ends.back());
    }

    auto personMarks = Vector<int> {};
    auto lizardMarks = Vector<int> {};
    result.person.loop.add(ends[0]);

    for (auto index = 0; index < landmarks.size(); ++index)
    {
        if (landmarks[index].onLizard >= 0)
        {
            const auto& loop = result.lizard.loop;
            auto found =
                std::find(loop.begin(), loop.end(), landmarks[index].onLizard);
            personMarks.add(result.person.loop.size() - 1);
            lizardMarks.add((int) (found - loop.begin()));
        }

        for (auto point: tracer.trace(ends[index], ends[(index + 1) % ends.size()]))
            result.person.loop.add(point);
    }

    // Come round to where it began.
    result.person.loop.getVector().pop_back();

    result.person.loopPlaces = placesBetween(result.person, personMarks);
    result.lizard.loopPlaces = placesBetween(result.lizard, lizardMarks);
    return result;
}

ForkVertices forkOf(const LizardModel& model)
{
    const auto& limb = model.limbs[(int) LizardLimb::LeftFore];
    auto lastRow = limb.rows.size() - 1;

    // Across the back of a row, from the inside.
    auto across = [&](int row)
    {
        auto result = Vector<int> {};

        for (const auto& point: limb.points)
            if (point.row == row && model.vertices[point.vertex].side > 0.f)
                result.add(point.vertex);

        return result;
    };

    auto foot = Vector<int> {};

    for (const auto& point: limb.footPoints)
        if (model.vertices[point.vertex].side > 0.f && foot.size() < 13)
            foot.add(point.vertex);

    auto near = across(lastRow - 1);
    auto middle = near.size() / 2;

    return {.stem = across(lastRow - 3)[middle],
            .parting = across(lastRow - 2)[middle],
            .branches = {{{near[middle - 1], foot[middle - 2]},
                          {near[middle + 1], foot[middle + 2]}}}};
}
} // namespace MissingFigure
