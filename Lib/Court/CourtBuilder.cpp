#include "CourtBuilder.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace MissingFigure
{
namespace
{
float crossOf(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

float turnAt(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return crossOf(b - a, c - b);
}

float signedArea(const Outline& outline)
{
    auto doubled = 0.f;

    for (auto index = 0; index < outline.size(); ++index)
        doubled += crossOf(outline[index] - outline[0],
                           outline[(index + 1) % outline.size()] - outline[0]);

    return doubled * 0.5f;
}

Outline reversed(const Outline& outline)
{
    auto result = Outline {};

    for (auto index = outline.size() - 1; index >= 0; --index)
        result.add(outline[index]);

    return result;
}

Outline wound(const Outline& outline, bool counterClockwise)
{
    return (signedArea(outline) > 0.f) == counterClockwise ? outline
                                                           : reversed(outline);
}

bool segmentsCross(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d)
{
    if (a == c || a == d || b == c || b == d)
        return false;

    auto sideC = crossOf(b - a, c - a);
    auto sideD = crossOf(b - a, d - a);
    auto sideA = crossOf(d - c, a - c);
    auto sideB = crossOf(d - c, b - c);

    return sideC * sideD <= 0.f && sideA * sideB <= 0.f;
}

// Corners indexed into one list, outline first and then each hole.
struct Region
{
    Region(const Outline& outline, const Vector<Outline>& holes)
    {
        loops.add(outline);

        for (const auto& hole: holes)
            loops.add(hole);

        for (const auto& loop: loops)
        {
            starts.add(points.size());

            for (const auto& corner: loop)
                points.add(corner);
        }
    }

    bool isClear(const Vec2& a, const Vec2& b) const
    {
        for (const auto& loop: loops)
            for (auto index = 0; index < loop.size(); ++index)
                if (segmentsCross(
                        a, b, loop[index], loop[(index + 1) % loop.size()]))
                    return false;

        return true;
    }

    // One loop through every corner, each hole reached by a cut walked both ways.
    Vector<int> joined() const
    {
        auto path = Vector<int> {};

        for (auto index = 0; index < loops[0].size(); ++index)
            path.add(index);

        for (auto hole = 1; hole < loops.size(); ++hole)
            joinHole(path, hole);

        return path;
    }

    void joinHole(Vector<int>& path, int hole) const
    {
        auto nearest = std::numeric_limits<float>::max();
        auto pathSpot = 0;
        auto holeSpot = 0;

        for (auto spot = 0; spot < path.size(); ++spot)
            for (auto corner = 0; corner < loops[hole].size(); ++corner)
            {
                const auto& from = points[path[spot]];
                const auto& to = loops[hole][corner];
                auto apart = distance(from, to);

                if (apart < nearest && isClear(from, to))
                {
                    nearest = apart;
                    pathSpot = spot;
                    holeSpot = corner;
                }
            }

        auto result = Vector<int> {};

        for (auto spot = 0; spot <= pathSpot; ++spot)
            result.add(path[spot]);

        for (auto step = 0; step <= loops[hole].size(); ++step)
            result.add(starts[hole] + (holeSpot + step) % loops[hole].size());

        for (auto spot = pathSpot; spot < path.size(); ++spot)
            result.add(path[spot]);

        path = result;
    }

    Vector<Outline> loops;
    Vector<int> starts;
    Vector<Vec2> points;
};

bool isEar(const Region& region, const Vector<int>& path, int spot)
{
    auto count = path.size();
    const auto& a = region.points[path[(spot + count - 1) % count]];
    const auto& b = region.points[path[spot]];
    const auto& c = region.points[path[(spot + 1) % count]];

    if (turnAt(a, b, c) <= 1.e-6f)
        return false;

    for (auto index: path)
    {
        const auto& other = region.points[index];

        if (other == a || other == b || other == c)
            continue;

        if (crossOf(b - a, other - a) >= 0.f && crossOf(c - b, other - b) >= 0.f
            && crossOf(a - c, other - c) >= 0.f)
            return false;
    }

    return true;
}

// Triples of corner indices, counter-clockwise. Prefers the roundest ear, to keep
// slivers out of the large walls.
Vector<int> triangulated(const Region& region)
{
    auto path = region.joined();
    auto result = Vector<int> {};

    while (path.size() >= 3)
    {
        auto best = -1;
        auto bestSpan = std::numeric_limits<float>::max();

        for (auto spot = 0; spot < path.size(); ++spot)
        {
            auto count = path.size();
            auto span = distance(region.points[path[(spot + count - 1) % count]],
                                 region.points[path[(spot + 1) % count]]);

            if (span < bestSpan && isEar(region, path, spot))
            {
                best = spot;
                bestSpan = span;
            }
        }

        auto count = path.size();

        auto turn = [&](int spot)
        {
            return std::abs(turnAt(region.points[path[(spot + count - 1) % count]],
                                   region.points[path[spot]],
                                   region.points[path[(spot + 1) % count]]));
        };

        // Only corners in a line are left: take the straightest, so it stays closed.
        if (best < 0)
        {
            best = 0;

            for (auto spot = 1; spot < count; ++spot)
                if (turn(spot) < turn(best))
                    best = spot;
        }

        result.add(path[(best + count - 1) % count]);
        result.add(path[best]);
        result.add(path[(best + 1) % count]);
        path.erase(path.begin() + best);
    }

    return result;
}

// Extruding coordinates: `first` and `second` across, their cross product along.
struct Axes
{
    static Axes of(CourtAxis axis)
    {
        if (axis == CourtAxis::X)
            return {{0.f, 1.f, 0.f}, {0.f, 0.f, 1.f}};

        if (axis == CourtAxis::Y)
            return {{0.f, 0.f, 1.f}, {1.f, 0.f, 0.f}};

        return {{1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}};
    }

    Vec3 along() const { return cross(first, second); }

    Vec3 point(const Vec2& corner, float distance) const
    {
        return first * corner.x + second * corner.y + along() * distance;
    }

    Vec3 first;
    Vec3 second;
};

// Courses run level for the player on every upright face, and share one origin, so
// neighbouring solids line up.
SurfacePlane masonryPlane(const Vec3& normal)
{
    auto vertical =
        std::abs(normal.y) > 0.7f ? Vec3 {0.f, 0.f, 1.f} : Vec3 {0.f, 1.f, 0.f};
    auto across = normalize(cross(vertical, normal));
    return {{}, across, cross(normal, across), {}};
}

bool isStraight(const Vec3& direction)
{
    return std::max({std::abs(direction.x),
                     std::abs(direction.y),
                     std::abs(direction.z)})
           > 0.9999f;
}
} // namespace

float FaceTones::toneFor(const Vec3& normal) const
{
    auto wide = std::abs(normal.x);
    auto tall = std::abs(normal.y);
    auto deep = std::abs(normal.z);

    if (wide >= tall && wide >= deep)
        return (normal.x < 0.f ? left : right).value_or(all);

    if (tall >= deep)
        return (normal.y < 0.f ? down : up).value_or(all);

    return (normal.z < 0.f ? back : front).value_or(all);
}

Outline rectangle(const Vec2& corner, const Vec2& opposite)
{
    return {corner, {opposite.x, corner.y}, opposite, {corner.x, opposite.y}};
}

Outline archOpening(float left, float right, float foot, float crown)
{
    auto radius = (right - left) * 0.5f;
    auto height = std::min(radius, (crown - foot) * 0.9f);
    auto spring = crown - height;

    auto result = Outline {{left, foot}, {right, foot}};
    addArc(result, {left + radius, spring}, {radius, height}, 0.f, 180.f, 20);
    return result;
}

void addArc(Outline& outline,
            const Vec2& centre,
            const Vec2& radii,
            float fromDegrees,
            float toDegrees,
            int segments)
{
    for (auto segment = 0; segment <= segments; ++segment)
    {
        auto amount = (float) segment / (float) segments;
        auto angle = radians(fromDegrees + (toDegrees - fromDegrees) * amount);
        outline.add({centre.x + radii.x * std::cos(angle),
                     centre.y + radii.y * std::sin(angle)});
    }
}

Outline exchanged(const Outline& outline)
{
    auto result = Outline {};

    for (const auto& corner: outline)
        result.add({corner.y, corner.x});

    return result;
}

void CourtBuilder::beginElement(std::string_view name)
{
    element = name;
    ++objectId;
}

SurfaceStyle CourtBuilder::styled(float tone) const
{
    return {.tone = tone, .medium = Medium::PlainStone, .objectId = objectId};
}

void CourtBuilder::finishSolid(const MeshData& solid)
{
    auto firstIndex = layout.mesh.indices.size();
    auto firstVertex = layout.mesh.vertices.size();

    layout.mesh.append(solid);

    for (auto index = firstVertex; index < layout.mesh.vertices.size(); ++index)
    {
        auto& vertex = layout.mesh.vertices[index];
        vertex.position = vertex.position * courtUnit;
        vertex.surface = vertex.surface * courtUnit;
    }

    layout.solids.add({element, objectId, firstIndex, solid.indices.size()});
}

void CourtBuilder::addBox(const Vec3& corner,
                          const Vec3& opposite,
                          const FaceTones& tones)
{
    addExtrusion(CourtAxis::Z,
                 corner.z,
                 opposite.z,
                 rectangle(corner.xy(), opposite.xy()),
                 tones);
}

void CourtBuilder::addExtrusion(CourtAxis axis,
                                float from,
                                float to,
                                const Outline& outline,
                                const FaceTones& tones,
                                const Vector<Outline>& holes)
{
    auto solid = MeshData {};
    auto axes = Axes::of(axis);
    auto along = axes.along();
    auto isExchanged = axis != CourtAxis::Z;

    auto prepared = [&](const Outline& loop, bool counterClockwise)
    { return wound(isExchanged ? exchanged(loop) : loop, counterClockwise); };

    auto innerLoops = Vector<Outline> {};

    for (const auto& hole: holes)
        innerLoops.add(prepared(hole, false));

    auto region = Region {prepared(outline, true), innerLoops};
    auto triangles = triangulated(region);

    auto near = std::min(from, to);
    auto far = std::max(from, to);

    for (auto isFar: {false, true})
    {
        auto normal = isFar ? along : -along;
        auto plane = masonryPlane(normal);
        auto style = styled(tones.toneFor(normal));
        auto first = (std::uint32_t) solid.vertices.size();

        for (const auto& corner: region.points)
        {
            auto position = axes.point(corner, isFar ? far : near);
            solid.addVertex({position,
                             normal,
                             plane.u,
                             {dot(position, plane.u), dot(position, plane.v)},
                             style.tone,
                             (std::uint32_t) style.medium,
                             style.objectId});
        }

        for (auto index = 0; index + 2 < triangles.size(); index += 3)
        {
            auto a = first + (std::uint32_t) triangles[index];
            auto b = first + (std::uint32_t) triangles[index + 1];
            auto c = first + (std::uint32_t) triangles[index + 2];
            solid.addTriangle(a, isFar ? b : c, isFar ? c : b);
        }
    }

    for (const auto& loop: region.loops)
    {
        auto count = loop.size();
        auto travelled = 0.f;

        auto edgeAt = [&](int index)
        { return loop[(index + 1) % count] - loop[(index + count) % count]; };

        auto outwardAt = [&](int index)
        {
            auto edge = normalize(edgeAt(index));
            return axes.first * edge.y - axes.second * edge.x;
        };

        // Short edges that turn gently are a curve and share a normal.
        auto cornerNormal = [&](int edge, int neighbour)
        {
            auto own = outwardAt(edge);
            auto other = outwardAt(neighbour + count);
            auto isCurve = length(edgeAt(edge)) < 1.9f
                           && length(edgeAt(neighbour + count)) < 1.9f
                           && dot(own, other) > 0.86f;
            return isCurve ? normalize(own + other) : own;
        };

        for (auto index = 0; index < count; ++index)
        {
            const auto& start = loop[index];
            const auto& end = loop[(index + 1) % count];
            auto edge = edgeAt(index);
            auto outward = outwardAt(index);
            auto direction = cross(along, outward);

            auto plane = isStraight(outward)
                             ? masonryPlane(outward)
                             : SurfacePlane {axes.point(start, 0.f),
                                             direction,
                                             along,
                                             {travelled, 0.f}};

            auto first = addPolygon(solid,
                                    {axes.point(start, near),
                                     axes.point(end, near),
                                     axes.point(end, far),
                                     axes.point(start, far)},
                                    plane,
                                    styled(tones.toneFor(outward)));

            auto atStart = cornerNormal(index, index - 1);
            auto atEnd = cornerNormal(index, index + 1);
            solid.vertices[first].normal = atStart;
            solid.vertices[first + 1].normal = atEnd;
            solid.vertices[first + 2].normal = atEnd;
            solid.vertices[first + 3].normal = atStart;

            travelled += length(edge);
        }
    }

    finishSolid(solid);
}

void CourtBuilder::addLoft(const Vector<LoftRing>& rings, const Vec3& facing)
{
    auto solid = MeshData {};
    auto sides = rings.front().size();
    auto bands = rings.size() - 1;
    auto plane = masonryPlane(facing);

    // Zero past either end of the loft.
    auto faceNormal = [&](int band, int side)
    {
        if (band < 0 || band >= bands)
            return Vec3 {};

        auto from = (side + sides) % sides;
        auto to = (from + 1) % sides;
        const auto& lower = rings[band];
        const auto& upper = rings[band + 1];
        return normalize(
            cross(lower[to].position - upper[from].position,
                  upper[to].position - lower[from].position));
    };

    // Faces that turn gently share a normal where they meet.
    auto cornerNormal = [&](int band, int side, int alongBands, int aroundRing)
    {
        auto own = faceNormal(band, side);
        auto sum = own;

        for (const auto& other: {faceNormal(band + alongBands, side),
                                 faceNormal(band, side + aroundRing),
                                 faceNormal(band + alongBands, side + aroundRing)})
            if (dot(own, other) > 0.8f)
                sum += other;

        return normalize(sum);
    };

    for (auto band = 0; band < bands; ++band)
    {
        const auto& lower = rings[band];
        const auto& upper = rings[band + 1];

        for (auto side = 0; side < sides; ++side)
        {
            auto next = (side + 1) % sides;
            auto first = addPolygon(solid,
                                    {lower[side].position,
                                     lower[next].position,
                                     upper[next].position,
                                     upper[side].position},
                                    plane,
                                    styled(lower[side].tone));

            solid.vertices[first].normal = cornerNormal(band, side, -1, -1);
            solid.vertices[first + 1].normal = cornerNormal(band, side, -1, 1);
            solid.vertices[first + 2].normal = cornerNormal(band, side, 1, 1);
            solid.vertices[first + 3].normal = cornerNormal(band, side, 1, -1);
            solid.vertices[first + 1].tone = lower[next].tone;
            solid.vertices[first + 2].tone = upper[next].tone;
            solid.vertices[first + 3].tone = upper[side].tone;
        }
    }

    for (auto isFar: {false, true})
    {
        const auto& ring = isFar ? rings.back() : rings.front();
        auto middle = Vec3 {};

        for (const auto& corner: ring)
            middle += corner.position / (float) sides;

        for (auto side = 0; side < sides; ++side)
        {
            const auto& from = ring[side].position;
            const auto& to = ring[(side + 1) % sides].position;
            auto normal = cross(from - middle, to - middle);

            if (!isFar)
                normal = -normal;

            auto across = anyPerpendicular(normalize(normal));
            addPolygon(solid,
                       isFar ? Vector<Vec3> {middle, from, to}
                             : Vector<Vec3> {middle, to, from},
                       {{}, across, cross(normalize(normal), across), {}},
                       styled(ring[side].tone));
        }
    }

    finishSolid(solid);
}

void CourtBuilder::addTube(const Vector<Vec3>& points,
                           float radius,
                           float tone,
                           int sides)
{
    auto solid = MeshData {};
    MissingFigure::addTube(solid, points, radius, sides, styled(tone));
    finishSolid(solid);
}

void CourtBuilder::addTurned(const Vec3& base,
                             const Vec3& up,
                             const Vector<Vec2>& profile,
                             float tone,
                             int sides)
{
    auto solid = MeshData {};
    auto right = anyPerpendicular(up);
    auto forward = cross(up, right);
    auto style = styled(tone);

    auto outwardAt = [&](int side)
    {
        auto angle = twoPi * (float) (side % sides) / (float) sides;
        return right * std::cos(angle) + forward * std::sin(angle);
    };

    auto travelled = 0.f;

    for (auto ring = 0; ring + 1 < profile.size(); ++ring)
    {
        const auto& lower = profile[ring];
        const auto& upper = profile[ring + 1];
        auto slope = normalize(upper - lower);
        auto length = distance(lower, upper);

        for (auto side = 0; side < sides; ++side)
        {
            auto from = outwardAt(side);
            auto to = outwardAt(side + 1);
            auto at = [&](const Vec2& corner, const Vec3& outward)
            { return base + outward * corner.x + up * corner.y; };

            auto middle = normalize(from + to);
            auto grain = cross(up, middle);
            auto rising = middle * slope.x + up * slope.y;

            addPolygon(
                solid,
                {at(lower, from), at(lower, to), at(upper, to), at(upper, from)},
                {base + up * lower.y, grain, rising, {(float) side, travelled}},
                style);
        }

        travelled += length;
    }

    finishSolid(solid);
}

void CourtBuilder::addBallPost(
    const Vec3& base, const Vec3& up, float length, float radius, float tone)
{
    auto ball = radius * 1.9f;
    auto neck = length - ball;

    auto profile = Vector<Vec2> {{0.f, 0.f},
                                 {radius * 1.5f, 0.f},
                                 {radius * 1.5f, radius},
                                 {radius, radius * 1.6f},
                                 {radius, neck - ball * 0.9f}};

    for (auto step = 1; step < 8; ++step)
    {
        auto angle = pi * (float) step / 8.f;
        profile.add({ball * std::sin(angle), neck - ball * std::cos(angle)});
    }

    profile.add({0.f, length});
    addTurned(base, up, profile, tone);
}

void CourtBuilder::addBalustrade(const Vector<Vec3>& rail,
                                 const Vector<Vec3>& foot,
                                 float spacing,
                                 float tone,
                                 float railRadius)
{
    addTube(rail, railRadius, tone);

    for (auto part = 0; part + 1 < rail.size(); ++part)
    {
        auto count = std::max(
            1, (int) (distance(rail[part], rail[part + 1]) / spacing + 0.5f));

        // The last part closes the row; the others leave their end to the next.
        auto last = part + 2 == rail.size() ? count : count - 1;

        for (auto step = 0; step <= last; ++step)
        {
            auto amount = (float) step / (float) count;
            addTube({lerp(foot[part], foot[part + 1], amount),
                     lerp(rail[part], rail[part + 1], amount)},
                    0.06f,
                    tone,
                    6);
        }
    }
}
} // namespace MissingFigure
