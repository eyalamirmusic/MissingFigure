#pragma once

#include "FieldsGround.h"

#include <Play/GuidedWalk.h>

#include <optional>

namespace MissingFigure
{
// Both rivers, their towns and the land between, back to behind where the print is
// seen from and as high as that. The way off is over the ridge, toward the day.
PlayerWings fieldsWings();

// Input that walks up to the ridge, flies by these places in the air and then lands,
// once for each flight, and stands still after the last. For captures and tests.
class FieldsPilot
{
public:
    explicit FieldsPilot(const Vector<Vector<Vec3>>& flightsToMake);

    PlayerInput input(const PlayablePlace& place);

    int landings() const { return landed; }
    bool isDone() const { return landed >= flights.size(); }

private:
    PlayerInput steer(const PlayablePlace& place);
    PlayerInput goToRidge(const PlayablePlace& place);

    Vector<Vector<Vec3>> flights;
    std::optional<GuidedWalk> walk;
    int landed = 0;
    int next = 0;
    bool wasInAir = false;
};

// Up by the day river to where the print is seen from, and down on the day side; then
// round behind the land, and down by the night river.
Vector<Vector<Vec3>> fieldsFlights();
} // namespace MissingFigure
