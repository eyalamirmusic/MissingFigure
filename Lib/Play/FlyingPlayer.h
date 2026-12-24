#pragma once

#include "PlayerOnFoot.h"
#include "PlayerWings.h"

#include <BirdChange/BirdChange.h>
#include <World/Place.h>

#include <optional>

namespace MissingFigure
{
// The bird in a player who can fly. On the ground the player walks, and the arms rise
// on the way to a take-off. In the air the walker waits and this has the body.
class FlyingPlayer
{
public:
    // The network and wings must outlive it. Takes a while to make.
    FlyingPlayer(const SurfaceNetwork& networkToUse,
                 const PlayerWings& wingsToUse,
                 const FigureLook& look,
                 const Frame& standing);

    FlyingPlayer(const FlyingPlayer&) = delete;
    FlyingPlayer& operator=(const FlyingPlayer&) = delete;

    bool isInAir() const { return inAir; }

    // What of the stick is for walking. Pulling back or aside to land is not a wish
    // to walk that way, until it is let go of.
    Vec2 walkingMove(const Vec2& held);

    // After the player's own step on the ground; may leave it. `wish` as that step's.
    void walk(PlayerOnFoot& player,
              const Travel& travel,
              const Vec3& wish,
              const PlayerInput& input,
              float seconds);

    // Instead of the player's step. Steer aside, climb forward and dive back. Interact
    // lands, as does diving on at the lowest height; either again, or a climb, calls
    // that off until the way down has begun.
    Travel fly(PlayerOnFoot& player, const PlayerInput& input, float seconds);

    // The next fly() goes here, whatever the input. Say it again for each step; the
    // first without it flies on by hand from there, level.
    void follow(const FlightGuide& guideToUse) { guide = guideToUse; }
    bool isGuided() const { return guidedVelocity.has_value(); }

    // In the world, for as long as nothing else is said.
    void divideInk(const InkDivide& divideToUse) { divide = divideToUse; }
    const InkDivide& inkDivide() const { return divide; }

    // At once where the player stands: after a retreat.
    void stopAt(const Frame& ground);

    // After what the network or the wings hold has been replaced. Not in the air. Costs
    // nothing where there is no take-off.
    void findGround();

    // 0 a person, 1 a bird.
    float form() const { return now.form; }

    // Where a person would stand to be where the body is: upright, facing its way.
    const Frame& body() const { return now.body; }
    Vec3 velocity() const;

    // Of the bird over body() in the air.
    float birdHeight() const { return overGround.position.y; }

    // Only where there is a take-off.
    const Flight& flight() const { return *flying; }

    // In the last step.
    bool hasBeatenWings() const { return isBeating; }
    bool hasLanded() const { return isLanding; }
    float wingEffort() const { return now.effort; }

    // For the camera: how much further off than a person it follows, how much
    // steeper it looks down, and how far it leans into a turn, clockwise positive.
    float cameraDistance() const;
    float cameraTilt() const;
    float cameraLean(float blend) const;
    void setCalm(bool shouldBeCalm) { isCalm = shouldBeCalm; }

    void addMesh(Vector<MeshData>& meshes);

    // The body is a person's own while nothing of it is a bird.
    bool isSeen(float blend) const;
    int bend(float blend, Vector<MeshData>& meshes);
    MeshInstance instance(float blend) const;

private:
    struct Moment
    {
        float form = 0.f;
        Frame body;

        // In the body's frame.
        Frame bird;
        FigurePose walk;

        float wingSeconds = 0.f;
        float effort = 0.f;
        float lean = 0.f;
    };

    static float nearness(const TakeOffSpot& spot, const Frame& walker);
    float raisedAt(const Frame& walker) const;
    bool leavesAt(const Frame& walker, const Vec3& wish) const;

    FlightInput steering(const PlayerInput& input, float seconds);

    // Returns the bird's frame.
    Frame flyGuided(const FlightGuide& course,
                    const PlayerInput& input,
                    float seconds);
    float formInAir() const;
    void changeToward(float wanted, float seconds);
    void beatWings(float effort, float seconds);
    void standOff(float seconds);

    // The turn the camera makes for one of the body.
    Frame turnBehind(float turned, float seconds);

    const SurfaceNetwork* network;
    const PlayerWings* wings;
    BirdChange change;
    std::optional<Flight> flying;

    std::optional<FlightGuide> guide;

    // Only while guided, with how the bird is still turned from its course.
    std::optional<Vec3> guidedVelocity;
    Frame offCourse;
    InkDivide divide;

    // Of the bird over the ground, or as high over where the flight has it.
    Frame overGround;

    Moment before;
    Moment now;
    bool inAir = false;
    bool isBeating = false;
    bool isLanding = false;
    bool isCalm = false;

    // Held since before the ground was left or come to.
    std::optional<Vec2> heldMove;
    bool wasInteracting = false;
    bool wasClimbing = false;
    float divingAtLowest = 0.f;

    // Radians the camera still has to come round.
    float turnLeft = 0.f;

    // How far the camera is from where it follows a walker, 0 to 1, to where it
    // follows a flight.
    float away = 0.f;
    int mesh = -1;
};
} // namespace MissingFigure
