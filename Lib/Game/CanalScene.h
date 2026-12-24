#pragma once

#include "GameScene.h"

#include <Canal/CanalPuzzle.h>
#include <Canal/GardenBird.h>
#include <Play/Crowd.h>
#include <Play/DrawnFigure.h>

#include <optional>

namespace MissingFigure
{
// The canal, with the low door in its house standing open, and the one drawn on the page.
class CanalScene final : public GameScene
{
public:
    explicit CanalScene(bool startsBuilt, bool hasBirdFlown = false);

    CanalScene(const CanalScene&) = delete;
    CanalScene& operator=(const CanalScene&) = delete;

    std::string_view name() const override { return "canal"; }
    void step(const Frame& player, float seconds) override;
    Vector<int> bend(float blend) override;
    void addInstances(float blend, Vector<MeshInstance>& instances) const override;
    Vector<BodyLine> people() const override;
    void addSounds(const Vec3& ear, Vector<WorldSound>& sounds) override;

    // The water is loudest at the wheel.
    Ambience ambience(const Vec3& ear) const override;
    float farPlane() const override { return 260.f; }
    WalkerPose arrivalAt(std::string_view anchor) const override;

    // A lizard by the page on the shore, and at the puzzle while there is one.
    GroundField playerForm() const override;

    // As large as the desk's by the page, which it goes through as it is, and small
    // enough for the panel everywhere else.
    float lizardScaleAt(const Vec3& ground) const override;
    Vector<float> otherLizardScales() const override;
    GroundField playerFlatness() const override { return puzzleForms.flatness; }

    // None when the span was there from the start.
    CanalPuzzle* puzzle() { return missingSpan ? &*missingSpan : nullptr; }
    const CanalPuzzle* puzzle() const
    {
        return missingSpan ? &*missingSpan : nullptr;
    }

    // Where the fold puts the player down, while there is a puzzle.
    const std::optional<PlayerLanding>& playerLanding() const
    {
        return puzzleForms.landing;
    }

    // Shows the finished span and opens it to everyone. False, changing nothing, when
    // someone is where it cannot be done; it may be a moment later.
    bool finishSpan();

    // From the moment the bird under the garden lets go of the wall.
    bool hasBirdFlown() const { return bird.isAway(); }

private:
    void openTheDoors();
    void preparePuzzle();
    void showFold(float fold, bool isImpressed);
    void addFootsteps(int person, const Vec3& ear, Vector<WorldSound>& sounds);

    PlayableSetup setup;
    WalkingPaces paces;
    Crowd crowd;
    Vector<DrawnFigure> drawnCrowd;

    int firstPart = 0;
    double lastAngle = 0.0;
    double angle = 0.0;
    GardenBird bird;
    Vector<int> reshaped;
    Vector<int> footfalls;
    Vector<WorldSound> heard;
    bool isSpanBuilt = false;

    std::optional<CanalPuzzle> missingSpan;
    PlayerForms puzzleForms;
    float shownFold = 0.f;
    bool isShownImpressed = false;
};
} // namespace MissingFigure
