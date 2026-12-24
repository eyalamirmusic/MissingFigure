#pragma once

#include <World/NamedViews.h>

#include <string_view>

namespace MissingFigure
{
// Every view that can be opened by name. The first is the one the app opens. Places
// are registered in this directory's CMakeLists.txt.
const Vector<NamedView>& namedViews();

// Null when there is none.
const NamedView* findNamedView(std::string_view name);
} // namespace MissingFigure
