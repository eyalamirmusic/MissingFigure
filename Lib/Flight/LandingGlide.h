#pragma once

#include <Core/Maths.h>

namespace MissingFigure
{
// The way down to one spot, from a flyer's motion to standing still. It starts with
// that motion's place, velocity and turning, and is known in full beforehand.
class LandingGlide
{
public:
    struct Motion
    {
        Vec3 position;

        // Positive turns left; yaw 0 faces -z.
        float yaw = 0.f;
        float turnRate = 0.f;
        float speed = 0.f;
        float climbRate = 0.f;
    };

    LandingGlide() = default;

    // A spot that is not ahead gives a duration that is not positive.
    LandingGlide(const Motion& startToUse, const Vec3& spotToUse);

    float duration() const { return seconds; }
    const Vec3& spot() const { return end; }

    // Exactly at the spot, unmoving, from duration() on.
    Motion at(float time) const;

private:
    Motion start;
    Vec3 end;
    float seconds = 0.f;
    float left = 0.f;
};

// Level unit directions of a yaw.
Vec3 forwardOf(float yaw);
Vec3 leftOf(float yaw);
} // namespace MissingFigure
