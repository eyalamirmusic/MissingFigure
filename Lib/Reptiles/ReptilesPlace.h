#pragma once

#include "ReptileCompany.h"

#include <Lizard/LizardPuff.h>
#include <World/NamedViews.h>

namespace MissingFigure
{
// The still life with its animals up and about. Its only player is the one looking.
class ReptilesPlace final : public Place
{
public:
    explicit ReptilesPlace(const OrbitCamera& cameraToUse = deskReferenceCamera());

    const PlaceMeshes& meshes() const override { return placeMeshes; }
    void step(const PlayerInput& input, float seconds) override;
    void look(const Vec2& turnBy) override;
    void scaleDistance(float factor) override;
    CameraView cameraView(float blend) const override;
    Vector<MeshInstance> instances(float blend) const override;
    Vector<int> bendMeshes(float blend) override;

    // As close as to someone sitting at the desk, however long the lens.
    Vector<WorldSound> takeSounds() override;
    Ambience ambience() const override;

    const ReptileCompany& company() const { return reptiles; }
    const LizardMesh& lizard(int index) const { return lizards[index]; }

    // For a place that has this one in it and adds to it.
    ReptileCompany& company() { return reptiles; }
    PlaceMeshes& ownMeshes() { return placeMeshes; }

private:
    struct Drawn
    {
        double distance = -1.0;
        CircuitErrand errand;
        bool isSettled = false;
    };

    bool isPuffVisible() const;
    void bendLizard(int index);

    PlaceMeshes placeMeshes;
    OrbitCamera camera;
    ReptileCompany reptiles;

    Vector<LizardMesh> lizards;
    Vector<Drawn> drawn;
    LizardPuff puff;
    bool isPuffDrawn = false;

    // Where each kind begins among the dynamic meshes, after the room.
    int firstTileMesh = 0;
    int firstLizardMesh = 0;
    int puffMesh = 0;
};

// "reptiles" as printed, and two close by.
const Vector<NamedView>& reptilesNamedViews();
} // namespace MissingFigure
