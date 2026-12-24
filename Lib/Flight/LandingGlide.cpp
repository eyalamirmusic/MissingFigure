#include "LandingGlide.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
Vec3 forwardOf(float yaw)
{
    return {-std::sin(yaw), 0.f, -std::cos(yaw)};
}

Vec3 leftOf(float yaw)
{
    return {-std::cos(yaw), 0.f, std::sin(yaw)};
}

LandingGlide::LandingGlide(const Motion& startToUse, const Vec3& spotToUse)
    : start(startToUse)
    , end(spotToUse)
{
    auto offset = end - start.position;

    // Slowing evenly to nothing covers half of what the speed would have.
    seconds = 2.f * dot(offset, forwardOf(start.yaw)) / start.speed;
    left = dot(offset, leftOf(start.yaw));
}

LandingGlide::Motion LandingGlide::at(float time) const
{
    // Every velocity here is a polynomial times (1 - t)^2, so the direction of
    // travel stays defined to the very end.
    auto t = std::clamp(time / seconds, 0.f, 1.f);
    auto t2 = t * t;
    auto t3 = t2 * t;
    auto t4 = t3 * t;
    auto fading = (1.f - t) * (1.f - t);

    auto eased = 10.f * t3 - 15.f * t4 + 6.f * t4 * t;
    auto sideways = start.speed * start.turnRate;

    auto forwardMoved = start.speed * seconds * (t - t3 + 0.5f * t4);
    auto leftMoved =
        left * eased + 0.5f * sideways * seconds * seconds * t2 * fading * (1.f - t);
    auto risen =
        (end.y - start.position.y) * eased
        + start.climbRate * seconds * (t - 6.f * t3 + 8.f * t4 - 3.f * t4 * t);

    auto forwardSpeed = start.speed * (1.f + 2.f * t);
    auto leftSpeed =
        sideways * seconds * t * (1.f - 2.5f * t) + 30.f * left * t2 / seconds;
    auto forwardChange = 2.f * start.speed;
    auto leftChange =
        sideways * seconds * (1.f - 5.f * t) + 60.f * left * t / seconds;
    auto squared = forwardSpeed * forwardSpeed + leftSpeed * leftSpeed;

    auto motion = Motion {};
    motion.position = start.position + forwardOf(start.yaw) * forwardMoved
                      + leftOf(start.yaw) * leftMoved + Vec3 {0.f, risen, 0.f};
    motion.yaw = start.yaw + std::atan2(leftSpeed, forwardSpeed);
    motion.turnRate = (leftChange * forwardSpeed - leftSpeed * forwardChange)
                      / (squared * seconds);
    motion.speed = fading * std::sqrt(squared);
    motion.climbRate = (end.y - start.position.y) * 30.f * t2 * fading / seconds
                       + start.climbRate * fading * (1.f + 2.f * t - 15.f * t2);

    if (time >= seconds)
    {
        motion.position = end;
        motion.turnRate = 0.f;
    }

    return motion;
}
} // namespace MissingFigure
