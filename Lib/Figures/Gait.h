#pragma once

#include "BodyTargets.h"

#include <memory>
#include <type_traits>

namespace MissingFigure
{
// How far the ground lies above the figure's frame, along its up, at a place this
// far along its forward and its right. Only refers to the callable it is made
// from, so make it in the call. Where there is no ground, answer `noGround`.
class GroundHeight
{
public:
    static constexpr float noGround = -1.e6f;

    template <typename Callable>
        requires(!std::is_same_v<std::remove_cvref_t<Callable>, GroundHeight>
                 && std::is_invocable_r_v<float, Callable&, float, float>)
    GroundHeight(Callable&& callable)
        : context(std::addressof(callable))
        , invoke(
              [](const void* target, float localForward, float localRight)
              {
                  using Target = std::remove_reference_t<Callable>;
                  auto* typed = (Target*) target;
                  return (float) (*typed)(localForward, localRight);
              })
    {
    }

    // Level ground through the frame.
    static GroundHeight level();

    float operator()(float localForward, float localRight) const
    {
        return invoke(context, localForward, localRight);
    }

private:
    const void* context;
    float (*invoke)(const void*, float, float);
};

// A foot coming down, for its sound.
struct FootPlant
{
    Side foot = Side::Left;

    // In the world, on the sole under the ankle.
    Vec3 position;

    // Of the figure as it lands, metres a second.
    float speed = 0.f;
};

// Where a foot stands: on the ground under the ankle, pointing along the shoe.
struct FootState
{
    Frame placement;
    bool isSwinging = false;

    // Radians. Below zero the heel is off the ground and the foot turns about its
    // ball; above zero the toes are, and it turns about its heel.
    float pitch = 0.f;
};

// The legs and what follows from them. A step is a stretch of road rather than a
// stretch of time: it advances with the distance travelled, and only a figure
// that has stopped finishes its step by the clock.
class Gait
{
public:
    explicit Gait(const FigureSkeleton& skeletonToUse);

    // Stands at ease here, forgetting any step.
    void placeAt(const Frame& frame, const GroundHeight& ground);

    // Stands here with the feet where they already are, to walk off from.
    void placeAt(const Frame& frame, const PerSide<Frame>& feet);

    void advance(const Frame& frame, float seconds, const GroundHeight& ground);

    // Takes the walk somewhere else in mid-step, as if the world had moved with it.
    void carry(const Frame& mapping);

    LowerBodyTargets lowerBody() const;

    // Metres a second the hips come up at, for someone of the usual size. A leg let
    // go of behind would throw them up faster.
    static constexpr float fastestHipRise = 2.8f;

    // Metres a second the hips go down at to a foot about to land below: easily when
    // there is time, faster in a hurried step. Only a leg at full reach, whose foot
    // was not foreseen, takes them down faster still.
    static constexpr float easyHipFall = 1.6f;
    static constexpr float fastestHipFall = 2.8f;

    // The ground under the walker, rising evenly from tread to tread.
    float groundLevel() const;

    // How far forward the left arm swings, -1 to 1, already quieter when slow.
    float armSwing() const;

    // 0 standing, 1 at a full walk.
    float walkAmount() const;

    // Radians the trunk leans into a climb.
    float climbLean() const;

    bool isStanding() const { return !isStepping && pace == 0.f; }
    float speed() const { return pace; }

    FootState foot(Side side) const;

    // From the last advance().
    const Vector<FootPlant>& footPlants() const { return landings; }

private:
    struct Motion
    {
        // The way the body goes, across its up.
        Vec3 direction;
        float speed = 0.f;

        // What the steps feel of it; turning on the spot counts as road.
        float effort = 0.f;
    };

    struct Landing
    {
        Vec3 wish;
        Frame placement;
        float forwardOfBody = 0.f;
        float slope = 0.f;
    };

    bool wantsToStep(const Motion& motion, const GroundHeight& ground) const;
    Side nextFoot(const Motion& motion) const;
    void beginStep(const Motion& motion, const GroundHeight& ground);
    void land();
    void steer(const Motion& motion, const GroundHeight& ground);
    void setClearance(const GroundHeight& ground);

    // Only ever lower than the legs let them be, so the feet stay where they are.
    void holdHips(const Frame& before, float seconds, float rate);

    // The highest the hips can be now and still come down easily to wherever the
    // rest of the step, at this rate, will need them.
    float hipsComingDown(float last,
                         const Vec3& velocity,
                         float seconds,
                         float rate);

    float paceAfter(float seconds, float speed) const;

    // Steps a second.
    float stepRate(const Motion& motion) const;

    float strideFor(const Motion& motion, float slope) const;
    Vec3 wishFor(const Motion& motion) const;
    Vec3 restingPlace(Side side) const;
    float slopeAlong(const Vec3& direction, const GroundHeight& ground) const;
    float heightAt(const Vec3& world, const GroundHeight& ground) const;
    Frame footingNear(Side side,
                      const Vec3& wish,
                      const Vec3& searchAlong,
                      float slope,
                      const GroundHeight& ground) const;

    float localHeight(const Vec3& world) const;
    FootTarget footTarget(Side side) const;
    Frame swingingPlacement() const;
    float correctionLeft() const;
    Vec3 ankleOver(const Frame& placement, float pitch) const;
    float ankleHeightAt(float pitch) const;
    float pitchOf(Side side) const;
    float swingShare() const;
    float slopeFelt() const;

    FigureSkeleton skeleton;

    // Where the ground callback is asked, and the body within an advance.
    Frame groundFrame;
    Frame body;

    PerSide<Frame> planted;
    bool isStepping = false;
    Side swinging = Side::Right;

    Landing landing;
    Vec3 landingCorrection;
    float turnCorrection = 0.f;
    float levelCorrection = 0.f;
    float correctedFrom = 0.f;

    float progress = 1.f;
    float stepRoad = 1.f;
    float clearance = 0.f;

    // Of the foot that landed last, and the roll of the one behind it.
    float landedPitch = 0.f;
    float rolledAlready = 0.f;

    // -1 down a full tread to 1 up one, over the last step and this one.
    float slopeBefore = 0.f;
    float slopeNow = 0.f;
    float pace = 0.f;

    // Over the body's own ground, and how much lower than they could be.
    float hipHeight = 0.f;
    float hipsHeld = 0.f;

    Vector<FootPlant> landings;
};
} // namespace MissingFigure
