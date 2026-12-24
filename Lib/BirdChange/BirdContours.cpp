#include "BirdContours.h"

#include <BirdForm/BirdShape.h>

#include <algorithm>
#include <cassert>
#include <limits>
#include <optional>
#include <queue>

namespace MissingFigure
{
namespace
{
// A place both bodies have on their lines, or one that only shows the person's the
// way round. The bird's is for a length of 1.
struct Landmark
{
    Vec3 onPerson;
    std::optional<Vec3> onBird;
};

Vec3 onSide(float along)
{
    return BirdShape::bodyPoint(along, 0.f);
}

// From the corner of the tail's end, 0, to its middle, 1.
Vec3 onTailEnd(float inward)
{
    return BirdShape::bodyPoint(1.f, inward * halfPi);
}

Vector<Landmark> landmarksOn(Side side, const FigureSkeleton& skeleton)
{
    using BirdShape::leadingEdge;
    using BirdShape::trailingEdge;

    auto sign = signOf(side);
    auto down = skeleton.restArmDirection(side);
    auto outward = skeleton.restArmHinge(side) * sign;
    auto at = [&](float outside, float height, float back)
    { return Vec3 {sign * outside, height, back}; };
    auto onArm = [&](float along, float back)
    { return at(0.158f, 1.375f, 0.004f) + down * along + Vec3 {0.f, 0.f, back}; };

    auto thumbTip = onArm(0.571f, -0.030f) - outward * 0.003f
                    + normalize(down * 0.8f + Vec3 {0.f, 0.f, -0.62f}
                                - outward * 0.18f)
                          * 0.066f;

    auto result = Vector<Landmark> {
        {at(0.067f, 1.525f, 0.f), onSide(0.12f)},
        {at(0.0515f, 1.474f, 0.008f), onSide(0.25f)},
        {at(0.100f, 1.430f, 0.f), onSide(0.39f)},
        {onArm(0.035f, -0.056f), leadingEdge(0.06f)},
        {onArm(0.280f, -0.040f), leadingEdge(0.24f)},
        {onArm(0.480f, -0.027f), leadingEdge(0.44f)},
        {thumbTip, leadingEdge(0.6f)},
        {onArm(0.632f, -0.0405f), leadingEdge(0.7f)},
        {onArm(0.709f, -0.0255f), leadingEdge(0.97f)},
        {onArm(0.720f, 0.006f), trailingEdge(0.93f)},
        {onArm(0.632f, 0.0405f), trailingEdge(0.66f)},
        {onArm(0.480f, 0.027f), trailingEdge(0.44f)},
        {onArm(0.280f, 0.040f), trailingEdge(0.22f)},
        {onArm(0.070f, 0.050f), trailingEdge(0.05f)},
        {at(0.150f, 1.240f, 0.02f), {}},
        {at(0.138f, 1.080f, 0.f), onSide(0.72f)},
        {at(0.153f, 0.960f, 0.f), onSide(0.76f)},
        {at(0.163f, 0.785f, 0.f), onSide(0.81f)},
        {at(0.137f, 0.475f, 0.f), onSide(0.88f)},
        {at(0.122f, 0.092f, 0.f), onSide(0.96f)},
        {at(0.121f, 0.020f, -0.170f), {}},
        {at(0.076f, 0.015f, -0.222f), onTailEnd(0.f)},
        {at(0.034f, 0.020f, -0.170f), {}},
        {at(0.032f, 0.092f, 0.f), onTailEnd(0.34f)},
        {at(0.023f, 0.475f, 0.f), onTailEnd(0.67f)},
        {at(0.028f, 0.780f, 0.f), {}}};

    for (auto& landmark: result)
        if (landmark.onBird)
            landmark.onBird->x *= sign;

    return result;
}

// Down the left side to the tail, then up the right.
Vector<Landmark> landmarksOf(const FigureSkeleton& skeleton)
{
    auto result = Vector<Landmark> {{{0.f, 1.542f, -0.095f}, onSide(0.f)}};

    for (const auto& landmark: landmarksOn(Side::Left, skeleton))
        result.add(landmark);

    result.add({{0.f, 0.800f, 0.004f},onTailEnd(1.f)});
    auto right = landmarksOn(Side::Right, skeleton);

    for (auto index = right.size() - 1; index >= 0; --index)
        result.add(right[index]);

    for (auto& landmark: result)
        landmark.onPerson *= skeleton.scale();

    return result;
}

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

    int takeNearest(const Vec3& place)
    {
        auto result = 0;

        for (auto point = 1; point < mesh.points.size(); ++point)
            if (distance(mesh.points[point], place)
                < distance(mesh.points[result], place))
                result = point;

        isTaken[result] = 1;
        return result;
    }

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
            result.add(point);
            isTaken[point] = 1;
        }

        std::reverse(result.begin(), result.end());
        return result;
    }

private:
    const WeldedMesh& mesh;
    Vector<Vector<int>> neighbours;
    Vector<char> isTaken;
};

// Gives the points between two marks their share of the way, by length.
Vector<double> placesBetween(const SkinToMatch& skin, const Vector<int>& marks)
{
    auto lengths = Vector<double> {0.0};

    for (auto index = 0; index < skin.loop.size(); ++index)
    {
        auto next = skin.loop[(index + 1) % skin.loop.size()];
        auto step = distance(skin.points[skin.loop[index]], skin.points[next]);
        lengths.add(lengths.back() + std::max(1.e-5f, step));
    }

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

PersonAndBird matchPersonAndBird(const WeldedMesh& person,
                                 const FigureSkeleton& skeleton,
                                 const BirdSkin& bird,
                                 float birdLength)
{
    auto result = PersonAndBird {};
    auto landmarks = landmarksOf(skeleton);

    result.person.points = person.points;
    result.person.triangles = person.triangles;
    result.bird.points = bird.points;
    result.bird.loop = bird.contour;

    for (auto index = 0; index < bird.indices.size(); index += 3)
        result.bird.triangles.add(
            {bird.vertices[(int) bird.indices[index]].point,
             bird.vertices[(int) bird.indices[index + 1]].point,
             bird.vertices[(int) bird.indices[index + 2]].point});

    // The next mark is always further round, whatever the feathers do between.
    auto onBirdLoop = [&](const Vec3& place, int after)
    {
        auto nearest = after + 1;

        for (auto index = after + 1; index < bird.contour.size(); ++index)
            if (distance(bird.points[bird.contour[index]], place * birdLength)
                < distance(bird.points[bird.contour[nearest]], place * birdLength))
                nearest = index;

        return nearest;
    };

    auto tracer = LineTracer {person};
    auto ends = Vector<int> {};

    for (const auto& landmark: landmarks)
        ends.add(tracer.takeNearest(landmark.onPerson));

    auto personMarks = Vector<int> {};
    auto birdMarks = Vector<int> {};
    result.person.loop.add(ends[0]);

    for (auto index = 0; index < landmarks.size(); ++index)
    {
        if (landmarks[index].onBird)
        {
            personMarks.add(result.person.loop.size() - 1);
            birdMarks.add(onBirdLoop(*landmarks[index].onBird,
                                     birdMarks.empty() ? -1 : birdMarks.back()));
        }

        for (auto point: tracer.trace(ends[index], ends[(index + 1) % ends.size()]))
            result.person.loop.add(point);
    }

    // Come round to where it began.
    result.person.loop.getVector().pop_back();

    result.person.loopPlaces = placesBetween(result.person, personMarks);
    result.bird.loopPlaces = placesBetween(result.bird, birdMarks);
    return result;
}
} // namespace MissingFigure
