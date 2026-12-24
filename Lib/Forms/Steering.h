#pragma once

#include <Traversal/Walker.h>

namespace MissingFigure
{
// How a body answers to being steered. Values between those of two bodies suit one
// on its way from the one to the other.
struct Handling
{
    static Handling person();
    static Handling lizard(float metresPerUnit);
    static Handling between(const Handling& from, const Handling& to, float amount);

    // Metres a second, and gained or lost in a second.
    float speed = 1.3f;
    float acceleration = 3.2f;

    // Radians a second.
    float turnSpeed = 7.f;

    // 0 walks straight off the way it is asked to, turning meanwhile; 1 only goes
    // the way it faces, and when asked to go back, backs up.
    float crawl = 0.f;
};

// What a step came to.
struct Steered
{
    Travel travel;

    // The way gone, in metres along the heading; negative when backing up.
    float along = 0.f;

    // Radians of the heading on the surface, positive to the left.
    float turn = 0.f;
};

// A place on a network with some weight to it.
class Steering
{
public:
    // The network must outlive it.
    Steering(const SurfaceNetwork& networkToUse, const WalkerPose& start);

    Steered step(const Vec3& wish, const Handling& handling, float seconds);
    bool retreat();

    // At rest, here or on the ground right under there; false when there is none.
    void stop();
    bool comeDown(const Frame& where);

    const Vec3& currentVelocity() const { return velocity; }

    const SurfaceNetwork& network() const { return *surfaces; }
    const Walker& walker() const { return walking; }

    // Where the body was `blend` of the way through the last step.
    struct Place
    {
        SurfacePoint point;
        Frame frame;
    };

    Place placeAt(float blend) const;

    // Neither moved nor turned in the last step.
    bool isStill() const { return last.travel.distance <= 0.f && last.turn == 0.f; }

private:
    Place here() const { return {walking.surfacePoint(), walking.frame()}; }

    const SurfaceNetwork* surfaces;
    Walker walking;

    // In the world, across the walker's up.
    Vec3 velocity;
    bool isBacking = false;
    Steered last;

    // Back the way the last step came, in the patch it ended on.
    Vec2 wayBack;
};
} // namespace MissingFigure
