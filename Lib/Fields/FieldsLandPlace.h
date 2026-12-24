#pragma once

#include <World/NamedViews.h>

namespace MissingFigure
{
// The land seen by a camera that turns its head, and slides ahead for inspection.
OwningPointer<Place> makeFieldsLandPlace(const CameraView& view);

// At eye height on the inner dike, looking north along the river.
CameraView fieldsDikeCamera(bool isNight);

// Over the ridge, as high as a bird flies here.
CameraView fieldsFlightCamera();

// Beside the fields that rise, and under them on the ridge, looking back south.
CameraView fieldsRisingCamera();
CameraView fieldsRidgeCamera();
} // namespace MissingFigure
