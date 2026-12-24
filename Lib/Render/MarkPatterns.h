#pragma once

#include "ShaderParts.h"

namespace MissingFigure
{
// Where a fragment is among the marks. Lengths on the surface are metres; a unit is
// about a pixel of the picture, and the rates are metres to the unit.
struct MarkPlace
{
    // `turnX` and `turnY` are how the mark coordinates change over a unit.
    MarkPlace(const eacp::GPU::Float2& coordinates,
              const eacp::GPU::Float2& turnX,
              const eacp::GPU::Float2& turnY);

    MarkPlace turned(float radians) const;

    eacp::GPU::Float2 coordinates;
    eacp::GPU::Float2 turnX;
    eacp::GPU::Float2 turnY;

    eacp::GPU::Float alongRate;
    eacp::GPU::Float acrossRate;
};

// Each answers with 0 for ink to 1 for paper, and averages exactly `tone`. `breadth`
// is the face's, in metres: broad stone is laid in courses unless it is plain, and a
// narrow face is left to the grain.
eacp::GPU::Float lithographMarks(const MarkPlace& place,
                                 const eacp::GPU::Float& medium,
                                 const eacp::GPU::Float& breadth,
                                 const eacp::GPU::Float& tone);
eacp::GPU::Float woodcutMarks(const MarkPlace& place, const eacp::GPU::Float& tone);
} // namespace MissingFigure
