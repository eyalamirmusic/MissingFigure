#pragma once

#include <World/NamedViews.h>

namespace MissingFigure
{
// "fields-tiles": the whole change from fields to birds laid flat on paper, seen
// from straight above, a stage to a row. Looking slides the paper.
//
// "fields": the land of the print, still empty of birds, from the print's own eye.
// "fields-dike", "fields-dike-night" and "fields-flight" look at it from where a
// player will be.
const Vector<NamedView>& fieldsNamedViews();
} // namespace MissingFigure
