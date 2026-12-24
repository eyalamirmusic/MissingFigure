#include "SpanSounds.h"

#include "CanalLayout.h"

#include <utility>

namespace MissingFigure
{
namespace
{
using Audio::SoundKind;

constexpr auto attemptGain = 0.4f;
constexpr auto layingInGain = 0.35f;
constexpr auto printGain = 0.9f;
constexpr auto landingGain = 0.6f;

// How far the notch closes on a lizard that does not fit, and opens to let it try
// again.
constexpr auto attemptClosed = SpanRegistration::closestMirrored - 0.05f;
constexpr auto attemptOpened = SpanRegistration::closestMirrored - 0.2f;

struct FoldCue
{
    // The fold's progress.
    float at = 0.f;
    SoundKind kind = SoundKind::PanelCreak;

    // Along the sheet, from the hinge at 0 to the far edge at 1.
    float along = 0.f;
    float gain = 0.f;
    float variation = 0.f;
    bool isInShortFold = false;
};

// As SpanSurface folds: the crease is inked, the panel leans out on its hinge, and the
// rows settle into treads.
constexpr FoldCue foldCues[] = {
    {0.03f, SoundKind::InkStroke, 0.55f, 0.8f, -0.2f, false},
    {0.07f, SoundKind::InkStroke, 0.7f, 0.7f, 0.f, true},
    {0.11f, SoundKind::InkStroke, 0.85f, 0.6f, 0.2f, false},
    {0.14f, SoundKind::PanelCreak, 0.f, 0.6f, -0.6f, false},
    {0.23f, SoundKind::PanelCreak, 0.f, 0.7f, -0.3f, true},
    {0.33f, SoundKind::PanelCreak, 0.f, 0.6f, -0.7f, false},
    {0.43f, SoundKind::PanelCreak, 0.f, 0.5f, -0.4f, false},
    {0.54f, SoundKind::StoneSettle, 0.2f, 0.2f, 0.5f, false},
    {0.64f, SoundKind::StoneSettle, 0.4f, 0.2f, 0.6f, true},
    {0.74f, SoundKind::StoneSettle, 0.6f, 0.2f, 0.7f, false},
    {0.84f, SoundKind::StoneSettle, 0.8f, 0.2f, 0.8f, false}};

Vec3 placeOnSheet(float along, float fold)
{
    const auto& panel = canalSpanPanel();
    const auto& plan = panel.plan();
    auto middle = plan.width * 0.5f;
    auto v = along * plan.sheetLength();
    return panel.frameAt(SheetFace::Back, middle, v, fold).position;
}
} // namespace

void SpanSounds::follow(const BridgePuzzle& puzzle, float foldBefore)
{
    auto phase = puzzle.phase();
    auto before = std::exchange(phaseBefore, phase);

    addAttempt(puzzle);

    if (phase == BridgePhase::Pressing && before != phase)
        heard.add({.kind = SoundKind::PageRustle,
                   .position = puzzle.carriedFrame().position,
                   .gain = layingInGain,
                   .variation = -0.4f});

    if (puzzle.wasJustPressed())
        heard.add({.kind = SoundKind::PaperPress,
                   .position = puzzle.carriedFrame().position,
                   .gain = printGain});

    addFold(foldBefore, puzzle.fold());

    if (phase == BridgePhase::Built && before == BridgePhase::Folding)
        heard.add({.kind = SoundKind::StoneSettle,
                   .position = placeOnSheet(1.f, 1.f),
                   .gain = landingGain,
                   .variation = -0.2f});
}

// The touch of the press, but quieter, and with no ink after it.
void SpanSounds::addAttempt(const BridgePuzzle& puzzle)
{
    auto closed = puzzle.notchClosed();

    if (closed < attemptOpened && !puzzle.isHolding())
        isAttemptHeard = false;

    if (isAttemptHeard || closed < attemptClosed || !puzzle.isHolding()
        || puzzle.phase() != BridgePhase::Mismatched)
        return;

    isAttemptHeard = true;
    heard.add({.kind = SoundKind::PaperPress,
               .position = puzzle.carriedFrame().position,
               .gain = attemptGain,
               .variation = 0.6f});
}

void SpanSounds::addFold(float before, float now)
{
    for (const auto& cue: foldCues)
        if (before < cue.at && cue.at <= now
            && (cue.isInShortFold || !isMotionReduced))
            heard.add({.kind = cue.kind,
                       .position = placeOnSheet(cue.along, now),
                       .gain = cue.gain,
                       .variation = cue.variation});
}

Vector<WorldSound> SpanSounds::take()
{
    return std::exchange(heard, {});
}
} // namespace MissingFigure
