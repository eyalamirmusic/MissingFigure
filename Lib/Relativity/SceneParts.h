#pragma once

#include "RelativityScene.h"

namespace MissingFigure
{
// The court's own run from 1001. These leave every object's low byte different too,
// which is all that Capture's ids pass shows.
constexpr auto firstGardenId = 101u;
constexpr auto addedGalleryId = 1102u;
constexpr auto firstFigureId = 2001u;
constexpr auto firstPropId = 2101u;

// How the print's own light falls on an object, over the tone it was built with.
// `facing` picks the faces turned within 45 degrees of it; zero is all of them.
struct ToneChange
{
    std::string_view object;
    Vec3 facing;
    float factor = 1.f;
};

const Vector<ToneChange>& toneChanges();

CourtLayout rightwardGallery();

// The court's own elements that the gardens replace.
bool isLeftOutOfCourt(std::string_view element);

Vector<RelativityFigure> relativityFigures(const Vector<RelativitySeat>& seats);
Vector<RelativityRoute> relativityRoutes();
} // namespace MissingFigure
