#include "PlanShapes.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
bool isInTriangle(const Vec2& point, const Vec2& a, const Vec2& b, const Vec2& c)
{
    return cross2(b - a, point - a) >= 0.f && cross2(c - b, point - b) >= 0.f
           && cross2(a - c, point - c) >= 0.f;
}

// Which side of the line a-b the region lies on is the caller's business.
Plan clipToLine(const Plan& plan, const Vec2& a, const Vec2& b, float inside)
{
    auto result = Plan {};
    auto along = normalize(b - a);
    auto depthOf = [&](const Vec2& point)
    { return cross2(along, point - a) * inside; };

    for (auto index = 0; index < plan.size(); ++index)
    {
        const auto& from = plan[index];
        const auto& to = plan[(index + 1) % plan.size()];
        auto fromDepth = depthOf(from);
        auto toDepth = depthOf(to);

        if (fromDepth >= 0.f)
            result.add(from);

        if (fromDepth >= 0.f && toDepth < 0.f)
            result.add(from + (to - from) * (fromDepth / (fromDepth - toDepth)));
        else if (fromDepth < 0.f && toDepth >= 0.f)
            result.add(to + (from - to) * (toDepth / (toDepth - fromDepth)));
    }

    return result;
}
} // namespace

float cross2(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

float signedArea(const Plan& plan)
{
    auto sum = 0.f;

    for (auto index = 0; index < plan.size(); ++index)
        sum += cross2(plan[index], plan[(index + 1) % plan.size()]);

    return sum * 0.5f;
}

Vec2 centroid(const Plan& plan)
{
    auto sum = Vec2 {};

    for (const auto& point: plan)
        sum = sum + point;

    return sum / (float) std::max(plan.size(), 1);
}

bool contains(const Plan& plan, const Vec2& point)
{
    auto isInside = false;

    for (auto index = 0; index < plan.size(); ++index)
    {
        const auto& a = plan[index];
        const auto& b = plan[(index + 1) % plan.size()];

        if ((a.y > point.y) != (b.y > point.y)
            && point.x < a.x + (b.x - a.x) * (point.y - a.y) / (b.y - a.y))
            isInside = !isInside;
    }

    return isInside;
}

Plan insetPlan(const Plan& plan, float distance)
{
    auto result = Plan {};
    auto inward = signedArea(plan) > 0.f ? 1.f : -1.f;
    auto count = plan.size();

    for (auto index = 0; index < count; ++index)
    {
        auto before =
            normalize(plan[index] - plan[(index + count - 1) % count]) * inward;
        auto after = normalize(plan[(index + 1) % count] - plan[index]) * inward;
        auto beforeNormal = Vec2 {-before.y, before.x};
        auto afterNormal = Vec2 {-after.y, after.x};
        auto sum = beforeNormal + afterNormal;
        auto reach = std::max(dot(sum, sum) * 0.5f, 0.6f);

        result.add(plan[index] + sum * (distance / reach));
    }

    return result;
}

Plan rectanglePlan(const Vec2& smallest, const Vec2& largest)
{
    return {smallest,
            {largest.x, smallest.y},
            largest,
            {smallest.x, largest.y}};
}

Plan roundedPlan(const Plan& plan, float radius, int steps)
{
    auto result = Plan {};
    auto count = plan.size();

    for (auto index = 0; index < count; ++index)
    {
        const auto& corner = plan[index];
        auto from = corner
                    + normalize(plan[(index + count - 1) % count] - corner) * radius;
        auto to = corner + normalize(plan[(index + 1) % count] - corner) * radius;

        for (auto step = 0; step <= steps; ++step)
        {
            auto amount = (float) step / (float) steps;
            auto first = from + (corner - from) * amount;
            auto second = corner + (to - corner) * amount;
            result.add(first + (second - first) * amount);
        }
    }

    return result;
}

Vector<int> triangulate(const Plan& plan)
{
    auto result = Vector<int> {};
    auto remaining = Vector<int> {};
    auto turn = signedArea(plan) > 0.f ? 1.f : -1.f;

    for (auto index = 0; index < plan.size(); ++index)
        remaining.add(index);

    while (remaining.size() > 3)
    {
        auto count = remaining.size();
        auto bestEar = -1;
        auto bestQuality = 0.f;

        for (auto ear = 0; ear < count; ++ear)
        {
            auto before = remaining[(ear + count - 1) % count];
            auto after = remaining[(ear + 1) % count];
            auto a = plan[before];
            auto b = plan[remaining[ear]];
            auto c = plan[after];
            auto area = cross2(b - a, c - a) * turn;

            if (area <= 0.f)
                continue;

            if (turn < 0.f)
                std::swap(a, c);

            auto isClear = true;

            for (auto other: remaining)
                if (other != before && other != after && other != remaining[ear]
                    && isInTriangle(plan[other], a, b, c))
                    isClear = false;

            auto longest = std::max(
                {dot(b - a, b - a), dot(c - b, c - b), dot(a - c, a - c)});

            if (isClear && area / longest > bestQuality)
            {
                bestQuality = area / longest;
                bestEar = ear;
            }
        }

        // Only flat or crossing outlines leave no ear; cut one off regardless.
        auto ear = bestEar < 0 ? 0 : bestEar;
        result.add({remaining[(ear + count - 1) % count],
                    remaining[ear],
                    remaining[(ear + 1) % count]});
        remaining.erase(remaining.begin() + ear);
    }

    result.add({remaining[0], remaining[1], remaining[2]});
    return result;
}

Plan clipToConvex(const Plan& plan, const Plan& region)
{
    auto result = plan;
    auto inside = signedArea(region) > 0.f ? 1.f : -1.f;

    for (auto index = 0; index < region.size() && !result.empty(); ++index)
        result = clipToLine(
            result, region[index], region[(index + 1) % region.size()], inside);

    return result;
}
} // namespace MissingFigure
