#include "SurfaceMatch.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <map>
#include <utility>

namespace MissingFigure
{
namespace
{
// Of the disc, in whole units, so that which side of a line a point is on is exact.
constexpr auto discRadius = (double) (1 << 28);

// Points of the two loops nearer than this are taken for one.
constexpr auto samePlace = 2.e-5;

using Triangle = Array<int, 3>;
using Edge = std::pair<int, int>;

Edge edgeBetween(int a, int b)
{
    return a < b ? Edge {a, b} : Edge {b, a};
}

struct DiscPoint
{
    std::int64_t x = 0;
    std::int64_t y = 0;
};

std::int64_t orientation(const DiscPoint& a, const DiscPoint& b, const DiscPoint& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

int signOf(std::int64_t value)
{
    return value > 0 ? 1 : value < 0 ? -1 : 0;
}

// A place in a skin made of a few of its points.
struct Mixture
{
    void add(int point, double share)
    {
        if (share <= 0.0)
            return;

        for (auto index = 0; index < count; ++index)
            if (points[index] == point)
            {
                shares[index] += share;
                return;
            }

        assert(count < 3);
        points[count] = point;
        shares[count] = share;
        ++count;
    }

    void add(const Mixture& other, double share)
    {
        for (auto index = 0; index < other.count; ++index)
            add(other.points[index], other.shares[index] * share);
    }

    SkinPlace place() const
    {
        auto result = SkinPlace {};

        for (auto index = 0; index < 3; ++index)
        {
            auto isUsed = index < count;
            result.points[index] = points[isUsed ? index : 0];
            result.shares[index] = isUsed ? (float) shares[index] : 0.f;
        }

        return result;
    }

    Array<int, 3> points {0, 0, 0};
    Array<double, 3> shares {0.0, 0.0, 0.0};
    int count = 0;
};

// One skin with its loop cut up to have the other's points too.
class CutSkin
{
public:
    CutSkin(const SkinToMatch& skinToCut, const Vector<double>& places)
        : skin(skinToCut)
    {
        for (auto point = 0; point < skin.points.size(); ++point)
        {
            auto& mixture = mixtures.create();
            mixture.add(point, 1.0);
        }

        positions = skin.points;
        triangles = skin.triangles;

        for (auto index = 0; index < triangles.size(); ++index)
        {
            sources.add(index);

            for (auto corner = 0; corner < 3; ++corner)
                owners[directed(index, corner)] = index;
        }

        cutLoop(places);
        separateHalves();
    }

    // Spreads one half over the disc, by the points' own indices.
    Vector<DiscPoint> spread(int half) const;

    const SkinToMatch& skin;
    Vector<Mixture> mixtures;
    Vector<Vec3> positions;
    Vector<Triangle> triangles;
    Vector<int> sources;
    Vector<int> halves;

    // Points round the rim, one for each place.
    Vector<int> rim;

private:
    Edge directed(int triangle, int corner) const
    {
        return {triangles[triangle][corner], triangles[triangle][(corner + 1) % 3]};
    }

    void cutLoop(const Vector<double>& places);
    int cutEdge(int from, int to, double amount);
    void cutTriangle(int from, int to, int middle);
    void separateHalves();

    std::map<Edge, int> owners;
};

void CutSkin::cutLoop(const Vector<double>& places)
{
    auto count = skin.loop.size();
    auto next = 0;

    for (auto index = 0; index < count; ++index)
    {
        auto start = skin.loopPlaces[index];
        auto end = index + 1 < count ? skin.loopPlaces[index + 1] : 1.0;
        auto from = skin.loop[index];
        auto to = skin.loop[(index + 1) % count];

        rim.add(from);
        ++next;

        auto reached = start;

        while (next < places.size() && places[next] < end - samePlace)
        {
            auto amount = (places[next] - reached) / (end - reached);
            from = cutEdge(from, to, amount);
            reached = places[next];
            rim.add(from);
            ++next;
        }
    }

    assert(rim.size() == places.size());
}

int CutSkin::cutEdge(int from, int to, double amount)
{
    auto middle = mixtures.size();
    auto mixture = Mixture {};
    mixture.add(mixtures[from], 1.0 - amount);
    mixture.add(mixtures[to], amount);
    mixtures.add(mixture);
    positions.add(lerp(positions[from], positions[to], (float) amount));

    cutTriangle(from, to, middle);
    cutTriangle(to, from, middle);
    return middle;
}

void CutSkin::cutTriangle(int from, int to, int middle)
{
    auto found = owners.find({from, to});
    assert(found != owners.end());

    auto index = found->second;
    auto old = triangles[index];
    auto corner = 0;

    while (old[corner] != from)
        ++corner;

    auto apex = old[(corner + 2) % 3];
    auto added = triangles.size();

    triangles[index] = Triangle {from, middle, apex};
    triangles.add(Triangle {middle, to, apex});
    sources.add(sources[index]);
    owners.erase(found);

    for (auto triangle: {index, added})
        for (auto side = 0; side < 3; ++side)
            owners[directed(triangle, side)] = triangle;
}

void CutSkin::separateHalves()
{
    auto onRim = std::map<Edge, bool> {};

    for (auto index = 0; index < rim.size(); ++index)
        onRim[edgeBetween(rim[index], rim[(index + 1) % rim.size()])] = true;

    halves.assign((std::size_t) triangles.size(), 1);

    auto start = owners.find({rim[0], rim[1]})->second;
    auto waiting = Vector<int> {start};
    halves[start] = 0;

    while (!waiting.empty())
    {
        auto triangle = waiting.back();
        waiting.getVector().pop_back();

        for (auto corner = 0; corner < 3; ++corner)
        {
            auto edge = directed(triangle, corner);

            if (onRim.contains(edgeBetween(edge.first, edge.second)))
                continue;

            auto neighbour = owners.find({edge.second, edge.first});
            assert(neighbour != owners.end());

            if (halves[neighbour->second] == 1)
            {
                halves[neighbour->second] = 0;
                waiting.add(neighbour->second);
            }
        }
    }
}

// Rows of positive weights that hold every inner point among its neighbours.
struct SpreadSystem
{
    struct Entry
    {
        int column = 0;
        double weight = 0.0;
    };

    void multiply(const Vector<double>& x, Vector<double>& result) const
    {
        for (auto row = 0; row < rows.size(); ++row)
        {
            auto sum = x[row];

            for (const auto& entry: rows[row])
                sum -= entry.weight * x[entry.column];

            result[row] = sum;
        }
    }

    // Stabilised biconjugate gradients.
    void solve(const Vector<double>& right, Vector<double>& x) const
    {
        auto count = rows.size();
        auto dotOf = [&](const Vector<double>& a, const Vector<double>& b)
        {
            auto sum = 0.0;

            for (auto index = 0; index < count; ++index)
                sum += a[index] * b[index];

            return sum;
        };

        auto r = Vector<double>(count);
        multiply(x, r);

        for (auto index = 0; index < count; ++index)
            r[index] = right[index] - r[index];

        auto shadow = r;
        auto p = r;
        auto v = Vector<double>(count);
        auto t = Vector<double>(count);
        auto rho = dotOf(shadow, r);
        auto first = std::sqrt(std::max(1.e-30, dotOf(r, r)));

        for (auto pass = 0; pass < 4000; ++pass)
        {
            if (std::sqrt(dotOf(r, r)) < 1.e-13 * first)
                return;

            multiply(p, v);
            auto alpha = rho / dotOf(shadow, v);

            for (auto index = 0; index < count; ++index)
            {
                x[index] += alpha * p[index];
                r[index] -= alpha * v[index];
            }

            multiply(r, t);
            auto omega = dotOf(t, r) / std::max(1.e-300, dotOf(t, t));

            for (auto index = 0; index < count; ++index)
            {
                x[index] += omega * r[index];
                r[index] -= omega * t[index];
            }

            auto before = rho;
            rho = dotOf(shadow, r);
            auto beta = rho / before * alpha / omega;

            for (auto index = 0; index < count; ++index)
                p[index] = r[index] + beta * (p[index] - omega * v[index]);
        }
    }

    Vector<Vector<Entry>> rows;
};

Vector<DiscPoint> CutSkin::spread(int half) const
{
    auto result = Vector<DiscPoint> {};
    result.resize(positions.size());

    auto x = Vector<double>(positions.size());
    auto y = Vector<double>(positions.size());
    auto isRim = Vector<char> {};
    isRim.resize(positions.size(), 0);

    for (auto index = 0; index < rim.size(); ++index)
    {
        auto angle = 2.0 * 3.14159265358979323846 * index / rim.size();
        x[rim[index]] = std::cos(angle);
        y[rim[index]] = std::sin(angle);
        isRim[rim[index]] = 1;
    }

    // Mean values, which keep the shapes of the triangles about as they are.
    auto weights = std::map<Edge, double> {};
    auto unknowns = Vector<int> {};
    unknowns.resize(positions.size(), -1);
    auto points = Vector<int> {};

    for (auto index = 0; index < triangles.size(); ++index)
    {
        if (halves[index] != half)
            continue;

        for (auto corner = 0; corner < 3; ++corner)
        {
            auto here = triangles[index][corner];
            auto next = triangles[index][(corner + 1) % 3];
            auto last = triangles[index][(corner + 2) % 3];

            if (isRim[here])
                continue;

            if (unknowns[here] < 0)
            {
                unknowns[here] = points.size();
                points.add(here);
            }

            auto toNext = positions[next] - positions[here];
            auto toLast = positions[last] - positions[here];
            auto nextLength = std::max(1.e-5f, length(toNext));
            auto lastLength = std::max(1.e-5f, length(toLast));
            auto cosine =
                std::clamp((double) dot(toNext, toLast) / (nextLength * lastLength),
                           -0.9999,
                           0.9999);
            auto tangent = std::max(1.e-3, std::tan(std::acos(cosine) * 0.5));

            weights[{here, next}] += tangent / nextLength;
            weights[{here, last}] += tangent / lastLength;
        }
    }

    auto system = SpreadSystem {};
    system.rows.resize(points.size());
    auto rightX = Vector<double>(points.size());
    auto rightY = Vector<double>(points.size());
    auto sums = Vector<double>(points.size());

    for (const auto& [edge, weight]: weights)
        sums[unknowns[edge.first]] += weight;

    for (const auto& [edge, weight]: weights)
    {
        auto row = unknowns[edge.first];
        auto share = weight / sums[row];

        if (isRim[edge.second])
        {
            rightX[row] += share * x[edge.second];
            rightY[row] += share * y[edge.second];
        }
        else
            system.rows[row].add({unknowns[edge.second], share});
    }

    auto solvedX = rightX;
    auto solvedY = rightY;
    system.solve(rightX, solvedX);
    system.solve(rightY, solvedY);

    for (auto index = 0; index < points.size(); ++index)
    {
        x[points[index]] = solvedX[index];
        y[points[index]] = solvedY[index];
    }

    for (auto index = 0; index < positions.size(); ++index)
        result[index] = {std::llround(x[index] * discRadius),
                         std::llround(y[index] * discRadius)};

    return result;
}

// One of the two skins as it lies on the disc, all its triangles counter-clockwise.
struct Sheet
{
    Vector<DiscPoint> places;
    Vector<Triangle> triangles;

    // In CutSkin::triangles.
    Vector<int> origins;

    // The place on the rim of a point that is on it, or -1.
    Vector<int> rimIndex;
};

Sheet sheetOf(const CutSkin& skin, int half)
{
    auto result = Sheet {};
    result.places = skin.spread(half);
    result.rimIndex.resize(skin.positions.size(), -1);

    for (auto index = 0; index < skin.rim.size(); ++index)
        result.rimIndex[skin.rim[index]] = index;

    for (auto index = 0; index < skin.triangles.size(); ++index)
    {
        if (skin.halves[index] != half)
            continue;

        auto triangle = skin.triangles[index];

        // The other half is seen from inside.
        if (half == 1)
            std::swap(triangle[1], triangle[2]);

        result.triangles.add(triangle);
        result.origins.add(index);
    }

    return result;
}

class Refiner
{
public:
    Refiner(const CutSkin& firstSkin, const CutSkin& secondSkin)
        : first(firstSkin)
        , second(secondSkin)
    {
    }

    SurfaceMatch refine()
    {
        for (auto half = 0; half < 2; ++half)
            refineHalf(half);

        return std::move(match);
    }

private:
    enum class Kind
    {
        Rim,
        First,
        Second,
        Crossing
    };

    // What a corner of the refinement is: a point of the rim, a point of one skin
    // inside the other's triangle, or where an edge of each cross.
    struct Corner
    {
        auto operator<=>(const Corner&) const = default;

        Kind kind = Kind::Rim;
        int a = 0;
        int b = 0;
        int c = 0;
        int d = 0;
    };

    // The part of one triangle's edge that is inside the other triangle.
    struct Stretch
    {
        Corner from;
        Corner to;
    };

    struct Pair
    {
        const Triangle& a;
        const Triangle& b;
    };

    void refineHalf(int half);
    void refinePair(int a, int b);

    // The corners where an edge of `own` enters and leaves `other`.
    bool clip(const Sheet& own,
              const Triangle& ownTriangle,
              int side,
              const Sheet& other,
              const Triangle& otherTriangle,
              bool isFirst,
              Stretch& result) const;

    static Corner cornerAt(const Sheet& sheet, int point, bool isFirst)
    {
        auto onRim = sheet.rimIndex[point];
        return onRim >= 0 ? Corner {Kind::Rim, onRim}
                          : Corner {isFirst ? Kind::First : Kind::Second, point};
    }

    static Corner crossing(const Edge& ofOwn, const Edge& ofOther, bool isFirst)
    {
        const auto& one = isFirst ? ofOwn : ofOther;
        const auto& two = isFirst ? ofOther : ofOwn;
        return {Kind::Crossing, one.first, one.second, two.first, two.second};
    }

    int pointFor(const Corner& corner, const Pair& pair);
    MatchedPoint pointAt(const Corner& corner, const Pair& pair) const;

    const CutSkin& first;
    const CutSkin& second;
    Sheet firstSheet;
    Sheet secondSheet;
    int currentHalf = 0;
    std::map<std::pair<int, Corner>, int> known;
    SurfaceMatch match;
};

bool Refiner::clip(const Sheet& own,
                   const Triangle& ownTriangle,
                   int side,
                   const Sheet& other,
                   const Triangle& otherTriangle,
                   bool isFirst,
                   Stretch& result) const
{
    auto from = ownTriangle[side];
    auto to = ownTriangle[(side + 1) % 3];
    const auto& fromPlace = own.places[from];
    const auto& toPlace = own.places[to];

    result = {cornerAt(own, from, isFirst), cornerAt(own, to, isFirst)};
    auto entersAt = -1;
    auto leavesAt = -1;
    auto isEntryFound = true;
    auto isExitFound = true;

    for (auto line = 0; line < 3; ++line)
    {
        auto a = otherTriangle[line];
        auto b = otherTriangle[(line + 1) % 3];
        const auto& aPlace = other.places[a];
        const auto& bPlace = other.places[b];
        auto start = signOf(orientation(aPlace, bPlace, fromPlace));
        auto end = signOf(orientation(aPlace, bPlace, toPlace));

        // The same edge in both, which then belongs to the first.
        if (start == 0 && end == 0)
            return isFirst && result.from == cornerAt(other, a, !isFirst);

        if (start <= 0 && end <= 0)
            return false;

        if (start >= 0 && end >= 0)
            continue;

        auto isCrossed = signOf(orientation(fromPlace, toPlace, aPlace))
                             * signOf(orientation(fromPlace, toPlace, bPlace))
                         < 0;

        if (start < 0)
        {
            isEntryFound = isEntryFound && entersAt >= 0;

            if (isCrossed)
            {
                entersAt = line;
                isEntryFound = true;
                result.from =
                    crossing(edgeBetween(from, to), edgeBetween(a, b), isFirst);
            }
            else if (entersAt < 0)
                isEntryFound = false;
        }
        else
        {
            isExitFound = isExitFound && leavesAt >= 0;

            if (isCrossed)
            {
                leavesAt = line;
                isExitFound = true;
                result.to =
                    crossing(edgeBetween(from, to), edgeBetween(a, b), isFirst);
            }
            else if (leavesAt < 0)
                isExitFound = false;
        }
    }

    // Outside where it would have to come in, it passes the triangle by.
    return isEntryFound && isExitFound && !(result.from == result.to);
}

void Refiner::refinePair(int a, int b)
{
    const auto& one = firstSheet.triangles[a];
    const auto& two = secondSheet.triangles[b];

    auto stretches = Array<Stretch, 6> {};
    auto count = 0;

    for (auto side = 0; side < 3; ++side)
        if (clip(firstSheet, one, side, secondSheet, two, true, stretches[count]))
            ++count;

    for (auto side = 0; side < 3; ++side)
        if (clip(secondSheet, two, side, firstSheet, one, false, stretches[count]))
            ++count;

    if (count < 3)
        return;

    // What the two share is convex, so its sides follow one another.
    auto corners = Vector<Corner> {stretches[0].from};
    auto end = stretches[0].to;

    while (end != corners[0] && corners.size() <= count)
    {
        corners.add(end);
        auto found = false;

        for (auto index = 1; index < count && !found; ++index)
            if (stretches[index].from == end)
            {
                end = stretches[index].to;
                found = true;
            }

        assert(found);

        if (!found)
            return;
    }

    auto pair = Pair {one, two};
    auto points = Vector<int> {};

    for (const auto& corner: corners)
        points.add(pointFor(corner, pair));

    for (auto corner = 1; corner + 1 < points.size(); ++corner)
    {
        auto triangle =
            MatchedTriangle {{points[0], points[corner], points[corner + 1]},
                             first.sources[firstSheet.origins[a]],
                             second.sources[secondSheet.origins[b]]};

        if (currentHalf == 1)
            std::swap(triangle.points[1], triangle.points[2]);

        match.triangles.add(triangle);
    }
}

int Refiner::pointFor(const Corner& corner, const Pair& pair)
{
    // The rim is the same in both halves.
    auto half = corner.kind == Kind::Rim ? 0 : currentHalf;
    auto key = std::pair {half, corner};
    auto found = known.find(key);

    if (found != known.end())
        return found->second;

    auto index = match.points.size();
    match.points.add(pointAt(corner, pair));
    known.emplace(key, index);
    return index;
}

MatchedPoint Refiner::pointAt(const Corner& corner, const Pair& pair) const
{
    auto within =
        [](const Sheet& sheet, const Triangle& triangle, const DiscPoint& place)
    {
        auto shares = Array<double, 3> {};
        auto sum = 0.0;

        for (auto index = 0; index < 3; ++index)
        {
            const auto& a = sheet.places[triangle[(index + 1) % 3]];
            const auto& b = sheet.places[triangle[(index + 2) % 3]];
            shares[index] = std::max(0.0, (double) orientation(a, b, place));
            sum += shares[index];
        }

        for (auto& share: shares)
            share /= sum;

        return shares;
    };

    auto mixed = [&](const CutSkin& skin,
                     const Sheet& sheet,
                     const Triangle& triangle,
                     const DiscPoint& place)
    {
        auto shares = within(sheet, triangle, place);
        auto result = Mixture {};

        for (auto index = 0; index < 3; ++index)
            result.add(skin.mixtures[triangle[index]], shares[index]);

        return result.place();
    };

    auto between =
        [](const CutSkin& skin, int from, int to, double before, double after)
    {
        auto amount = before / (before - after);
        auto result = Mixture {};
        result.add(skin.mixtures[from], 1.0 - amount);
        result.add(skin.mixtures[to], amount);
        return result.place();
    };

    switch (corner.kind)
    {
        case Kind::Rim:
            return {first.mixtures[first.rim[corner.a]].place(),
                    second.mixtures[second.rim[corner.a]].place()};
        case Kind::First:
            return {first.mixtures[corner.a].place(),
                    mixed(second, secondSheet, pair.b, firstSheet.places[corner.a])};
        case Kind::Second:
            return {mixed(first, firstSheet, pair.a, secondSheet.places[corner.a]),
                    second.mixtures[corner.a].place()};
        case Kind::Crossing:
            break;
    }

    const auto& a = firstSheet.places[corner.a];
    const auto& b = firstSheet.places[corner.b];
    const auto& c = secondSheet.places[corner.c];
    const auto& d = secondSheet.places[corner.d];

    return {between(first,
                    corner.a,
                    corner.b,
                    (double) orientation(c, d, a),
                    (double) orientation(c, d, b)),
            between(second,
                    corner.c,
                    corner.d,
                    (double) orientation(a, b, c),
                    (double) orientation(a, b, d))};
}

void Refiner::refineHalf(int half)
{
    currentHalf = half;
    firstSheet = sheetOf(first, half);
    secondSheet = sheetOf(second, half);

    struct Box
    {
        std::int64_t left;
        std::int64_t right;
        std::int64_t low;
        std::int64_t high;
        int triangle;
    };

    auto boxesOf = [](const Sheet& sheet)
    {
        auto boxes = Vector<Box> {};

        for (auto index = 0; index < sheet.triangles.size(); ++index)
        {
            const auto& triangle = sheet.triangles[index];
            auto x = [&](int corner) { return sheet.places[triangle[corner]].x; };
            auto y = [&](int corner) { return sheet.places[triangle[corner]].y; };

            boxes.add({std::min({x(0), x(1), x(2)}),
                       std::max({x(0), x(1), x(2)}),
                       std::min({y(0), y(1), y(2)}),
                       std::max({y(0), y(1), y(2)}),
                       index});
        }

        return boxes;
    };

    // The second's triangles by the columns of the disc they reach into.
    constexpr auto columnCount = 256;
    auto columnOf = [](std::int64_t x)
    {
        auto share = ((double) x / discRadius + 1.0) * 0.5;
        return std::clamp((int) (share * columnCount), 0, columnCount - 1);
    };

    auto columns = Vector<Vector<Box>> {};
    columns.resize(columnCount);

    for (const auto& box: boxesOf(secondSheet))
        for (auto column = columnOf(box.left); column <= columnOf(box.right);
             ++column)
            columns[column].add(box);

    for (const auto& box: boxesOf(firstSheet))
    {
        auto start = columnOf(box.left);

        for (auto column = start; column <= columnOf(box.right); ++column)
            for (const auto& other: columns[column])
            {
                // A pair is met first in the first column both reach.
                if (column != std::max(start, columnOf(other.left)))
                    continue;

                if (other.left < box.right && box.left < other.right
                    && other.low < box.high && box.low < other.high)
                    refinePair(box.triangle, other.triangle);
            }
    }
}

Vector<double> placesOfBoth(const SkinToMatch& first, SkinToMatch& second)
{
    // Points nearly at the same place become one, or a sliver would come between.
    auto places = first.loopPlaces;

    for (auto& place: second.loopPlaces)
    {
        auto near = std::lower_bound(
            first.loopPlaces.begin(), first.loopPlaces.end(), place - samePlace);

        if (near != first.loopPlaces.end() && *near <= place + samePlace)
            place = *near;
        else
            places.add(place);
    }

    std::sort(places.begin(), places.end());
    return places;
}
} // namespace

SurfaceMatch matchSurfaces(const SkinToMatch& first, const SkinToMatch& second)
{
    auto adjusted = second;
    auto places = placesOfBoth(first, adjusted);
    auto cutFirst = CutSkin {first, places};
    auto cutSecond = CutSkin {adjusted, places};
    return Refiner {cutFirst, cutSecond}.refine();
}
} // namespace MissingFigure
