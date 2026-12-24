#pragma once

#include "PlayablePlace.h"

namespace MissingFigure
{
// Input that walks the player from stop to stop, each on the patch of the one before
// or on one joined to it. For captures and tests.
class GuidedWalk
{
public:
    explicit GuidedWalk(const Vector<RouteStop>& stopsToReach);

    // The stick to hold for the next step.
    Vec2 move(const PlayablePlace& place);

    bool isDone() const { return next >= stops.size(); }

private:
    Vector<RouteStop> stops;
    int next = 0;
};

// Steers itself while no key is held.
class GuidedPlace final : public PlayablePlace
{
public:
    GuidedPlace(PlayableSetup setupToUse, const Vector<RouteStop>& stops);

    void step(const PlayerInput& input, float seconds) override;

private:
    GuidedWalk walk;
};
} // namespace MissingFigure
