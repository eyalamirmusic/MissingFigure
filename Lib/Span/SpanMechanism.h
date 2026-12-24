#pragma once

#include "SpanPanel.h"

namespace MissingFigure
{
enum class SpanState
{
    Untouched,

    // A lizard that fits is settling into the opening, and may still back out.
    Pressing,
    Folding,
    Built
};

struct SpanSave
{
    bool operator==(const SpanSave&) const = default;

    SpanState state = SpanState::Untouched;
    float progress = 0.f;
};

// Runs the panel through time.
class SpanMechanism
{
public:
    void setReducedMotion(bool shouldReduce) { isMotionReduced = shouldReduce; }

    // Starts only when the lizard fits and nothing has happened yet.
    bool beginPress(const SpanRegistration& registration);

    // Until the press completes.
    void retreat();

    // Folds a finished stair back up, or turns round a fold under way. Ends untouched.
    void reverse();

    void update(float seconds);

    // Finishes at once whatever is under way: a fold ends built, a reversal or an
    // unfinished press ends untouched.
    void settle();

    // A save made in the middle of anything comes back complete.
    SpanSave save() const { return {state(), foldProgress}; }
    void restore(const SpanSave& saved);

    SpanState state() const { return current; }

    // What every SpanPanel call takes.
    float fold() const { return foldProgress; }

    // How far the last daylight round the lizard has closed.
    float press() const { return pressProgress; }

    // The opening holds its black shape, with or without the lizard on it.
    bool isImpressed() const
    {
        return foldProgress > 0.f || current == SpanState::Built;
    }

    // The lizard rides the panel until it can peel off its own impression.
    bool isCarrying() const;

    static constexpr float pressSeconds = 0.6f;
    static constexpr float foldSeconds = 7.f;
    static constexpr float reducedFoldSeconds = 1.2f;

private:
    SpanState current = SpanState::Untouched;
    float pressProgress = 0.f;
    float foldProgress = 0.f;
    bool isUnfolding = false;
    bool isMotionReduced = false;
};
} // namespace MissingFigure
