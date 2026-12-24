#pragma once

namespace MissingFigure
{
// Turns uneven frame times into whole simulation steps.
class FixedTimestep
{
public:
    // How many steps to run now. A long stall is dropped, not caught up on.
    int advance(double elapsedSeconds);

    // How far the picture is from the last step but one to the last, 0 to 1.
    float blend() const { return (float) (pending / secondsPerStep); }

    static constexpr double secondsPerStep = 1.0 / 120.0;
    static constexpr double longestFrame = 0.1;

private:
    double pending = 0.0;
};
} // namespace MissingFigure
