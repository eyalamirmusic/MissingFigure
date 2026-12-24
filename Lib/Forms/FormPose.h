#pragma once

#include <Figures/Figure.h>
#include <Lizard/LizardEmergence.h>

namespace MissingFigure
{
template <typename Value>
using PerFormLimb = Array<Value, lizardLimbCount>;

struct FormFoot
{
    // On the sole, up the ground's up, forward along the toes.
    Frame placement;

    // 0: still a hand that swings or a shoe that walks. 1: this foot.
    float grip = 0.f;
};

// The person on the way down to all fours. `stage` runs 0 to 1; `size` is that of
// the person beside their own, and the feet are in the walked frame.
FigurePose poseOnTheWayDown(const FigureSkeleton& skeleton,
                            const FigurePose& walk,
                            const PerFormLimb<FormFoot>& feet,
                            float stage,
                            float size);
} // namespace MissingFigure
