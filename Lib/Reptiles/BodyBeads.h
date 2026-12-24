#pragma once

#include <Core/Frame.h>

namespace MissingFigure
{
// The room one lizard takes up, as balls threaded along its back.
struct BodyBeads
{
    static constexpr auto count = 6;

    // `frameAt` gives the ground under the back this far ahead of the middle.
    template <typename FrameAt>
    static BodyBeads along(const FrameAt& frameAt)
    {
        constexpr auto ahead =
            Array<float, count> {1.15f, 0.62f, 0.1f, -0.45f, -1.05f, -1.6f};
        constexpr auto sizes =
            Array<float, count> {0.36f, 0.76f, 0.56f, 0.76f, 0.34f, 0.26f};

        auto result = BodyBeads {};

        for (auto index = 0; index < count; ++index)
        {
            auto frame = frameAt(ahead[index]);
            result.middles[index] = frame.pointAlong(0.f, 0.15f, 0.f);
            result.radii[index] = sizes[index];
        }

        return result;
    }

    // Between the two that come nearest; negative where they run into each other.
    float gapTo(const BodyBeads& other) const;

    Array<Vec3, count> middles;
    Array<float, count> radii;
};

// What two lizards on the desk always keep between them.
constexpr auto leastGap = 0.08f;

// What is enough for one to walk by another that has stepped aside for it.
constexpr auto roomToLetBy = 0.045f;
} // namespace MissingFigure
