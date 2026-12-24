#pragma once

#include "LandingGlide.h"
#include "LandingGround.h"

#include <Core/Frame.h>

#include <optional>

namespace MissingFigure
{
// Each from -1 to 1.
struct FlightInput
{
    // Positive to the right.
    float steer = 0.f;
    float climb = 0.f;
};

// Metres, seconds and radians.
struct FlightLimits
{
    // Of the tightest circle at the greatest speed.
    float turningRadius() const;

    float cruiseSpeed = 9.f;
    float turnRate = 0.6f;
    float climbRate = 2.5f;
    float diveRate = 3.5f;

    // The fastest way down while landing.
    float landingRate = 3.f;
};

enum class FlightPhase
{
    Flying,

    // Landing was asked for. Looks for ground, or flies on while there is none.
    Seeking,

    // Gliding down to landingSpot(), whatever the input.
    Approaching,

    // Standing on landingSpot(): hand over with Walker::placeNear(frame()).
    Landed
};

// Someone flying as a bird. It cannot stall, crash or leave its airspace.
class Flight
{
public:
    // The network must outlive this and keep its shape.
    Flight(const SurfaceNetwork& network,
           const Airspace& airspaceToUse,
           const FlightLimits& limitsToUse = {});

    // Flying from here at once, level, the way the frame faces. A speed of 0 is a
    // take-off. From below or beside the airspace it flies into it.
    void start(const Frame& from, float speedToStartWith = 0.f);

    // One fixed step, of any length: a long one is taken in several parts.
    void step(const FlightInput& input, float seconds);

    // While seeking, steering still turns the flyer, and so picks the ground.
    void requestLanding();

    // Does nothing once approaching.
    void cancelLanding();

    FlightPhase phase() const { return currentPhase; }
    std::optional<Vec3> landingSpot() const;

    // Only once that is known.
    std::optional<float> secondsToLanding() const;

    // Pitched with the climb and rolled by bank().
    Frame frame() const;

    // Positive leans right.
    float bank() const;

    // Over the ground.
    float speed() const { return forwardSpeed.value; }
    float climbRate() const { return climbing.value; }

    // 0 glides with still wings, 1 flaps hardest.
    float wingEffort() const { return effort.value; }

private:
    // Follows a target without overshoot, in a way that does not depend on how the
    // time is cut into steps.
    struct Eased
    {
        void approach(float target, float seconds, float easeSeconds);

        float value = 0.f;
        float change = 0.f;
    };

    // What the flyer aims for: radians per second, left positive, and metres.
    struct Wish
    {
        float turnRate = 0.f;
        float climbRate = 0.f;
    };

    void advance(const FlightInput& input, float seconds);
    void fly(const Wish& wish, float seconds);
    void glideDown(float seconds);

    Wish wishToLand(const FlightInput& input);
    float keptInside(float wishedTurnRate) const;
    float keptBetweenHeights(float wishedClimbRate) const;

    void chooseAim();
    bool findGlide();
    std::optional<float> glideCost(const LandingGlide& candidate) const;
    bool isGlideClear(const LandingGlide& candidate) const;
    float shortestGlideSeconds(float groundHeight) const;
    LandingGlide::Motion motion() const;

    Airspace airspace;
    FlightLimits limits;
    LandingGround ground;

    FlightPhase currentPhase = FlightPhase::Flying;
    Vec3 position;
    float yaw = 0.f;
    Eased turning;
    Eased climbing;
    Eased forwardSpeed;
    Eased effort;

    std::optional<Vec3> aim;
    bool comingAround = false;
    LandingGlide glide;
    float glideTime = 0.f;
};
} // namespace MissingFigure
