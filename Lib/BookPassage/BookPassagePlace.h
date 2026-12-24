#pragma once

#include "BookPassage.h"

#include <Play/PlayableSetup.h>
#include <World/NamedViews.h>

namespace MissingFigure
{
// The passage alone, on foot as a person all the way.
PlayableSetup bookPassageSetup();

// "book-passage", and "book-passage-walk", which walks by itself.
const Vector<NamedView>& bookpassageNamedViews();
} // namespace MissingFigure
