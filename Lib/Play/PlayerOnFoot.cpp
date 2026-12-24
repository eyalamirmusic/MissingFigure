#include "PlayerOnFoot.h"

#include <cmath>

namespace MissingFigure
{
void Treading::start(const Frame& from, const Vec3& velocityThen)
{
    place = from;
    velocity = velocityThen;
}

void Treading::step(Figure& body, float seconds)
{
    constexpr auto slowingSeconds = 0.5f;

    velocity = velocity * std::exp(-seconds / slowingSeconds);
    place.position += velocity * seconds;
    body.advance(place, seconds);
}

void Treading::stand(Figure& body)
{
    velocity = {};
    body.placeAt(place);
}
} // namespace MissingFigure
