#pragma once

#include <Core/Frame.h>
#include <Reptiles/BodyBeads.h>

#include <optional>

namespace MissingFigure
{
// Where on the animals' round the visitor's ground is wide enough to step aside and
// let one of them by. Sites are in metres, places along the round in desk units.
struct PassingPlace
{
    // Under the round itself; nothing where only the animals can go.
    std::optional<Vec3> middle;

    // Clear of whoever goes by, to the right of the animals' way and to the left.
    Array<std::optional<Vec3>, 2> beside;

    bool isWide() const { return beside[0] || beside[1]; }
};

const PassingPlace& passingPlaceAt(double along);

// The least room, in desk units, to an animal that goes by there.
float roomToPasser(const BodyBeads& visitor, double along);

// In desk space. A person is a ball about the feet, a lizard a row of them.
BodyBeads visitorBeads(const Frame& visitor, float form);
} // namespace MissingFigure
