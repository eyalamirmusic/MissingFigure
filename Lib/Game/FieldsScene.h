#pragma once

#include "GameScene.h"

#include <Fields/FieldsCrossing.h>
#include <Fields/FieldsFlocks.h>
#include <Fields/Tributary.h>

namespace MissingFigure
{
// The fields of Day and Night, on foot and from the air, with the day barn's door
// leading back to the canal's mill yard.
class FieldsScene final : public GameScene
{
public:
    explicit FieldsScene(bool hasStream = false);

    std::string_view name() const override { return "fields"; }
    void step(const Frame& player, float seconds) override;
    void watchFrom(const Vec3& camera) override { eye = camera; }
    Vector<int> bend(float blend) override;
    void addInstances(float blend, Vector<MeshInstance>& instances) const override;
    std::optional<PlayerWings> playerWings() const override;
    void lead(PlayablePlace& player,
              const PlayerInput& input,
              float seconds) override;
    Vector<BodyLine> people() const override { return {}; }
    void addSounds(const Vec3&, Vector<WorldSound>&) override {}

    // The rivers, from their banks.
    Ambience ambience(const Vec3& ear) const override;
    SceneLight light() const override;
    float farPlane() const override;
    float nearPlane(const Vec3& camera) const override;

    Audio::SoundKind footstep() const override
    {
        return Audio::SoundKind::FootstepPaper;
    }

    // Before the barn, inside the gate.
    WalkerPose arrivalAt(std::string_view anchor) const override;

    // Beside the stream for whoever stood where it is now.
    std::optional<WalkerPose> resumedAt(const WalkerPose& saved) const override;

    // The two joined flights, and the sky they enclose.
    const FieldsCrossing& crossing() const { return joinedFlights; }
    std::optional<EnclosedSky> takeEnclosedSky()
    {
        return joinedFlights.takeEnclosedSky();
    }

    // What that sky becomes. Once only: nothing when it has come already.
    const Tributary& tributary() const { return stream; }
    void beginStream(const EnclosedSky& sky) { stream.begin(sky); }

    // For a player who walks on ground(), after each of their steps: whether it is
    // another from now on, with as much of the stream as there is. Not while they are
    // in the air or in its way, nor on a patch that would change its number, as those
    // by the barn do once the stream has patches of its own.
    bool changeGroundFor(const PlayablePlace& player);

    // Of ground().
    FieldsStream groundStream() const { return walked; }

private:
    // Of the birds.
    struct Moment
    {
        float seconds = 0.f;
        Vector<float> shares;
        Vec3 eye;
    };

    // The land with the yard and the passage, and what is flown over it: all made with
    // the scene, as the player would see it take its time later. The flight is over
    // this very network, so these stay where they are.
    struct MadeGround
    {
        SurfaceNetwork network;
        Vector<CameraObstacle> solids;
        std::shared_ptr<const Flight> flight;
    };

    MadeGround& madeWith(FieldsStream amount) { return grounds[(int) amount]; }
    bool make(FieldsStream amount);
    void walkOn(FieldsStream amount);

    PlayerWings wings;
    Array<MadeGround, 3> grounds;
    FieldsStream walked = FieldsStream::None;

    // The birds' meshes are the first of the dynamic ones, and those of the joined
    // flights and of the stream come after them.
    FieldsFlocks flocks;
    FieldsCrossing joinedFlights;
    Vector<MeshData> crossingMeshes;
    int firstCrossingMesh = 0;
    Tributary stream;
    Vector<MeshData> streamMeshes;
    int firstStreamMesh = 0;
    Moment before;
    Moment now;
    Vec3 playerAt;
    std::optional<Vec3> eye;

    // Without the player here the joined flights stay as they were left.
    bool isLed = false;
    bool isPlayerInAir = false;
    bool isCrossingStill = true;
};
} // namespace MissingFigure
