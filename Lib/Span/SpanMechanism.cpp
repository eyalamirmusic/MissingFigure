#include "SpanMechanism.h"

#include <algorithm>

namespace MissingFigure
{
bool SpanMechanism::beginPress(const SpanRegistration& registration)
{
    if (current != SpanState::Untouched || !registration.fits)
        return false;

    current = SpanState::Pressing;
    pressProgress = 0.f;
    return true;
}

void SpanMechanism::retreat()
{
    if (current == SpanState::Pressing)
        restore({});
}

void SpanMechanism::reverse()
{
    if (current == SpanState::Folding)
        isUnfolding = !isUnfolding;

    if (current == SpanState::Built)
    {
        current = SpanState::Folding;
        isUnfolding = true;
    }
}

void SpanMechanism::update(float seconds)
{
    if (current == SpanState::Pressing)
    {
        pressProgress = std::min(1.f, pressProgress + seconds / pressSeconds);

        if (pressProgress >= 1.f)
            current = SpanState::Folding;

        return;
    }

    if (current != SpanState::Folding)
        return;

    auto length = isMotionReduced ? reducedFoldSeconds : foldSeconds;
    auto change = (isUnfolding ? -seconds : seconds) / length;
    foldProgress = std::clamp(foldProgress + change, 0.f, 1.f);

    if (isUnfolding ? foldProgress <= 0.f : foldProgress >= 1.f)
        settle();
}

void SpanMechanism::settle()
{
    auto endsBuilt = current == SpanState::Built
                     || (current == SpanState::Folding && !isUnfolding);

    current = endsBuilt ? SpanState::Built : SpanState::Untouched;
    foldProgress = endsBuilt ? 1.f : 0.f;
    pressProgress = foldProgress;
    isUnfolding = false;
}

void SpanMechanism::restore(const SpanSave& saved)
{
    current = saved.state;
    isUnfolding = false;
    settle();
}

bool SpanMechanism::isCarrying() const
{
    return current == SpanState::Pressing
           || (current == SpanState::Folding && !isUnfolding);
}
} // namespace MissingFigure
