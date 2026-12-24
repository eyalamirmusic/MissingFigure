#pragma once

#include <Core/Maths.h>

#include <algorithm>

namespace MissingFigure
{
inline float clamp01(float value)
{
    return std::clamp(value, 0.f, 1.f);
}

inline float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

// 0 to 1 with no slope at either end.
inline float ease(float value)
{
    auto x = clamp01(value);
    return x * x * (3.f - 2.f * x);
}

// How far `value` has come from `from` to `to`, eased.
inline float easeBetween(float from, float to, float value)
{
    return ease((value - from) / (to - from));
}

inline Quat turnX(float radians)
{
    return Quat::fromAxisAngle({1.f, 0.f, 0.f}, radians);
}

inline Quat turnY(float radians)
{
    return Quat::fromAxisAngle({0.f, 1.f, 0.f}, radians);
}

inline Quat turnZ(float radians)
{
    return Quat::fromAxisAngle({0.f, 0.f, 1.f}, radians);
}

// `direction` without its part along the unit vector `normal`.
inline Vec3 across(const Vec3& direction, const Vec3& normal)
{
    return direction - normal * dot(direction, normal);
}
} // namespace MissingFigure
