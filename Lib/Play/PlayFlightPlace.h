#pragma once

#include "GuidedWalk.h"

namespace MissingFigure
{
// Two fields with a river between them, each with a stair up to a jetty over the water.
// Off the end of either jetty the player flies, and may land anywhere.
PlayableSetup playFlightSetup();

// Input that walks to the nearest jetty, flies a curve from it, lands, and does it all
// again from there.
class GuidedFlight
{
public:
    // What to hold for the next step.
    PlayerInput input(const PlayablePlace& place, float seconds);

private:
    void planWalk(const PlayablePlace& place);

    std::optional<GuidedWalk> walk;
    std::string side;
    float aloft = 0.f;
};

// Steers itself while no key is held.
class GuidedFlightPlace final : public PlayablePlace
{
public:
    GuidedFlightPlace();

    void step(const PlayerInput& input, float seconds) override;

private:
    GuidedFlight guide;
};
} // namespace MissingFigure
