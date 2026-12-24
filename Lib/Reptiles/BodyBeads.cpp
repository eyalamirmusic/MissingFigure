#include "BodyBeads.h"

#include <algorithm>

namespace MissingFigure
{
float BodyBeads::gapTo(const BodyBeads& other) const
{
    // No bead is further than this from the third.
    constexpr auto longest = 2.2f;

    auto apart = distance(middles[2], other.middles[2]) - 2.f * longest;

    if (apart > 1.f)
        return apart;

    auto smallest = 1.e6f;

    for (auto one = 0; one < count; ++one)
        for (auto two = 0; two < count; ++two)
            smallest = std::min(smallest,
                                distance(middles[one], other.middles[two])
                                    - radii[one] - other.radii[two]);

    return smallest;
}
} // namespace MissingFigure
