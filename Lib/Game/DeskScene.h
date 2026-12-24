#pragma once

#include "GameScene.h"

#include <DeskPlace/DeskAnimals.h>
#include <DeskPlace/DeskSite.h>

namespace MissingFigure
{
// The desk of Reptiles, with the book stair leading down to it from the court's door.
// Whoever comes down it is a lizard at the bottom.
class DeskScene final : public GameScene
{
public:
    DeskScene();

    std::string_view name() const override { return "desk"; }
    void step(const Frame& player, float seconds) override;
    Vector<int> bend(float blend) override;
    void addInstances(float blend, Vector<MeshInstance>& instances) const override;
    Vector<BodyLine> people() const override { return {}; }
    Vec3 wayPast(const Frame& player, const Vec3& wish) const override;
    void addSounds(const Vec3& ear, Vector<WorldSound>& sounds) override;
    Ambience ambience(const Vec3& ear) const override;
    float farPlane() const override;
    GroundField playerForm() const override;
    float playerPace() const override { return pace.now(); }

    // At the head of the stair.
    WalkerPose arrivalAt(std::string_view anchor) const override;

private:
    DeskAnimals animals;
    DeskPace pace;
    int roomMesh = 0;
};
} // namespace MissingFigure
