#include "BirdShape.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure::BirdShape
{
namespace
{
constexpr Vec2 halfWidths[] = {{0.f, 0.f},
                               {0.012f, 0.0062f},
                               {0.03f, 0.009f},
                               {0.052f, 0.0125f},
                               {0.066f, 0.0175f},
                               {0.09f, 0.0215f},
                               {0.115f, 0.0205f},
                               {0.145f, 0.0165f},
                               {0.2f, 0.0155f},
                               {0.27f, 0.0195f},
                               {0.34f, 0.033f},
                               {0.42f, 0.056f},
                               {0.5f, 0.07f},
                               {0.58f, 0.072f},
                               {0.67f, 0.063f},
                               {0.75f, 0.0505f},
                               {0.82f, 0.0455f},
                               {0.87f, 0.0465f},
                               {0.93f, 0.0505f},
                               {1.f, 0.052f}};

constexpr Vec2 backHeights[] = {{0.f, 0.f},
                                {0.012f, 0.004f},
                                {0.03f, 0.007f},
                                {0.052f, 0.0125f},
                                {0.066f, 0.02f},
                                {0.09f, 0.0245f},
                                {0.115f, 0.0225f},
                                {0.145f, 0.0175f},
                                {0.2f, 0.0155f},
                                {0.27f, 0.018f},
                                {0.34f, 0.028f},
                                {0.42f, 0.045f},
                                {0.5f, 0.056f},
                                {0.58f, 0.057f},
                                {0.67f, 0.049f},
                                {0.75f, 0.035f},
                                {0.82f, 0.021f},
                                {0.88f, 0.01f},
                                {0.94f, 0.005f},
                                {1.f, 0.0022f}};

constexpr Vec2 bellyDepths[] = {{0.f, 0.f},
                                {0.012f, 0.004f},
                                {0.03f, 0.0065f},
                                {0.052f, 0.0105f},
                                {0.066f, 0.015f},
                                {0.09f, 0.0185f},
                                {0.115f, 0.018f},
                                {0.145f, 0.0155f},
                                {0.2f, 0.016f},
                                {0.27f, 0.022f},
                                {0.34f, 0.037f},
                                {0.42f, 0.06f},
                                {0.5f, 0.073f},
                                {0.58f, 0.073f},
                                {0.67f, 0.062f},
                                {0.75f, 0.044f},
                                {0.82f, 0.026f},
                                {0.88f, 0.012f},
                                {0.94f, 0.005f},
                                {1.f, 0.0022f}};

// The neck reaches out just above the line of the back.
constexpr Vec2 heights[] = {{0.f, 0.022f},
                            {0.055f, 0.03f},
                            {0.1f, 0.034f},
                            {0.17f, 0.028f},
                            {0.27f, 0.016f},
                            {0.38f, 0.004f},
                            {0.5f, 0.f},
                            {0.7f, 0.004f},
                            {0.85f, 0.015f},
                            {1.f, 0.016f}};

constexpr Vec2 leadingOut[] = {{0.f, 0.1f},
                               {0.2f, 0.19f},
                               {0.4f, 0.32f},
                               {0.55f, 0.435f},
                               {0.7f, 0.58f},
                               {0.85f, 0.735f},
                               {1.f, 0.89f}};
constexpr Vec2 leadingAlong[] = {{0.f, 0.425f},
                                 {0.2f, 0.395f},
                                 {0.4f, 0.372f},
                                 {0.55f, 0.385f},
                                 {0.7f, 0.432f},
                                 {0.85f, 0.525f},
                                 {1.f, 0.665f}};
constexpr Vec2 trailingOut[] = {{0.f, 0.1f},
                                {0.2f, 0.19f},
                                {0.4f, 0.32f},
                                {0.55f, 0.45f},
                                {0.7f, 0.615f},
                                {0.85f, 0.795f},
                                {1.f, 0.965f}};
constexpr Vec2 trailingAlong[] = {{0.f, 0.68f},
                                  {0.2f, 0.669f},
                                  {0.4f, 0.645f},
                                  {0.55f, 0.638f},
                                  {0.7f, 0.66f},
                                  {0.85f, 0.7f},
                                  {1.f, 0.765f}};

constexpr Vec2 thicknesses[] = {{0.f, 0.023f},
                                {0.12f, 0.0175f},
                                {0.3f, 0.012f},
                                {0.5f, 0.0075f},
                                {0.7f, 0.004f},
                                {1.f, 0.0016f}};

constexpr Vec2 arches[] = {
    {0.f, 0.014f}, {0.3f, 0.02f}, {0.6f, 0.013f}, {1.f, 0.004f}};

// A smooth curve through keys whose x rises.
template <int count>
float curveAt(const Vec2 (&keys)[count], float x)
{
    auto key = 0;

    while (key + 2 < count && keys[key + 1].x <= x)
        ++key;

    auto slopeAt = [&](int index)
    {
        const auto& before = keys[std::max(index - 1, 0)];
        const auto& after = keys[std::min(index + 1, count - 1)];
        return (after.y - before.y) / (after.x - before.x);
    };

    const auto& from = keys[key];
    const auto& to = keys[key + 1];
    auto width = to.x - from.x;
    auto t = std::clamp((x - from.x) / width, 0.f, 1.f);
    auto t2 = t * t;
    auto t3 = t2 * t;
    return from.y * (2.f * t3 - 3.f * t2 + 1.f)
           + slopeAt(key) * width * (t3 - 2.f * t2 + t) + to.y * (3.f * t2 - 2.f * t3)
           + slopeAt(key + 1) * width * (t3 - t2);
}
} // namespace

float smooth(float from, float to, float value)
{
    auto x = std::clamp((value - from) / (to - from), 0.f, 1.f);
    return x * x * (3.f - 2.f * x);
}

Vec3 bodyPoint(float along, float around)
{
    // The wings grow from high on the sides.
    auto raise =
        0.3f * smooth(0.33f, 0.43f, along) * (1.f - smooth(0.68f, 0.8f, along));

    // On the head the skin's columns stand further apart about the eye.
    auto parting =
        0.07f * smooth(0.068f, 0.08f, along) * (1.f - smooth(0.108f, 0.122f, along));
    auto angle =
        around + raise * std::cos(around) - parting * std::sin(6.f * around);

    auto across = std::cos(angle);
    auto up = std::sin(angle);
    auto reach = up > 0.f ? curveAt(backHeights, along) : curveAt(bellyDepths, along);

    // The tail ends in a shallow arc.
    auto rounding = -0.05f * smooth(0.86f, 1.f, along) * across * across;
    return {curveAt(halfWidths, along) * across,
            curveAt(heights, along) + reach * up,
            along - middle + rounding};
}

Vec3 leadingEdge(float outward)
{
    return {curveAt(leadingOut, outward),
            wingHeight,
            curveAt(leadingAlong, outward) - middle};
}

Vec3 trailingEdge(float outward)
{
    return {curveAt(trailingOut, outward),
            wingHeight,
            curveAt(trailingAlong, outward) - middle};
}

float wingThickness(float outward, float chord)
{
    // Round at the front, fine at the back, thickest at a third.
    auto u = chord;
    auto profile = 10.f
                   * (0.2969f * std::sqrt(u) - 0.126f * u - 0.3516f * u * u
                      + 0.2843f * u * u * u - 0.1036f * u * u * u * u);
    return 0.0006f + curveAt(thicknesses, outward) * profile;
}

float wingArch(float outward, float chord)
{
    return curveAt(arches, outward) * 4.f * chord * (1.f - chord);
}
} // namespace MissingFigure::BirdShape
