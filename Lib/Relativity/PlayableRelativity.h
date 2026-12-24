#pragma once

#include "CourtPeople.h"

#include <Play/GuidedWalk.h>

#include <string_view>

namespace MissingFigure
{
// Where the court leads into another print.
struct CourtExit
{
    // Whether someone standing here is on the threshold.
    bool contains(const Vec3& feet) const;

    // "exit.mill", "exit.book" or "exit.book.door". The last is in the doorway itself,
    // at the leaf: a Vestibule goes there as it is, joined to "reader.room", and cuts
    // away the leaf that keeps the door shut until then.
    std::string name;

    // On the ground in the middle of the area, facing the way out.
    Frame frame;

    // Along right, up and forward; the area stands on the frame's ground.
    Vec3 size;
};

const Vector<CourtExit>& courtExits();
const CourtExit* findCourtExit(std::string_view name);

// From the start to an exit or the "garden", and over the cove to the shared stair, as
// someone would go.
const Vector<RouteStop>& walkTo(std::string_view name);
const Vector<RouteStop>& overTheCove();

// Round behind the near landing, up its cove into the third gravity, and up the steps
// under the right flight.
const Vector<RouteStop>& underTheRightFlight();

// Up the cove by the garden's path into the diners' garden, round behind them, and out
// over the sill to the far end of the terrace.
const Vector<RouteStop>& toTheTerrace();

// The game's opening: the print, held still, until its people and the player move.
// The people are CourtPeople and not the base's inhabitants, which cannot wait, hold a
// rail or begin in a given pose.
class PlayableRelativity final : public PlayablePlace
{
public:
    PlayableRelativity();

    const PlaceMeshes& meshes() const override { return courtMeshes; }
    void step(const PlayerInput& input, float seconds) override;
    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    Vector<int> bendMeshes(float blend) override;
    Vector<WorldSound> takeSounds() override;
    SceneLight light() const override { return courtLight(); }

    const CourtPeople& people() const { return others; }

    // The exit the player is standing in, if any.
    const CourtExit* exitHere() const;

    // Whenever no key is held. For captures.
    void walkByItself(const Vector<RouteStop>& stops);

private:
    struct Moment
    {
        Frame placement;
        FigurePose pose;
    };

    void addDrawn(const MeshData& mesh, const Frame& frame);
    Vec2 roundPeople(const Vec2& move) const;
    Vec3 shortOfPeople(const Vec3& wish) const;
    void followPlayer(float seconds);

    PlaceMeshes courtMeshes;
    Vector<MeshInstance> doors;

    // The player again, as the base does not lend its own: in the picture's pose at
    // first, and out of it with the first step.
    PosedFigure opening;
    Figure body;
    float awake = 0.f;
    Moment previous;
    Moment current;
    FigurePose drawn;
    int bodyMesh = 0;

    CourtPeople others;
    Vector<WorldSound> sounds;
    std::optional<GuidedWalk> guide;
    bool wasAskew = false;
};

OwningPointer<PlayablePlace> makePlayableRelativity();
} // namespace MissingFigure
