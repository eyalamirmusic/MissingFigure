#pragma once

#include "CameraObstacle.h"

#include <Traversal/FollowFrame.h>
#include <World/OrbitCamera.h>
#include <World/Place.h>

#include <array>
#include <optional>

namespace MissingFigure
{
// A picture's camera as an orbit about the point `focusDistance` ahead of it, with
// the horizon of `up`.
OrbitCamera orbitFrom(const CameraView& view, const Vec3& up, float focusDistance);

// Opens on a composed picture, comes in behind the player as they walk, and keeps out
// of the walls: round to the side or up over the player where that leaves more room,
// and only then nearer, over a shoulder. The yaw is the follow frame's, which input is
// read against and which comes round after the player by itself; going round a wall is
// on top of it.
class FollowCamera
{
public:
    // The obstacles must outlive it.
    FollowCamera(const OrbitCamera& openingCamera,
                 const Vector<CameraObstacle>& obstaclesToAvoid,
                 const Frame& walker,
                 float followDistance);

    void look(const Vec2& turnBy);

    // Changes how wide a study is while there is one, and the usual distance
    // otherwise.
    void scaleDistance(float factor);

    // How many times the usual distance to follow from, and radians to look up by on
    // top of the usual pitch. From the next step on, at once: the caller eases it.
    void setStandOff(float times, float tilt);

    // Once per step, after the walker's.
    void step(const PlayerInput& input,
              const Travel& travel,
              const Frame& walker,
              float seconds);

    // Before a step: where the walker will be after each of `aheadSeconds` if it just
    // walks on, so that room is made in time. A straight line without it.
    void expect(const Array<Frame, 5>& walkers) { expected = walkers; }

    static constexpr auto aheadSeconds = std::array {0.2f, 0.4f, 0.6f, 0.9f, 1.2f};

    // After the walker was put somewhere else.
    void cutTo(const Frame& walker);

    CameraView view(float blend) const;

    // How near the view is to what it looks at.
    float arm(float blend) const;

    const Frame& steady() const { return current.follow.steady(); }

    // Also keeps the view from turning by itself faster than `calmTurn`; not from
    // answering the player, who looks round, recentres and studies as ever.
    void setReducedRoll(bool isReduced);

    // Radians per second.
    static constexpr float calmTurn = 1.f;

    // Whether the view turns after the player when they have not looked round for a
    // while. On at first.
    void setAutomaticFollow(bool isAutomatic);

    // Turns the opening view about the way it looks, clockwise positive; it is gone
    // with the opening.
    void setOpeningRoll(float radians) { openingRoll = radians; }

    static constexpr float followPitch = radians(-14.f);
    static constexpr float focusHeight = 1.35f;
    static constexpr float studyWidening = 2.4f;

private:
    // What a step changes and a drawn frame blends.
    struct State
    {
        Frame eased() const { return carried * follow.eased(); }

        FollowFrame follow;

        // Onto the far side of a join walked through since.
        Frame carried;

        // From how the world was at the start to how the player sees it now.
        Frame sinceStart;

        // How much of the picture is the opening one, and how far into a study it is.
        float opening = 1.f;
        float studied = 0.f;

        // Radians on top of the framing's own pitch.
        float lookPitch = 0.f;

        // How far round the player, rightward positive, and how far up the camera has
        // gone for the sake of room.
        float slide = 0.f;
        float lift = 0.f;

        // How far aside of where it belongs the camera is while something has cut in
        // between, until it has come near enough. The picture is not turned with
        // it. Radians, as the slide.
        float held = 0.f;

        // How long walls let the arm be.
        float reach = 0.f;
        float studyZoom = 1.f;

        // As asked for with setStandOff().
        float standOff = 1.f;
        float tilt = 0.f;

        // With reduced roll, how the picture is still turned from where it is
        // composed to be, in the composed view's own axes. The camera is as far
        // round the player as that, who so stays where they are in the picture.
        Frame lag;

        // And how much the focus is above the player as they stand, and not as the
        // eased horizon leans.
        float upright = 0.f;
    };

    struct Rig
    {
        Vec3 focus;

        // From the focus to the camera. Close by it is not where the view looks back
        // to, which is what puts the player to one side.
        Vec3 back;

        // Turned the way the camera looks.
        Frame view;

        // As framed, and as short as the walls have made it.
        float distance = 0.f;
        float arm = 0.f;
        float verticalFov = 0.f;
        float verticalShift = 0.f;

        // 0 while the opening picture may look through a wall, 1 when nothing may.
        float solidity = 1.f;
    };

    // Where round the player to be.
    struct Way
    {
        float slide = 0.f;
        float lift = 0.f;
    };

    Rig compose(const State& state, const Way& way) const;
    static Way wayOf(const State& state) { return {state.slide, state.lift}; }

    // Never inside a wall, however far the player has turned since the last step.
    Rig blended(float blend) const;

    // Lets go of the opening picture sooner once it is about to lose the player.
    void leaveOpening(const Travel& travel, const Frame& walker, float seconds);
    bool isLosing(const Frame& walker) const;

    void frameStudy(const PlayerInput& input, const Frame& walker, float seconds);
    void recentre(const Frame& walker, float seconds);
    void followRound(const Travel& travel, const Frame& walker, float seconds);
    void avoidWalls(const Frame& walker, float seconds);

    // Which way the middle of the picture looks after the last step.
    Frame shown() const;
    void turnCalmly(const Frame& from, float seconds);

    void lookAhead(const Frame& walker, float seconds);

    // The least room now and at the moments ahead; less strictly of the later ones
    // unless planning.
    float roomFor(const Way& way, bool isPlanning) const;
    Way roomiestWay() const;

    // As little to the side as leaves the arm `enough` room, if that helps, and back
    // again.
    void holdAside(float enough);
    void letRound(float seconds);
    float clearWith(float held) const;

    const Vector<CameraObstacle>* obstacles;
    OrbitCamera opening;
    Frame openingWalker;
    float followingDistance;
    float openingRoll = 0.f;
    float settlingWalk = 5.f;
    bool opensClear = true;
    bool isAutomatic = true;

    // The obstacles the camera could come to this step.
    Vector<CameraObstacle> nearby;

    std::optional<Array<Frame, 5>> expected;

    // How far the focus will have moved at each moment ahead.
    Array<Vec3, 5> ahead;

    // And how far the view will have come round by itself.
    Array<float, 5> turnAhead;

    State current;
    State previous;

    float zoom = 1.f;
    float wantedStandOff = 1.f;
    float wantedTilt = 0.f;
    float walked = 0.f;
    float study = 0.f;

    // Metres a second the opening is left at beside those walked.
    float leavingSpeed = 0.f;
    bool isLeaving = false;

    // Seconds since the player last looked round, and radians a second the view is
    // coming round at by itself.
    float sinceLook = 0.f;
    float followingTurn = 0.f;

    // How far it still has to come round.
    float turnLeft = 0.f;

    // Seconds there has been more room than is used.
    float roomySeconds = 0.f;
    bool hasLookedInStudy = false;
    bool isRecentring = false;
    bool wasRecentreHeld = false;
};
} // namespace MissingFigure
