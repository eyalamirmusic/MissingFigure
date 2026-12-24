#pragma once

#include <Figures/Figure.h>
#include <Traversal/Walker.h>

namespace MissingFigure
{
// What a FlyingPlayer asks of whoever has the body on the ground.
class PlayerOnFoot
{
public:
    virtual ~PlayerOnFoot() = default;

    virtual const Walker& walker() const = 0;

    // On the ground under the body, where it is seen.
    virtual Frame placement() const = 0;
    virtual const FigurePose& walkingPose() const = 0;
    virtual float speed() const = 0;

    // A person and nothing else, on their own feet.
    virtual bool canTakeOff() const = 0;

    // Off the ground, instead of steps. The walker waits where it is; the body, seen
    // elsewhere, finishes its stride or just stands.
    virtual void leaveGround() = 0;
    virtual void treadAir(float seconds) = 0;
    virtual void standInAir() = 0;

    // Standing on the ground right under there. False when there is none.
    virtual bool comeDown(const Frame& where) = 0;

    // Back to standing where the ground was left.
    virtual void standStill() = 0;

    // On the ground: back to the last place that was not on a curve. False when
    // already there.
    virtual bool retreat() = 0;
};

// The legs of someone who has left the ground.
class Treading
{
public:
    void start(const Frame& from, const Vec3& velocityThen);
    void step(Figure& body, float seconds);
    void stand(Figure& body);

private:
    // Where the body would have walked to.
    Frame place;
    Vec3 velocity;
};
} // namespace MissingFigure
