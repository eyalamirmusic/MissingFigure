#pragma once

#include "SurfaceLizard.h"

namespace MissingFigure
{
// The player as a lizard: walks any patch whichever way it faces, turns about on
// the spot, and backs up when asked to go back. Each part of it is solid or ink as
// the place has it there.
class LizardPlayer final : public PlayerBody
{
public:
    // The network must outlive it; fields.change is not asked for.
    LizardPlayer(const SurfaceNetwork& networkToUse,
                 const WalkerPose& start,
                 const LizardLook& look,
                 float metresPerUnitToUse = 0.32f,
                 const BodyFields& fieldsToUse = {});

    Travel step(const Vec3& wish, float seconds) override;
    bool retreat() override;

    const Walker& walker() const override { return steering.walker(); }
    Frame frame(float blend) const override { return steering.placeAt(blend).frame; }
    CameraHints cameraHints(float blend) const override;

    void addMeshes(Vector<MeshData>& meshes) override;
    int bend(float blend, Vector<MeshData>& meshes) override;
    void addInstances(Vector<MeshInstance>& instances) const override;

    Span<const BodyPlant> footPlants() const override;
    float flatness() const override;
    float change() const override { return 1.f; }
    Frame leftForefoot() const override { return lizard.foot(LizardLimb::LeftFore); }

    const SurfaceLizard& body() const { return lizard; }

    // Suits a lizard of this size, flat or not.
    static CameraHints hintsFor(float metresPerUnit, float flatness);

private:
    static constexpr auto mostPlants = 16;

    BodyFields fields;
    float metresPerUnit;
    Steering steering;
    SurfaceLizard lizard;

    Array<BodyPlant, mostPlants> plants;
    int plantCount = 0;

    int meshIndex = -1;
    Frame drawnAt;
    bool isDrawn = false;
};
} // namespace MissingFigure
