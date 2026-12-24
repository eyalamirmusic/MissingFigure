#pragma once

#include <BridgePuzzle/BridgePuzzle.h>
#include <World/WorldSound.h>

namespace MissingFigure
{
// What is heard of the missing span as it is played, in the canal's coordinates. Every
// sound belongs to a moment of the puzzle or to a point of the fold, so neither the
// length of a tick nor that of the fold changes their order.
class SpanSounds
{
public:
    // A short fold has fewer.
    void setReducedMotion(bool isReduced) { isMotionReduced = isReduced; }

    // After each update of the puzzle, with the fold as it was before that.
    void follow(const BridgePuzzle& puzzle, float foldBefore);

    // What was heard since the last call.
    Vector<WorldSound> take();

private:
    void addAttempt(const BridgePuzzle& puzzle);
    void addFold(float before, float now);

    Vector<WorldSound> heard;
    BridgePhase phaseBefore = BridgePhase::Idle;

    // Until the lizard is out of the notch again. A game may go on with it in there,
    // which is no new attempt.
    bool isAttemptHeard = true;
    bool isMotionReduced = false;
};
} // namespace MissingFigure
