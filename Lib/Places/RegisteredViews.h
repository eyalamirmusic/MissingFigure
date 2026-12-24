#pragma once

#include <World/NamedViews.h>

namespace MissingFigure
{
// Every registered place's views, in order. For PlaceRegistry.cpp: use namedViews().
Vector<NamedView> collectRegisteredViews();
} // namespace MissingFigure
