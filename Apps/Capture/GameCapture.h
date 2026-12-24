#pragma once

#include "GameWalk.h"

namespace MissingFigure
{
struct GameCapture
{
    // Pictures at these seconds of the walk, in rising order. False when one could not
    // be rendered. With `isNumbered` they are written beside `output`, as "-000" on.
    bool write(const GameWalk& walk) const;

    Vector<float> times;
    int width = 0;
    int height = 0;
    eacp::FilePath output;
    bool isNumbered = false;

    // One more, "-map", of the map as it is at the last of them.
    bool hasMap = false;
};
} // namespace MissingFigure
