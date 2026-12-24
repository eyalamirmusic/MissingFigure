#include "PassagePath.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Radians a metre, to the right. Most of the turn is made while the flight is still
// shallow, so that its far side never folds over itself.
float bendAt(float along)
{
    constexpr auto from = 0.04f;
    constexpr auto length = 0.68f;
    constexpr auto sharpest = 0.2f;

    auto amount = (along / passageLength - from) / length;

    if (amount <= 0.f || amount >= 1.f)
        return 0.f;

    return sharpest * 6.75f * amount * (1.f - amount) * (1.f - amount);
}

struct PathPoint
{
    Vec2 place;
    float heading = 0.f;
};

// On the plan, x right and y ahead.
Vec2 directionOf(float heading)
{
    return {std::sin(heading), std::cos(heading)};
}

class Path
{
public:
    Path()
    {
        auto point = PathPoint {};
        points.add(point);

        for (auto step = 0; step < stepCount; ++step)
        {
            auto turned = bendAt(((float) step + 0.5f) * stepLength) * stepLength;
            auto direction = directionOf(point.heading + turned * 0.5f);
            point.place = point.place + direction * stepLength;
            point.heading += turned;
            points.add(point);
        }
    }

    PathPoint at(float along) const
    {
        auto inside = std::clamp(along, 0.f, passageLength);
        auto step = std::min((int) (inside / stepLength), stepCount - 1);
        auto part = inside / stepLength - (float) step;

        const auto& from = points[step];
        const auto& to = points[step + 1];
        auto result = PathPoint {};
        result.place = mixed(from.place, to.place, part);
        result.heading = mixed(from.heading, to.heading, part);
        result.place =
            result.place + directionOf(result.heading) * (along - inside);
        return result;
    }

private:
    static constexpr auto stepCount = 2000;
    static constexpr auto stepLength = passageLength / (float) stepCount;
    Vector<PathPoint> points;
};
} // namespace

float mixed(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

Vec2 mixed(const Vec2& from, const Vec2& to, float amount)
{
    return from + (to - from) * amount;
}

float passageEase(float along, float from, float to)
{
    auto amount =
        std::clamp((along / passageLength - from) / (to - from), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

Frame passageSection(float along)
{
    static const auto path = Path {};

    auto point = path.at(along);
    auto ahead = directionOf(point.heading);
    return Frame::fromUpAndForward({point.place.x, 0.f, -point.place.y},
                                   {0.f, 1.f, 0.f},
                                   {ahead.x, 0.f, -ahead.y});
}

Vec3 passageGroundPoint(float along, float out)
{
    return passageSection(along).pointAlong(-out, 0.f, 0.f);
}

float passageWidth(float along)
{
    return mixed(2.4f, 3.6f, passageEase(along, 0.1f, 0.9f));
}

float passageScale(float along)
{
    return std::pow(passageDeskScale, passageEase(along, 0.f, 1.f));
}
} // namespace MissingFigure
