#include "DeskSolids.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto touching = 1.e-5f;

template <typename Point>
Point nearestOnSegment(const Point& from, const Point& to, const Point& point)
{
    auto along = to - from;
    auto amount = dot(point - from, along) / std::max(lengthSquared(along), 1.e-12f);
    return from + along * std::clamp(amount, 0.f, 1.f);
}
} // namespace

ConvexSolid ConvexSolid::prism(DeskObject object,
                               const Frame& frame,
                               const Plan& plan,
                               float bottom,
                               float top)
{
    auto solid = ConvexSolid {object};
    auto centre = centroid(plan);
    auto inside = frame.pointAlong(centre.x, (bottom + top) * 0.5f, centre.y);

    auto at = [&](int index, float height)
    {
        const auto& point = plan[index % plan.size()];
        return frame.pointAlong(point.x, height, point.y);
    };

    auto floor = Vector<Vec3> {};
    auto roof = Vector<Vec3> {};

    for (auto index = 0; index < plan.size(); ++index)
    {
        floor.add(at(index, bottom));
        roof.add(at(index, top));
        solid.addFace({at(index, bottom),
                       at(index + 1, bottom),
                       at(index + 1, top),
                       at(index, top)},
                      inside);
    }

    solid.addFace(floor, inside);
    solid.addFace(roof, inside);
    return solid;
}

ConvexSolid ConvexSolid::boxAround(const MeshData& mesh, DeskObject object)
{
    auto id = (std::uint32_t) object;
    auto largest = 0.f;
    auto axes = Frame {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto corner = [&](int offset) -> const MeshVertex&
        { return mesh.vertices[(int) mesh.indices[index + offset]]; };

        if (corner(0).objectId != id)
            continue;

        for (auto turn = 0; turn < 3; ++turn)
        {
            const auto& at = corner(turn).position;
            auto one = corner((turn + 1) % 3).position - at;
            auto other = corner((turn + 2) % 3).position - at;
            auto across = cross(one, other);
            auto area = length(across);
            auto isSquare = std::abs(dot(one, other)) < 0.02f * area;

            if (isSquare && area > largest)
            {
                largest = area;
                axes = Frame::fromUpAndForward({}, normalize(across), one);
            }
        }
    }

    auto low = Vec3 {1.e6f, 1.e6f, 1.e6f};
    auto high = -low;

    for (const auto& vertex: mesh.vertices)
        if (vertex.objectId == id)
        {
            auto local = Vec3 {dot(vertex.position, axes.right()),
                               dot(vertex.position, axes.up),
                               dot(vertex.position, axes.forward)};
            low = min(low, local);
            high = max(high, local);
        }

    return prism(object,
                 axes,
                 {{low.x, low.z}, {high.x, low.z}, {high.x, high.z}, {low.x, high.z}},
                 low.y,
                 high.y);
}

void ConvexSolid::addFace(const Vector<Vec3>& outline, const Vec3& inside)
{
    auto normal = Vec3 {};

    for (auto index = 1; index + 1 < outline.size(); ++index)
        normal +=
            cross(outline[index] - outline[0], outline[index + 1] - outline[0]);

    normal = normalize(normal);
    auto isTurned = dot(outline[0] - inside, normal) < 0.f;

    if (isTurned)
        normal = -normal;

    faces.add({normal, dot(outline[0], normal), corners.size(), outline.size()});

    for (auto index = 0; index < outline.size(); ++index)
        corners.add(outline[isTurned ? outline.size() - 1 - index : index]);

    middle = {};

    for (const auto& corner: corners)
        middle += corner / (float) corners.size();

    radius = 0.f;

    for (const auto& corner: corners)
        radius = std::max(radius, length(corner - middle));
}

Vector<Vec3> ConvexSolid::faceCorners(int face) const
{
    auto result = Vector<Vec3> {};

    for (auto index = 0; index < faces[face].count; ++index)
        result.add(corners[faces[face].first + index]);

    return result;
}

Vec3 ConvexSolid::nearestOn(const Face& face, const Vec3& point, float height) const
{
    auto onPlane = point - face.normal * height;
    auto nearest = onPlane;
    auto nearestSquare = 1.e12f;
    auto isInside = true;

    for (auto index = 0; index < face.count; ++index)
    {
        const auto& from = corners[face.first + index];
        const auto& to = corners[face.first + (index + 1) % face.count];

        if (dot(cross(to - from, onPlane - from), face.normal) >= 0.f)
            continue;

        isInside = false;
        auto onEdge = nearestOnSegment(from, to, onPlane);
        auto square = lengthSquared(onEdge - onPlane);

        if (square < nearestSquare)
        {
            nearestSquare = square;
            nearest = onEdge;
        }
    }

    return isInside ? onPlane : nearest;
}

DeskReach ConvexSolid::reach(const Vec3& point) const
{
    auto fromMiddle = point - middle;
    auto beyond = length(fromMiddle) - radius;

    if (beyond > deskReachLimit)
        return {beyond, normalize(fromMiddle), object};

    auto highest = DeskReach {-1.e6f, {}, object};

    for (const auto& face: faces)
    {
        auto height = dot(point, face.normal) - face.offset;

        if (height > highest.distance)
            highest = {height, face.normal, object};
    }

    if (highest.distance <= touching)
        return highest;

    auto nearest = Vec3 {};
    auto nearestSquare = 1.e12f;

    for (const auto& face: faces)
    {
        auto height = dot(point, face.normal) - face.offset;

        if (height <= 0.f || height * height > nearestSquare)
            continue;

        auto candidate = nearestOn(face, point, height);
        auto square = lengthSquared(candidate - point);

        if (square < nearestSquare)
        {
            nearestSquare = square;
            nearest = candidate;
        }
    }

    auto distance = std::sqrt(nearestSquare);
    return {distance, (point - nearest) / distance, object};
}

TurnedSolid::TurnedSolid(DeskObject objectToUse,
                         const Vec3& footToUse,
                         const Plan& sectionToUse)
    : object(objectToUse)
    , foot(footToUse)
    , section(sectionToUse)
    , smallest(sectionToUse[0])
    , largest(sectionToUse[0])
{
    for (const auto& point: section)
    {
        smallest = min(smallest, point);
        largest = max(largest, point);
    }
}

DeskReach TurnedSolid::reach(const Vec3& point) const
{
    auto local = point - foot;
    auto across = Vec2 {local.x, local.z};
    auto spread = length(across);
    auto outward = spread > touching ? across / spread : Vec2 {1.f, 0.f};
    auto place = Vec2 {spread, local.y};

    auto toSpace = [&](const Vec2& value)
    { return Vec3 {outward.x * value.x, value.y, outward.y * value.x}; };

    auto clear = place - min(max(place, smallest), largest);
    auto beyond = length(clear);

    if (beyond > deskReachLimit)
        return {beyond, toSpace(clear / beyond), object};

    auto nearest = Vec2 {};
    auto nearestSquare = 1.e12f;
    auto isInside = false;

    for (auto index = 0; index < section.size(); ++index)
    {
        const auto& from = section[index];
        const auto& to = section[(index + 1) % section.size()];

        // The axis is inside, not a wall.
        if (from.x > 0.f || to.x > 0.f)
        {
            auto candidate = nearestOnSegment(from, to, place);
            auto square = lengthSquared(candidate - place);

            if (square < nearestSquare)
            {
                nearestSquare = square;
                nearest = candidate;
            }
        }

        if ((from.y > place.y) != (to.y > place.y)
            && place.x < from.x
                             + (to.x - from.x) * (place.y - from.y)
                                   / (to.y - from.y))
            isInside = !isInside;
    }

    auto distance = std::sqrt(nearestSquare);

    if (distance < touching)
        return {0.f, toSpace({0.f, 1.f}), object};

    auto away = (place - nearest) / distance;
    return isInside ? DeskReach {-distance, toSpace(-away), object}
                    : DeskReach {distance, toSpace(away), object};
}
} // namespace MissingFigure
