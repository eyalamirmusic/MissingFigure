#pragma once

#include "PanelGround.h"

#include <Span/SpanMechanism.h>

namespace MissingFigure
{
enum class BridgePhase
{
    Idle,

    // At the opening from the front, where the tail falls wrong. Never leads on.
    Mismatched,

    // At the opening from the back, being drawn into place.
    Registering,

    // The last daylight is closing. Turning away still backs out.
    Pressing,

    // The impression is made, and the panel carries the lizard.
    Folding,
    Built
};

struct BridgeInput
{
    // Where the lizard is on the panel, after its walker moved this tick. Nothing
    // when the player is elsewhere or not a lizard.
    std::optional<PanelContact> contact;

    // What the walker was given: a direction in the world, up to 1 long.
    Vec3 wish;

    // Pressed this tick.
    bool isActionPressed = false;
};

struct BridgeSave
{
    bool operator==(const BridgeSave&) const = default;

    // From the moment the impression is made, so no fold is ever saved half way.
    bool isBuilt = false;
};

// The missing span as a puzzle: the lizard fits its opening from the back only, and
// pressing itself in folds the bridge out. The panel must outlive it.
class BridgePuzzle
{
public:
    explicit BridgePuzzle(const SpanPanel& panelToUse);

    void setReducedMotion(bool isReduced) { mechanism.setReducedMotion(isReduced); }

    // Once a tick, wherever the player is.
    void update(const BridgeInput& input, float seconds);

    BridgePhase phase() const { return current; }

    // What every SpanPanel mesh call takes.
    float fold() const { return mechanism.fold(); }
    bool isImpressed() const { return mechanism.isImpressed(); }

    // How far the daylight round the lizard has closed, 0 to 1. The front never gets
    // past SpanRegistration::closestMirrored.
    float notchClosed() const { return closed; }

    // While this is so the lizard is where contact() says, not where its walker went:
    // put the walker there after each update, or while carried just wait.
    bool isHolding() const { return held.has_value(); }

    // The panel is moving, or the lizard has yet to peel off it. No walking.
    bool isCarrying() const;

    // Only while holding.
    const PanelContact& contact() const { return *held; }

    // The held lizard in the world, forward its heading, at any point of the fold.
    Frame carriedFrame() const;

    // Any contact, held or not, as the panel is now.
    Frame frameOf(const PanelContact& contact) const;

    // True during the update that made the impression.
    bool wasJustPressed() const { return justPressed; }

    // The stair is finished under a lizard that should become a person, standing at
    // carriedFrame(). So it stays until finishPeeling().
    bool isReadyToPeel() const { return current == BridgePhase::Built && held; }
    void finishPeeling();

    BridgeSave save() const;

    // Straight to one end, holding nobody.
    void restore(const BridgeSave& saved);

    // How near the opening a lizard is drawn in, and how far off its heading.
    static constexpr float drawDistance = 0.2f;
    static constexpr float drawHeading = radians(60.f);

    // How long walking on into the opening takes to count as meant.
    static constexpr float pushSeconds = 0.2f;

    // Closed by registration alone; the press closes the rest.
    static constexpr float restingClosed = 0.88f;

private:
    enum class Push
    {
        None,
        Inward,
        Away
    };

    Push pushOf(const Vec3& wish) const;
    bool isWithinDraw(const PanelContact& contact) const;
    void approach(const BridgeInput& input);
    void holdOn(const BridgeInput& input, float seconds);
    void letGo();
    void drawIn(float seconds);
    void closeNotch(const std::optional<PanelContact>& contact, float seconds);
    SpanRegistration registrationOf(const PanelContact& contact) const;

    const SpanPanel* panel;
    PanelContact target;
    SpanMechanism mechanism;
    BridgePhase current = BridgePhase::Idle;
    std::optional<PanelContact> held;

    // After backing out, until the lizard leaves or heads in again.
    bool isLeftAlone = false;
    bool isPressWanted = false;
    bool justPressed = false;
    float pushedFor = 0.f;
    float closed = 0.f;
};
} // namespace MissingFigure
