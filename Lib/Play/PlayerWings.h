#pragma once

#include <BirdForm/BirdModel.h>
#include <Flight/Flight.h>

#include <memory>
#include <optional>

namespace MissingFigure
{
// A line on level ground, walked over to fly. The edge of a floor will do, and so will
// one in the open.
struct TakeOffSpot
{
    // On the ground in the middle of the line, forward the way off.
    Frame frame;
    float width = 2.f;
};

// For a player who can become a bird, whose skin is made with the place.
struct PlayerWings
{
    // Its lowest height clears whatever stands there; a take-off rises to it by itself.
    Airspace airspace;
    FlightLimits limits;

    // None where there is no flying. Both these and the airspace go with the ground:
    // see GroundChange.
    Vector<TakeOffSpot> takeOffs;

    // One over a network just like the one these come with, that outlives the place.
    // Only spares making another, which takes long enough on wide ground to be seen
    // when that is exchanged. It goes with the ground too.
    std::shared_ptr<const Flight> madeAhead;

    // The objectId is the player look's.
    BirdLook look = BirdLook::dark();

    // What PlayablePlace::divideInk() gives the player the inks of.
    std::optional<BirdLook> counterpart;
};

// Where a flight is taken by something other than the player's hand: see
// PlayablePlace::guideFlight().
struct FlightGuide
{
    // Of the ground under the bird, as Flight's.
    Vec3 position;
    Vec3 velocity;

    // Positive leans right.
    float bank = 0.f;
    float effort = 0.f;
};
} // namespace MissingFigure
