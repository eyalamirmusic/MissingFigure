#include "FieldTile.h"

#include <algorithm>
#include <cmath>
#include <span>

namespace MissingFigure
{
namespace
{
constexpr auto drawnWidth = FieldLattice::drawnWidth;

// How far ahead of its wings' ends a finished bird's beak is. More than the drawn
// width, so the wings sweep back past the tail.
constexpr auto birdReach = 1.46f;
constexpr auto junctionShift = (birdReach - drawnWidth * 0.5f) * 0.5f;

// The light bird's lower wing from its end to the beak: the bottom of the wing, the
// breast, the throat. Read the other way it is the dark bird's crown and upper wing.
constexpr Vec2 leadingDrawing[] = {{0.f, 0.f},
                                   {0.10f, 0.028f},
                                   {0.155f, 0.066f},
                                   {0.225f, 0.082f},
                                   {0.31f, 0.068f},
                                   {0.44f, 0.078f},
                                   {0.58f, 0.125f},
                                   {0.74f, 0.235f},
                                   {0.88f, 0.345f},
                                   {1.f, 0.41f},
                                   {1.12f, 0.438f},
                                   {1.22f, 0.436f},
                                   {1.295f, 0.428f},
                                   {1.365f, 0.455f},
                                   {birdReach, 0.5f}};

// The back of the light bird's upper wing, from its end out to the longest feather
// and in over the others to the tail.
constexpr auto tailReach = birdReach - drawnWidth;
constexpr Vec2 trailingDrawing[] = {{0.f, 0.5f},
                                    {-0.09f, 0.492f},
                                    {-0.20f, 0.462f},
                                    {-0.33f, 0.455f},
                                    {-0.22f, 0.41f},
                                    {-0.19f, 0.375f},
                                    {-0.07f, 0.36f},
                                    {-0.05f, 0.30f},
                                    {0.08f, 0.285f},
                                    {0.10f, 0.225f},
                                    {0.23f, 0.21f},
                                    {0.25f, 0.15f},
                                    {0.38f, 0.135f},
                                    {0.50f, 0.095f},
                                    {0.60f, 0.055f},
                                    {0.52f, 0.05f},
                                    {0.43f, 0.055f},
                                    {tailReach, 0.f}};

constexpr int trailingCusps[] = {3, 5, 7, 9, 11, 14};

// The same edges before they have any detail, as cubic curves.
constexpr Vec2 leadingCurve[] = {
    {0.f, 0.f}, {0.60f, 0.06f}, {0.85f, 0.44f}, {birdReach, 0.5f}};
constexpr Vec2 trailingCurve[] = {
    {0.f, 0.5f}, {-0.45f, 0.40f}, {0.75f, 0.10f}, {tailReach, 0.f}};

constexpr auto stepsPerPart = 3;

struct EdgePoint
{
    // The part of the way from one junction to the other.
    float along = 0.f;

    // From the straight line between them.
    Vec2 curved;
    Vec2 detailed;
};

using Edge = Vector<EdgePoint>;

// The direction of a smooth curve through b, by its distances to a and c.
Vec2 directionThrough(const Vec2& a, const Vec2& b, const Vec2& c)
{
    auto before = length(b - a);
    auto after = length(c - b);

    return ((b - a) * (after / before) + (c - b) * (before / after))
           * (1.f / (before + after));
}

Vector<Vec2> smoothed(std::span<const Vec2> drawing, std::span<const int> cusps)
{
    auto last = (int) drawing.size() - 1;
    auto result = Vector<Vec2> {};

    auto isCusp = [&](int index)
    {
        return index == 0 || index == last
               || std::find(cusps.begin(), cusps.end(), index) != cusps.end();
    };

    for (auto part = 0; part < last; ++part)
    {
        auto from = drawing[part];
        auto to = drawing[part + 1];
        auto distance = length(to - from);
        auto leaving =
            isCusp(part) ? to - from
                         : directionThrough(drawing[part - 1], from, to) * distance;
        auto arriving =
            isCusp(part + 1)
                ? to - from
                : directionThrough(from, to, drawing[part + 2]) * distance;

        for (auto step = 0; step < stepsPerPart; ++step)
        {
            auto t = (float) step / (float) stepsPerPart;
            auto t2 = t * t;
            auto t3 = t2 * t;
            result.add(from * (2.f * t3 - 3.f * t2 + 1.f)
                       + leaving * (t3 - 2.f * t2 + t) + to * (3.f * t2 - 2.f * t3)
                       + arriving * (t3 - t2));
        }
    }

    result.add(drawing[last]);
    return result;
}

Vec2 cubicPoint(std::span<const Vec2> curve, float t)
{
    auto s = 1.f - t;
    return curve[0] * (s * s * s) + curve[1] * (3.f * s * s * t)
           + curve[2] * (3.f * s * t * t) + curve[3] * (t * t * t);
}

Edge buildEdge(std::span<const Vec2> drawing,
               std::span<const int> cusps,
               std::span<const Vec2> curve)
{
    auto points = smoothed(drawing, cusps);
    auto distances = Vector<float> {};
    auto total = 0.f;

    for (auto index = 0; index < points.size(); ++index)
    {
        total += index > 0 ? length(points[index] - points[index - 1]) : 0.f;
        distances.add(total);
    }

    auto edge = Edge {};

    for (auto index = 0; index < points.size(); ++index)
    {
        auto along = distances[index] / total;
        auto straight = lerp(points.front(), points.back(), along);
        edge.add(
            {along, cubicPoint(curve, along) - straight, points[index] - straight});
    }

    return edge;
}

const Edge& leadingShape()
{
    static const auto edge = buildEdge(leadingDrawing, {}, leadingCurve);
    return edge;
}

const Edge& trailingShape()
{
    static const auto edge =
        buildEdge(trailingDrawing, trailingCusps, trailingCurve);
    return edge;
}

// The junctions slide first, then the edges bow, then they break into feathers;
// what is left of the way is for the marks inside.
float shiftAt(float progress)
{
    return junctionShift * smoothRamp(0.f, 0.75f, progress);
}

Vector<Vec2> placedEdge(const Edge& shape,
                        const Vec2& from,
                        const Vec2& to,
                        bool isReflected,
                        float progress,
                        const FieldLattice& lattice)
{
    auto bowed = smoothRamp(0.f, 0.7f, progress);
    auto broken = smoothRamp(0.3f, 0.8f, progress);
    auto result = Vector<Vec2> {};

    for (const auto& point: shape)
    {
        auto offset = lerp(point.curved, point.detailed, broken) * bowed;

        if (isReflected)
            offset.x = -offset.x;

        result.add(lattice.toPlane(lerp(from, to, point.along) + offset));
    }

    // Exactly, because each of the edges that meet there gives it to some tile.
    result.front() = lattice.toPlane(from);
    result.back() = lattice.toPlane(to);
    return result;
}

// Without the last point, which the next edge starts with.
void addForward(Vector<Vec2>& outline, const Vector<Vec2>& edge)
{
    for (auto index = 0; index < edge.size() - 1; ++index)
        outline.add(edge[index]);
}

void addBackward(Vector<Vec2>& outline, const Vector<Vec2>& edge)
{
    for (auto index = edge.size() - 1; index > 0; --index)
        outline.add(edge[index]);
}

float cross(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

float areaOf(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return cross(b - a, c - a);
}
} // namespace

float smoothRamp(float from, float to, float value)
{
    auto amount = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

float FieldLattice::cellArea() const
{
    return std::abs(cross(across, along));
}

Vec2 FieldLattice::toPlane(const Vec2& drawn) const
{
    return across * (drawn.x / drawnWidth) + along * drawn.y;
}

int fieldOutlineSize()
{
    return 2 * (leadingShape().size() + trailingShape().size() - 2);
}

FieldTiling::FieldTiling(ProgressAtLevel progressToUse,
                         const FieldLattice& latticeToUse)
    : progressAtLevel(std::move(progressToUse))
    , fieldLattice(latticeToUse)
{
}

int FieldTiling::middleLevel(const FieldAddress& address)
{
    return 2 * address.row + (address.colour == FieldColour::Light ? 1 : 0);
}

float FieldTiling::progressAt(int level) const
{
    return std::clamp(progressAtLevel(level), 0.f, 1.f);
}

Vec2 FieldTiling::drawnJunction(int column, int level) const
{
    auto isEven = level % 2 == 0;
    auto shift = shiftAt(progressAt(level));
    auto x = drawnWidth * ((float) column + (isEven ? 0.f : 0.5f))
             + (isEven ? -shift : shift);

    return {x, 0.5f * (float) level};
}

Vec2 FieldTiling::junction(int column, int level) const
{
    return fieldLattice.toPlane(drawnJunction(column, level));
}

// Up from a junction to the one ahead of it for the light birds, and on from there
// to the one behind it.
Vector<Vec2> FieldTiling::leadingEdge(int column, int lowerLevel) const
{
    return placedEdge(leadingShape(),
                      drawnJunction(column, lowerLevel),
                      drawnJunction(column, lowerLevel + 1),
                      lowerLevel % 2 != 0,
                      (progressAt(lowerLevel) + progressAt(lowerLevel + 1)) * 0.5f,
                      fieldLattice);
}

// Down the back of the light tile of this column.
Vector<Vec2> FieldTiling::trailingEdge(int column, int upperLevel) const
{
    auto isEven = upperLevel % 2 == 0;

    return placedEdge(trailingShape(),
                      drawnJunction(isEven ? column : column - 1, upperLevel),
                      drawnJunction(isEven ? column - 1 : column, upperLevel - 1),
                      !isEven,
                      (progressAt(upperLevel) + progressAt(upperLevel - 1)) * 0.5f,
                      fieldLattice);
}

FieldTile FieldTiling::tile(const FieldAddress& address) const
{
    auto column = address.column;
    auto middle = middleLevel(address);
    auto result = FieldTile {};
    result.address = address;
    result.progress = std::min(
        {progressAt(middle - 1), progressAt(middle), progressAt(middle + 1)});

    result.upperWing = junction(column, middle + 1);
    result.lowerWing = junction(column, middle - 1);
    result.beak = junction(column, middle);

    if (result.isLight())
    {
        result.tail = junction(column - 1, middle);
        addForward(result.outline, leadingEdge(column, middle - 1));
        addForward(result.outline, leadingEdge(column, middle));
        addForward(result.outline, trailingEdge(column, middle + 1));
        addForward(result.outline, trailingEdge(column, middle));
    }
    else
    {
        result.tail = junction(column + 1, middle);
        addBackward(result.outline, trailingEdge(column + 1, middle));
        addBackward(result.outline, trailingEdge(column + 1, middle + 1));
        addBackward(result.outline, leadingEdge(column, middle));
        addBackward(result.outline, leadingEdge(column, middle - 1));
    }

    return result;
}

Vector<int> triangulateField(const Vector<Vec2>& outline)
{
    // Of the area of the outline's own square: points on a straight side are flat
    // only to within rounding.
    auto lowest = outline[0];
    auto highest = outline[0];

    for (const auto& point: outline)
    {
        lowest = {std::min(lowest.x, point.x), std::min(lowest.y, point.y)};
        highest = {std::max(highest.x, point.x), std::max(highest.y, point.y)};
    }

    auto size = highest - lowest;
    auto flat = 1.e-6f * dot(size, size);

    auto result = Vector<int> {};
    auto remaining = Vector<int> {};

    for (auto index = 0; index < outline.size(); ++index)
        remaining.add(index);

    while (remaining.size() > 3)
    {
        auto count = remaining.size();

        auto cornerArea = [&](int place)
        {
            return areaOf(outline[remaining[(place + count - 1) % count]],
                          outline[remaining[place]],
                          outline[remaining[(place + 1) % count]]);
        };

        // Only these can lie in an ear.
        auto inward = Vector<int> {};

        for (auto place = 0; place < count; ++place)
            if (cornerArea(place) <= flat)
                inward.add(remaining[place]);

        auto best = 0;
        auto bestQuality = -1.f;

        for (auto place = 0; place < count; ++place)
        {
            auto before = remaining[(place + count - 1) % count];
            auto tip = remaining[place];
            auto after = remaining[(place + 1) % count];
            auto a = outline[before];
            auto b = outline[tip];
            auto c = outline[after];
            auto area = areaOf(a, b, c);
            auto longest =
                std::max({dot(b - a, b - a), dot(c - b, c - b), dot(a - c, a - c)});
            auto quality = area / longest;

            if (area <= 0.f || quality <= bestQuality)
                continue;

            auto isBlocking = [&](int other)
            {
                auto point = outline[other];
                return other != before && other != tip && other != after
                       && areaOf(a, b, point) >= -flat
                       && areaOf(b, c, point) >= -flat
                       && areaOf(c, a, point) >= -flat;
            };

            if (std::none_of(inward.begin(), inward.end(), isBlocking))
            {
                best = place;
                bestQuality = quality;
            }
        }

        result.add({remaining[(best + count - 1) % count],
                    remaining[best],
                    remaining[(best + 1) % count]});
        remaining.erase(remaining.begin() + best);
    }

    result.add({remaining[0], remaining[1], remaining[2]});
    return result;
}
} // namespace MissingFigure
