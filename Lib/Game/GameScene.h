#pragma once

#include "Crossing.h"

#include <Play/PlayableSetup.h>
#include <Relativity/CourtPeople.h>

#include <optional>
#include <string_view>

namespace MissingFigure
{
class PlayablePlace;

// All of a playable place but the player, who comes and goes: its solids, its people
// and its ground. In its own coordinates.
//
// Its constructor fills in drawnMeshes, calls addVestibule() for each active crossing
// it is at an end of, and then openVestibules(). Meshes may be added later, but none
// removed.
class GameScene
{
public:
    virtual ~GameScene() = default;

    // A WorldPlace's scene.
    virtual std::string_view name() const = 0;

    // Without the player; each vestibule is one of the dynamic ones.
    PlaceMeshes& meshes() { return drawnMeshes; }
    const PlaceMeshes& meshes() const { return drawnMeshes; }

    // For the player, with this place's half of each vestibule.
    const SurfaceNetwork& ground() const { return walkedGround; }
    const Vector<CameraObstacle>& obstacles() const { return solids; }

    // Where a crossing's vestibule stands here; without a path, the first one's.
    const Frame& vestibule(std::string_view path) const;
    const Frame& vestibule() const { return doors[0].frame; }
    bool hasVestibule(std::string_view path) const;

    // Only while the player is here, or in a vestibule that leads here.
    virtual void step(const Frame& player, float seconds) = 0;

    // Where the player is seen from, before each step in which they stand here.
    virtual void watchFrom(const Vec3&) {}

    // Changes the meshes of those who moved, and returns which.
    virtual Vector<int> bend(float blend) = 0;
    virtual void addInstances(float blend,
                              Vector<MeshInstance>& instances) const = 0;

    // Where the player can fly in this place, whose airspace and take-offs go with its
    // ground. There is one bird, so every place that has any must say the same of its
    // looks and limits. Asked for each time the ground is, so it may change with that.
    virtual std::optional<PlayerWings> playerWings() const { return std::nullopt; }

    // Before each step of a player who stands or flies here, with the same input. May
    // guide them, and only then has them at hand.
    virtual void lead(PlayablePlace&, const PlayerInput&, float) {}

    // Everyone the player walks round.
    virtual Vector<BodyLine> people() const = 0;

    virtual void addSounds(const Vec3& ear, Vector<WorldSound>& sounds) = 0;
    virtual Ambience ambience(const Vec3& ear) const = 0;
    virtual SceneLight light() const { return {}; }
    virtual float farPlane() const { return CameraView {}.farPlane; }

    // For a camera here. Within a passage it must be less than the camera's distance to
    // the walls.
    virtual float nearPlane(const Vec3&) const { return CameraView {}.nearPlane; }

    // Of someone in shoes, in this place itself. The passages are of stone.
    virtual Audio::SoundKind footstep() const
    {
        return Audio::SoundKind::FootstepStone;
    }

    // How far the player is a lizard, by where they stand here. Without one they stay
    // whatever they came in as. Asked for once, so it must last as long as the scene.
    // It should be constant near a vestibule; if it differs from what comes in, the
    // player changes over the next few metres.
    virtual GroundField playerForm() const { return {}; }

    // How large that lizard is, as PlayerForms::lizardScale. Whoever is one already
    // stays as large as they are, so this should only differ across ground where
    // playerForm() is 0.
    virtual float lizardScaleAt(const Vec3&) const
    {
        return PlayerForms::usualLizardScale;
    }

    // Every size but the usual that it may be.
    virtual Vector<float> otherLizardScales() const { return {}; }

    // How far that lizard is a drawing in ink. Solid without it, and in a vestibule.
    virtual GroundField playerFlatness() const { return {}; }

    // The player's wish without what would take them into anyone who is not a BodyLine.
    virtual Vec3 wayPast(const Frame&, const Vec3& wish) const { return wish; }

    // How many times as fast as elsewhere the player lives here: a small animal in a
    // wide place. Must be 1 near a vestibule and change without steps.
    virtual float playerPace() const { return 1.f; }

    // Where to stand when a saved place is no longer there.
    virtual WalkerPose arrivalAt(std::string_view anchor) const = 0;

    // Where to stand for a saved pose, or nothing when it is no longer there.
    virtual std::optional<WalkerPose> resumedAt(const WalkerPose& saved) const;

protected:
    // Cuts the passage out of drawnMeshes.staticMesh and adds its own mesh. `at` is
    // Vestibule's frame, here; `floor` is the patch in front of the door, with a
    // straight edge along it. In its middle the camera keeps out of the passage as it
    // stands in either scene, so the two must not overlap as numbers.
    void addVestibule(const PlaceCrossing& crossing,
                      const Frame& at,
                      const std::string& floor);

    // Takes the place's own ground and solids, and opens the vestibules in them. May
    // be called again when those change. False when a door has no edge to join.
    bool openVestibules(SurfaceNetwork ground, Vector<CameraObstacle> obstacles);

    // The same to a ground that is not this place's own at present.
    bool addVestibulesTo(SurfaceNetwork& ground,
                         Vector<CameraObstacle>& obstacles) const;

    // Takes one that has them already.
    void takeGround(SurfaceNetwork ground, Vector<CameraObstacle> obstacles);

    void addVestibuleInstances(Vector<MeshInstance>& instances) const;

    PlaceMeshes drawnMeshes;

private:
    struct Door
    {
        std::string path;
        Vestibule vestibule;
        Vestibule::End end = Vestibule::End::Near;
        Frame frame;

        // The patch in front of it.
        std::string floor;
        int mesh = 0;
    };

    Vector<Door> doors;
    SurfaceNetwork walkedGround;
    Vector<CameraObstacle> solids;
};
} // namespace MissingFigure
