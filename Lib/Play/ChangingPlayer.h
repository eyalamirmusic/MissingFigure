#pragma once

#include "Footing.h"
#include "PlayerForms.h"
#include "PlayerOnFoot.h"

#include <Forms/FormPlayer.h>

#include <optional>

namespace MissingFigure
{
// The one who is steered, where that is not a person throughout: a FormPlayer among
// other people, as much of a lizard as the ground or the place's owner has it.
class ChangingPlayer final : public PlayerOnFoot
{
public:
    // The network and paces must outlive it. Takes about half a second to make.
    ChangingPlayer(const SurfaceNetwork& networkToUse,
                   const WalkingPaces& pacesToUse,
                   const WalkerPose& start,
                   const FigureLook& look,
                   const PlayerForms& formsToUse);

    ChangingPlayer(const ChangingPlayer&) = delete;
    ChangingPlayer& operator=(const ChangingPlayer&) = delete;

    // While the network holds the ground to land on. As long again to make.
    void prepareLanding(const PlayerLanding& place);

    // As Player's. With a hold it is where that says, whatever the wish.
    Travel step(const Vec3& wish,
                const Vector<Frame>& others,
                float seconds,
                const std::optional<PlayerHold>& hold = {});
    bool retreat() override;

    // Wholly a person on the ground they walk, and nothing has them. Whoever comes
    // down is a person wherever that is, and changes as they walk on.
    bool canTakeOff() const override;
    void leaveGround() override;
    void treadAir(float seconds) override;
    void standInAir() override;
    bool comeDown(const Frame& where) override;
    void standStill() override;

    Frame placement() const override { return shownNow; }
    const FigurePose& walkingPose() const override
    {
        return player->walkingPerson().pose();
    }

    float speed() const override { return length(player->velocity()); }

    // While true a person walks on as one, whatever the ground or the owner has.
    void setStaysPerson(bool shouldStay);

    // Heads for this form wherever it walks, or with none for the ground's own
    // again. A foot can only change in a stride, so it takes `metresToChange` of
    // walking from the one end to the other, and none of it happens standing still.
    void setForm(std::optional<float> formToHave);

    float form() const { return now; }

    // How large a lizard it is next, in metres a unit of the lizard library. Waits
    // until it is wholly a person on the ground, so that nothing of it is seen.
    void setLizardScale(float metresPerUnit);

    // The one in use.
    float lizardScale() const { return player->form().lizardSize(); }

    // As a lizard does when asked to go back, without turning round.
    bool isBackingUp() const { return backs; }

    // Whether there is the same ground here, which is all it can go on with.
    bool hasGround(const Frame& before) const;

    // How it is drawn now, to come off of as it lands. While the network is still the
    // one it walked on.
    void rememberLying();

    // Whether the landing is there now.
    bool canLand() const;

    // Goes on from the landing as a lizard, coming off whatever it lay on, and turns
    // into what the ground has it be as it walks on, within the landing's own
    // metresToChange. Once only.
    void land();

    // Where it is seen: under its walker unless something has it, or had it until
    // just now.
    Frame shown() const { return shownNow; }
    bool isAwayFromWalker() const { return isAway; }

    // Bends the mesh in use, and gives its index or -1.
    int bend(float blend, Vector<MeshData>& meshes);
    void addMeshes(Vector<MeshData>& meshes);
    void addInstances(Vector<MeshInstance>& instances) const;

    const FormPlayer& body() const { return *player; }
    const Walker& walker() const override { return player->walker(); }
    CameraHints cameraHints() const { return player->cameraHints(1.f); }

    static constexpr float metresToChange = 4.2f;

    // To be back over its walker after a hold, and to come off what it lay on.
    static constexpr float settleSeconds = 0.5f;
    static constexpr float peelSeconds = 0.8f;

private:
    BodyFields fields();
    FormLooks looks(const FigureLook& look, float lizardScale) const;

    // Takes on the size waited for, if it can.
    void matchScale();

    // After the body was put on the ground from the air.
    void backOnGround();

    // The form goes on from what it is now, and not at once to the ground's.
    void letGoOfGround();

    Vec3 placeOf(const SurfacePoint& point) const;
    float groundForm(const SurfacePoint& point) const;
    float wantedForm(const SurfacePoint& point) const;

    // What the body is told, during a step and when it is drawn.
    float formAt(const SurfacePoint& point) const;

    Travel walk(const Vec3& wish, const Vector<Frame>& others, float seconds);

    // Moves what is shown from where it was to over `ground` without a jump.
    void settle(const Frame& ground, float seconds);

    // As the body made them, brought to where it is seen.
    void placeVertices(float blend, Vector<MeshVertex>& vertices) const;

    const SurfaceNetwork* network;
    const WalkingPaces* paces;
    PlayerForms forms;
    FigureLook personLook;

    std::optional<float> wanted;
    std::optional<float> scaleWanted;

    // Whether the form is what the ground has here, and was before the last step.
    bool isGrounds = true;
    bool wasGrounds = true;
    bool isStepping = false;
    bool backs = false;
    float blendDrawn = 1.f;

    bool staysPerson = false;
    bool isOffGround = false;
    Treading treading;

    // Before and after the last step.
    float before = 0.f;
    float now = 0.f;
    Vec3 placeBefore;
    float mostWalked = 0.f;

    // For the change under way, and for the one from the landing.
    float changesWithin = metresToChange;
    float landingChangesWithin = metresToChange;

    // Where it is seen, and from the ground it is on or held to, how far off that is
    // as it began to settle.
    Frame shownBefore;
    Frame shownNow;
    Frame offsetBefore;
    Frame offsetNow;
    Frame offsetAtFirst;
    float settled = 1.f;
    bool isHeld = false;
    bool isAway = false;
    bool hasLanded = false;
    std::function<Frame(const Vec2&, float)> surface;

    // How far off what it lay on, and how it lay there.
    float peeledBefore = 1.f;
    float peeled = 1.f;
    Vector<MeshVertex> lying;

    // The mesh as the body last made it, and where that goes.
    Vector<MeshVertex> made;
    MeshInstance madeAt {-1, {}};
    MeshInstance drawnAt {-1, {}};
    bool wasReshaped = false;

    // Both ask for much of the above as they are made.
    OwningPointer<FormPlayer> player;
    OwningPointer<FormPlayer> landing;
    Frame landingFrame;
};
} // namespace MissingFigure
