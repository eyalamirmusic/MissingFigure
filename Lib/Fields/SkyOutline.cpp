#include "SkyOutline.h"

#include <algorithm>
#include <optional>

namespace MissingFigure
{
namespace
{
constexpr auto samePlace = 0.05f;

float crossed(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

// How far along the first line the second crosses it.
std::optional<float>
    crossing(const Vec2& from, const Vec2& to, const Vec2& start, const Vec2& end)
{
    auto along = to - from;
    auto other = end - start;
    auto between = crossed(along, other);

    if (between == 0.f)
        return {};

    auto share = crossed(start - from, other) / between;
    auto onOther = crossed(start - from, along) / between;

    if (share < 0.f || share > 1.f || onOther < 0.f || onOther > 1.f)
        return {};

    return share;
}

struct Meeting
{
    // Of the path's line that is met.
    int line = 0;
    float share = 2.f;
};

// The first of the path's lines before `end` that is met on the way.
std::optional<Meeting> firstMeeting(const Vec2& from,
                                    const Vec2& to,
                                    const Vector<Vec2>& path,
                                    int end)
{
    auto first = Meeting {};

    for (auto line = 0; line < end; ++line)
        if (auto share = crossing(from, to, path[line], path[line + 1]);
            share && *share < first.share)
            first = {line, *share};

    return first.share <= 1.f ? std::optional {first} : std::nullopt;
}
} // namespace

void SkyPath::add(const Vec2& place)
{
    if (places.empty())
    {
        places.add(place);
        return;
    }

    // The line just before starts where this one does.
    while (auto meeting = firstMeeting(
               places.back(), place, places, places.size() - 2))
    {
        auto met = places.back() + (place - places.back()) * meeting->share;
        places.resize(meeting->line + 1);

        if (length(met - places.back()) > samePlace)
            places.add(met);
    }

    if (length(place - places.back()) > samePlace)
        places.add(place);
}

GroundOutline skyBetween(const SkyPath& out, const SkyPath& back)
{
    if (out.points().size() < 2 || back.points().size() < 2)
        return {};

    const auto& first = out.points();
    auto returning = back;
    returning.add(first[0]);
    const auto& second = returning.points();
    auto outline = GroundOutline {};

    for (auto line = 0; line + 1 < second.size() && outline.empty(); ++line)
    {
        // The first line back starts where the last one out ends.
        auto end = first.size() - (line == 0 ? 2 : 1);
        auto meeting = firstMeeting(second[line], second[line + 1], first, end);

        if (!meeting)
            continue;

        outline.add(second[line]
                    + (second[line + 1] - second[line]) * meeting->share);

        for (auto index = meeting->line + 1; index < first.size(); ++index)
            outline.add(first[index]);

        for (auto index = 1; index <= line; ++index)
            outline.add(second[index]);
    }

    // To the very start, give or take a rounding.
    if (outline.empty())
    {
        outline = first;

        for (auto index = 1; index + 1 < second.size(); ++index)
            outline.add(second[index]);
    }

    // Where they meet may be a corner of either.
    auto result = GroundOutline {};

    for (const auto& place: outline)
        if (result.empty()
            || (length(place - result.back()) > samePlace
                && length(place - result[0]) > samePlace))
            result.add(place);

    if (result.size() < 3)
        return {};

    if (outlineArea(result) > 0.f)
        std::reverse(result.begin(), result.end());

    return result;
}
} // namespace MissingFigure
