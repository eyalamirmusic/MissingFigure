#include "FixedTimestep.h"

#include <algorithm>

namespace MissingFigure
{
int FixedTimestep::advance(double elapsedSeconds)
{
    pending += std::clamp(elapsedSeconds, 0.0, longestFrame);

    auto steps = (int) (pending / secondsPerStep);
    pending = std::max(0.0, pending - steps * secondsPerStep);

    return steps;
}
} // namespace MissingFigure
