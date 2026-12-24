#pragma once

#include "CanalLayout.h"

#include <World/NamedViews.h>

namespace MissingFigure
{
// The empty passage seen by a still camera that can only turn its head. Only the
// mill's wheel moves, and the garden's bird if it is to leave.
OwningPointer<Place>
    makeCanalPlace(const CameraView& view, bool spanBuilt, bool birdLeaves = false);

// On foot: "canal" and, with the span built, "canal-walk-built"; "canal-tour",
// "canal-tour-built" and "canal-garden" walk by themselves. "canal-bird-leaving" and
// "canal-bird-away" follow the garden's bird from the start. Still pictures:
// "canal-towpath", "canal-ledge", "canal-far-stair", "canal-quay" and, with the span
// built, "canal-below", "canal-built" and "canal-birds".
const Vector<NamedView>& canalNamedViews();
} // namespace MissingFigure
