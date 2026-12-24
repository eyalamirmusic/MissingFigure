#pragma once

#include "GameScene.h"

namespace MissingFigure
{
// Relativity, with its low door open and the one in the room behind the reader.
class CourtScene final : public GameScene
{
public:
    CourtScene();

    std::string_view name() const override { return "court"; }
    void step(const Frame& player, float seconds) override;
    Vector<int> bend(float blend) override;
    void addInstances(float blend, Vector<MeshInstance>& instances) const override;
    Vector<BodyLine> people() const override;
    void addSounds(const Vec3& ear, Vector<WorldSound>& sounds) override;
    Ambience ambience(const Vec3& ear) const override;
    SceneLight light() const override;

    // Whoever comes back is a person.
    GroundField playerForm() const override;
    WalkerPose arrivalAt(std::string_view anchor) const override;

private:
    CourtPeople others;
    Vector<MeshInstance> still;
};

// The print's own beginning: the player in its pose until they first move, and its
// slightly leaning picture.
class CourtOpening
{
public:
    // Adds the posed player to the court's meshes.
    explicit CourtOpening(GameScene& court);

    static WalkerPose start();
    static OrbitCamera camera();
    static FigureLook playerLook();

    void step(const SurfaceNetwork& ground, const Walker& walker, float seconds);

    // From now on the player is drawn as anywhere else.
    bool isOver() const { return awake >= 1.f; }
    void end() { awake = 1.f; }

    // True when the posed mesh changed.
    bool bend(float blend, Vector<MeshData>& meshes);
    MeshInstance instance(float blend) const;
    int mesh() const { return posedMesh; }

    // Leans a view as far as it is still the opening one.
    static CameraView leaning(const CameraView& view);

private:
    struct Moment
    {
        Frame placement;
        FigurePose pose;
    };

    PosedFigure posed;
    Figure body;
    float awake = 0.f;
    Moment previous;
    Moment current;
    FigurePose drawn;
    int posedMesh = 0;
};
} // namespace MissingFigure
