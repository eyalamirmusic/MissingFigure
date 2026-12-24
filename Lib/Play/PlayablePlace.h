#pragma once

#include "BodyFraming.h"
#include "ChangingPlayer.h"
#include "Crowd.h"
#include "DrawnFigure.h"
#include "FlyingPlayer.h"
#include "FollowCamera.h"
#include "Player.h"

namespace MissingFigure
{
// A place to walk about in, from nothing but its description.
class PlayablePlace : public Place
{
public:
    explicit PlayablePlace(PlayableSetup setupToUse);

    PlayablePlace(const PlayablePlace&) = delete;
    PlayablePlace& operator=(const PlayablePlace&) = delete;

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override { camera.look(turnBy); }
    void scaleDistance(float factor) override;
    void setReducedRoll(bool isReduced) override;

    // Whether the view turns after the player when they do not look round.
    void setAutomaticFollow(bool isAutomatic)
    {
        camera.setAutomaticFollow(isAutomatic);
    }

    CameraView cameraView(float blend) const override;
    Frame listener(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    Vector<int> bendMeshes(float blend) override;
    Vector<WorldSound> takeSounds() override;
    Ambience ambience() const override { return setup.ambience; }

    const PlayableSetup& description() const { return setup; }
    const Walker& walker() const
    {
        return changing ? changing->walker() : player.walker();
    }

    // Only for a player who is a person throughout; see changingBody().
    const Figure& playerFigure() const { return player.figure(); }

    // None without PlayableSetup::playerForms.
    const FormPlayer* changingBody() const
    {
        return changing ? &changing->body() : nullptr;
    }

    // 0 a person, 1 a lizard.
    float playerForm() const { return changing ? changing->form() : 0.f; }

    // None without PlayableSetup::wings. In the air walker() stays where it left the
    // ground.
    const FlyingPlayer* flyingPlayer() const { return flying.get(); }
    bool isInAir() const { return flying && flying->isInAir(); }

    const Crowd& inhabitants() const { return crowd; }

    // False only while the camera has nowhere to be but in the player.
    bool isPlayerDrawn(float blend) const;

    // What input is read against.
    Frame heading() const { return lean.inverse() * camera.steady(); }

    // The rest may be called between any two steps, or by a step of one's own.

    // Replaces what is walked on and what the camera stays out of, with everyone
    // staying where they are. False, changing nothing, when that would leave the
    // player or someone else without ground; it may do a moment later. With
    // `playerForms` the patch the player is on must also keep its number and place.
    // Always false while the player is in the air. With `wings` the airspace and
    // take-offs are replaced too, by none unless the change has some.
    bool changeGround(GroundChange change);

    // With `playerForms`: turns the player into this as they walk on, whatever the
    // ground has there, or with none gives them back to the ground. Nobody changes in
    // the air, or on the last steps to a take-off.
    void setPlayerForm(std::optional<float> form);

    // With `playerForms`: how large a lizard the player is, from when they are next
    // wholly a person on the ground. One of PlayerForms' sizes, or it takes long to
    // make.
    void setLizardScale(float metresPerUnit);

    // With `playerForms`: the next step puts the player here, whatever the input.
    // Say it again for each step; the first one without it walks on from where the
    // player was as it began, and eases what is seen back to there. Nothing holds
    // someone in the air.
    void holdPlayer(PlayerHold hold);

    // In the air: the next step takes the bird here, whatever the input. Say it again
    // for each step, and end level: the first without it flies on by hand from there.
    void guideFlight(const FlightGuide& guide)
    {
        if (isInAir())
            flying->follow(guide);
    }

    // With PlayerWings::counterpart: which part of the bird, by where it is in the
    // world, has that one's inks. The person in it keeps their own.
    void divideInk(const InkDivide& divide)
    {
        if (flying)
            flying->divideInk(divide);
    }

    // Changes the ground, with the player going on from PlayerForms::landing and
    // seen to come off whatever they were on. False, changing nothing, when that is
    // not on the new ground, someone else would lose theirs, or the player is any of
    // a bird. Once only.
    bool landPlayer(GroundChange change);

    // Where the player is seen, which is not over walker() while something has them.
    Frame playerFrame() const
    {
        if (isInAir())
            return flying->body();

        return changing ? changing->shown() : player.walker().frame();
    }

    // An inhabitant who waits keeps still, in a held pose if the setup has one, and
    // goes on with the day from there. A pose once let go of does not come back.
    void setWaiting(int inhabitant, bool shouldWait)
    {
        crowd.setWaiting(inhabitant, shouldWait);
    }

    // Parts are numbered as in the setup. Where one is by the end of the next step.
    void movePart(int part, const Frame& placement);

    // Seen from the next bendMeshes() on. An empty mesh hides the part.
    void reshapePart(int part, MeshData mesh);

private:
    struct DrawnPart
    {
        Frame placedAt(float blend) const;

        int mesh = 0;
        float turnSpeed = 0.f;
        Frame previous;
        Frame current;
        Frame next;
        double lastAngle = 0.0;
        double angle = 0.0;
    };

    // Leaves the setup as it was.
    static OwningPointer<ChangingPlayer> changingPlayer(PlayableSetup& setup,
                                                        const WalkingPaces& paces);
    static OwningPointer<FlyingPlayer> flyingPlayer(const PlayableSetup& setup,
                                                    const PlayerOnFoot& onFoot);

    // Whichever of the two walks.
    PlayerOnFoot& playerOnFoot();

    static float distanceToFollow(const PlayableSetup& setup,
                                  const ChangingPlayer* changing);

    // What the camera hangs from: the player, or where a person would stand for it
    // to look at a lower body.
    Frame followed() const;

    // Where that will be after each of FollowCamera::aheadSeconds.
    Array<Frame, 5> walkingOn(float speed) const;

    // Has the camera's up come after the player's where that turns too fast to look
    // at, as over the edge of a sheet. Returns the travel as the camera should have it.
    Travel leanBehind(const Travel& travel, float seconds);
    Frame leaned(const Frame& body) const;

    Travel stepPlayer(const PlayerInput& input, float seconds);
    Travel walkPlayer(const Vec3& wish, float seconds);
    void frameFlight();
    bool retreatPlayer();

    // After the network has been exchanged for that of the change.
    void takeOver(GroundChange change);
    void stepParts(float seconds);
    void addSounds();
    void addPlayerSteps();
    void addFootsteps(const Figure& figure, float gain, float pitch);
    void addSound(Audio::SoundKind kind,
                  const Vec3& position,
                  float gain,
                  float variation);

    // Those below keep pointing into it.
    PlayableSetup setup;
    WalkingPaces paces;
    Player player;

    // Walks instead of `player`, who then stays at the start and is not drawn.
    OwningPointer<ChangingPlayer> changing;
    std::optional<PlayerHold> hold;

    // Takes whoever walks off the ground, and is drawn instead while any of a bird.
    OwningPointer<FlyingPlayer> flying;
    Crowd crowd;

    // Only turns: from the player's up to that of the camera's frame. Before the
    // camera, which is made with it.
    Frame lean;
    FollowCamera camera;
    std::optional<BodyFraming> framing;

    PlaceMeshes placeMeshes;
    std::optional<DrawnFigure> drawnPlayer;
    Vector<DrawnFigure> drawnCrowd;
    Vector<DrawnPart> drawnParts;
    Vector<int> reshaped;

    // Footfalls of each inhabitant, for what rattles in time with them.
    Vector<int> footfalls;
    Vector<WorldSound> sounds;
    bool hasMoved = false;
    bool wasRetreatHeld = false;
};
} // namespace MissingFigure
