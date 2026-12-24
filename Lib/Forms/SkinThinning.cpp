#include "SkinThinning.h"

#include <algorithm>
#include <limits>
#include <queue>
#include <tuple>

namespace MissingFigure
{
namespace
{
// In square metres; what is smaller has no side to speak of.
constexpr auto leastArea = 1.e-9f;

// The sum of the squares of a place's distances from some planes.
struct PlaneSum
{
    void add(const Vec3& normal, const Vec3& point)
    {
        auto x = (double) normal.x;
        auto y = (double) normal.y;
        auto z = (double) normal.z;
        auto d = -(x * point.x + y * point.y + z * point.z);
        auto values = Array<double, 10> {
            x * x, x * y, x * z, x * d, y * y, y * z, y * d, z * z, z * d, d * d};

        for (auto index = 0; index < 10; ++index)
            terms[index] += values[index];
    }

    void add(const PlaneSum& other)
    {
        for (auto index = 0; index < 10; ++index)
            terms[index] += other.terms[index];
    }

    double at(const Vec3& point) const
    {
        auto x = (double) point.x;
        auto y = (double) point.y;
        auto z = (double) point.z;
        return terms[0] * x * x + terms[4] * y * y + terms[7] * z * z
               + 2.0
                     * (terms[1] * x * y + terms[2] * x * z + terms[5] * y * z
                        + terms[3] * x + terms[6] * y + terms[8] * z)
               + terms[9];
    }

    Array<double, 10> terms {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0};
};

class Thinner
{
public:
    Thinner(SkinToThin& skinToUse, float toleranceToUse)
        : skin(skinToUse)
        , tolerance(toleranceToUse)
    {
        auto count = skin.onFirst.size();
        around.resize(count);
        versions.resize(count, 0);
        firstPlanes.resize(count);
        secondPlanes.resize(count);
        isGone.resize(skin.triangles.size(), 0);

        for (auto index = 0; index < skin.triangles.size(); ++index)
        {
            auto points = pointsOf(index);

            for (auto point: points)
            {
                around[point].add(index);
                addPlane(firstPlanes[point], skin.onFirst, points);
                addPlane(secondPlanes[point], skin.onSecond, points);
            }
        }
    }

    void thin()
    {
        for (auto point = 0; point < around.size(); ++point)
            offer(point);

        while (!waiting.empty())
        {
            auto [cost, point, into, version] = waiting.top();
            waiting.pop();

            if (version == versions[point])
                merge(point, into);
        }

        auto left = Vector<Array<int, 3>> {};

        for (auto index = 0; index < skin.triangles.size(); ++index)
            if (isGone[index] == 0)
                left.add(skin.triangles[index]);

        skin.triangles = left;
    }

private:
    using Triangle = Array<int, 3>;

    // Cost, the point, the neighbour it goes into, and the point's version.
    using Offer = std::tuple<double, int, int, int>;

    Triangle pointsOf(int triangle) const
    {
        const auto& corners = skin.triangles[triangle];
        return {skin.pointOf[corners[0]],
                skin.pointOf[corners[1]],
                skin.pointOf[corners[2]]};
    }

    static Vec3 areaOf(const Vector<Vec3>& places, const Triangle& points)
    {
        const auto& a = places[points[0]];
        return cross(places[points[1]] - a, places[points[2]] - a);
    }

    static void addPlane(PlaneSum& sum,
                         const Vector<Vec3>& places,
                         const Triangle& points)
    {
        auto area = areaOf(places, points);

        if (length(area) > leastArea)
            sum.add(normalize(area), places[points[0]]);
    }

    static bool has(const Triangle& points, int point)
    {
        return points[0] == point || points[1] == point || points[2] == point;
    }

    void findNeighbours(int point, Vector<int>& result) const
    {
        result.clear();

        for (auto triangle: around[point])
            for (auto other: pointsOf(triangle))
                if (other != point)
                    result.addIfNotThere(other);
    }

    // Whether a triangle still faces the way it did, on one of the bodies.
    static bool staysTurned(const Vector<Vec3>& places,
                            const Triangle& before,
                            const Triangle& after)
    {
        auto was = areaOf(places, before);
        auto is = areaOf(places, after);
        auto wasSize = length(was);
        auto isSize = length(is);

        if (wasSize <= leastArea)
            return true;

        return isSize > leastArea && dot(was, is) > 0.8f * wasSize * isSize;
    }

    // Finds the corner of `into` for each corner of `point`, one on each side of a
    // seam. False when the seam goes another way.
    bool matchCorners(int point, int into)
    {
        cornerPairs.clear();

        for (auto triangle: around[point])
        {
            if (!has(pointsOf(triangle), into))
                continue;

            auto from = -1;
            auto to = -1;

            for (auto corner: skin.triangles[triangle])
            {
                if (skin.pointOf[corner] == point)
                    from = corner;
                else if (skin.pointOf[corner] == into)
                    to = corner;
            }

            auto known = cornerFor(from);

            if (known >= 0 && known != to)
                return false;

            if (known < 0)
                cornerPairs.add({from, to});
        }

        return std::ranges::all_of(
            around[point],
            [&](int triangle)
            {
                return std::ranges::all_of(skin.triangles[triangle],
                                           [&](int corner)
                                           {
                                               return skin.pointOf[corner] != point
                                                      || cornerFor(corner) >= 0;
                                           });
            });
    }

    int cornerFor(int corner) const
    {
        for (const auto& pair: cornerPairs)
            if (pair[0] == corner)
                return pair[1];

        return -1;
    }

    bool canMerge(int point, int into)
    {
        // Only the two triangles between them may go, or the skin would pinch.
        findNeighbours(into, othersNeighbours);
        auto shared = 0;

        for (auto neighbour: neighbours)
            if (othersNeighbours.contains(neighbour))
                ++shared;

        if (shared != 2)
            return false;

        for (auto triangle: around[point])
        {
            auto before = pointsOf(triangle);

            if (has(before, into))
                continue;

            auto after = before;

            for (auto& corner: after)
                if (corner == point)
                    corner = into;

            if (!staysTurned(skin.onFirst, before, after)
                || !staysTurned(skin.onSecond, before, after))
                return false;
        }

        return matchCorners(point, into);
    }

    void offer(int point)
    {
        ++versions[point];

        if (skin.isKept[point] != 0 || around[point].empty())
            return;

        findNeighbours(point, neighbours);
        auto least = std::numeric_limits<double>::max();
        auto best = -1;
        auto most = (double) tolerance * tolerance;

        for (auto into: neighbours)
        {
            auto away = std::max(firstPlanes[point].at(skin.onFirst[into]),
                                 secondPlanes[point].at(skin.onSecond[into]));

            if (away > most)
                continue;

            // Of those that show as little, the nearest.
            auto cost =
                std::max(0.0, away)
                + 1.e-5
                      * (lengthSquared(skin.onFirst[into] - skin.onFirst[point])
                         + lengthSquared(skin.onSecond[into]
                                         - skin.onSecond[point]));

            if (cost < least && canMerge(point, into))
            {
                least = cost;
                best = into;
            }
        }

        if (best >= 0)
            waiting.push({least, point, best, versions[point]});
    }

    void merge(int point, int into)
    {
        // Something further off may have changed since it was offered.
        findNeighbours(point, neighbours);

        if (!canMerge(point, into))
            return;

        auto touched = neighbours;

        for (auto triangle: around[point])
        {
            auto points = pointsOf(triangle);

            if (has(points, into))
            {
                isGone[triangle] = 1;

                for (auto other: points)
                    if (other != point)
                    {
                        auto& list = around[other];
                        list.erase(std::find(list.begin(), list.end(), triangle));
                    }

                continue;
            }

            for (auto& corner: skin.triangles[triangle])
                if (skin.pointOf[corner] == point)
                    corner = cornerFor(corner);

            around[into].add(triangle);
        }

        around[point].clear();
        ++versions[point];
        firstPlanes[into].add(firstPlanes[point]);
        secondPlanes[into].add(secondPlanes[point]);

        for (auto other: touched)
            offer(other);
    }

    SkinToThin& skin;
    float tolerance;

    Vector<Vector<int>> around;
    Vector<int> versions;
    Vector<PlaneSum> firstPlanes;
    Vector<PlaneSum> secondPlanes;
    Vector<char> isGone;
    std::priority_queue<Offer, std::vector<Offer>, std::greater<>> waiting;

    // Kept between calls, to save making them anew.
    Vector<int> neighbours;
    Vector<int> othersNeighbours;
    Vector<Array<int, 2>> cornerPairs;
};
} // namespace

void thinSkin(SkinToThin& skin, float tolerance)
{
    Thinner {skin, tolerance}.thin();
}
} // namespace MissingFigure
