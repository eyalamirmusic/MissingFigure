#pragma once

#include "SpanSounds.h"

#include <BridgePuzzle/BridgePuzzle.h>
#include <Play/GuidedWalk.h>

#include <functional>
#include <memory>

namespace MissingFigure
{
enum class CanalSpan
{
    // With the panel to be walked on by a lizard.
    Standing,

    // The same ground, but the camera already keeps out of where the stair will be:
    // the panel with the lizard on it stays above that throughout.
    Folding,
    Built
};

// The canal's own ground, obstacles and new routes for its people.
GroundChange canalGround(CanalSpan span);

// The missing span as a PlayablePlace plays it: becoming a lizard on the pier, trying
// the opening, riding the fold and walking off it. For any place with the canal in it,
// in the canal's coordinates.
class CanalPuzzle
{
public:
    // The place's own ground. That of Standing must hold what canalGround() has, and
    // must not number its patches otherwise than that of Folding.
    using Grounds = std::function<GroundChange(CanalSpan)>;

    explicit CanalPuzzle(Grounds groundsToUse = canalGround);

    // Before the place is made: its ground, its obstacles and the player's forms.
    void prepare(PlayableSetup& setup) const;

    // Before each step of the place, with the same input.
    void step(PlayablePlace& place, const PlayerInput& input, float seconds);

    // What to draw the panel with; `blend` as for the place.
    float fold(float blend) const;
    bool isImpressed() const { return puzzle.isImpressed(); }

    BridgePhase phase() const { return puzzle.phase(); }

    // Everyone can walk over it.
    bool isBuilt() const { return *hasStair; }

    // The panel has the player, who can neither walk nor be put elsewhere.
    bool isCarrying() const { return puzzle.isCarrying(); }

    // From the moment of the press on.
    BridgeSave save() const { return puzzle.save(); }

    // The span was built some other way, with the place on its new ground already.
    void finish(PlayablePlace& place);

    void setReducedMotion(bool isReduced)
    {
        puzzle.setReducedMotion(isReduced);
        sounds.setReducedMotion(isReduced);
    }

    // Since the last call.
    Vector<WorldSound> takeSounds() { return sounds.take(); }

    // As long as the opening, near enough.
    static constexpr float lizardScale = 0.21f;

    // Of walking on the new stair, once off the print, to be a person again. What is
    // left of it from there is too short for the usual change.
    static constexpr float metresToStandUp = 0.9f;

private:
    void hold(PlayablePlace& place) const;

    Grounds grounds;
    PanelGround panelGround;
    BridgePuzzle puzzle;
    SpanSounds sounds;
    float foldBefore = 0.f;
    bool wasActionHeld = false;
    bool isOpenToView = false;

    // Shared with the fields that the player asks what to be.
    std::shared_ptr<bool> hasStair;
};

// Plays it from the pier to the far stair: first from the front, where it does not
// fit, then over the top, with a single press.
class CanalPuzzleWalk
{
public:
    CanalPuzzleWalk();

    PlayerInput
        next(const PlayablePlace& place, const CanalPuzzle& puzzle, float seconds);
    bool isDone() const { return stage == Stage::Done; }

    // Where it still is on the front, however long it pushes.
    bool isTryingFront() const { return stage == Stage::TryFront; }

private:
    enum class Stage
    {
        ToFront,
        ClimbFront,
        TryFront,
        LeaveFront,
        ToBack,
        Enter,
        Ride,
        Leave,
        Done
    };

    void goOn(Stage next);

    GuidedWalk toFront;
    PanelGround panelGround;
    GuidedWalk away;
    Stage stage = Stage::ToFront;
    float sinceStage = 0.f;
};
} // namespace MissingFigure
