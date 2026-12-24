#pragma once

#include "Place.h"

#include <functional>
#include <string>

namespace MissingFigure
{
// A place opened with its camera already set, for captures and for the app. The list
// of them all is in <Places/PlaceRegistry.h>.
struct NamedView
{
    std::string name;
    std::string description;
    std::function<OwningPointer<Place>()> open;
};

// The stair study's own.
const Vector<NamedView>& stairStudyNamedViews();
} // namespace MissingFigure
