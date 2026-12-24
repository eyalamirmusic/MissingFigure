#pragma once

#include "FieldsInk.h"

namespace MissingFigure
{
// A path over the ground that never crosses itself: whatever it goes round is left
// out of it as it is closed.
class SkyPath
{
public:
    void add(const Vec2& place);
    void clear() { places.clear(); }

    const Vector<Vec2>& points() const { return places; }

private:
    Vector<Vec2> places;
};

// The piece of sky between a path out and one back from where it ends. They meet where
// the second first comes to the first, or else at the start of it. Counter-clockwise
// from above, never touching itself; empty if there is nothing between them.
GroundOutline skyBetween(const SkyPath& out, const SkyPath& back);
} // namespace MissingFigure
