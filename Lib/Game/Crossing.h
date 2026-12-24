#pragma once

#include "Vestibule.h"

namespace MissingFigure
{
struct CrossingEnd
{
    // A WorldPlace's scene.
    std::string scene;

    // The exit or anchor of that scene the way begins at.
    std::string exit;
};

// Where one place leads into another, both ways, through a vestibule.
struct PlaceCrossing
{
    const CrossingEnd& at(Vestibule::End end) const
    {
        return end == Vestibule::End::Near ? from : to;
    }

    // The WorldPath it is on the map.
    std::string path;

    // The near end of the vestibule, and the far one.
    CrossingEnd from;
    CrossingEnd to;
    Vestibule vestibule;

    // Whether it can be walked yet. Until then neither scene opens its door.
    bool isActive = false;
};

const Vector<PlaceCrossing>& placeCrossings();

// One of them, which must be there.
const PlaceCrossing& placeCrossing(std::string_view path);
} // namespace MissingFigure
