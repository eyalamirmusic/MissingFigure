#include <Canal/CanalPuzzle.h>
#include <Figures/Curves.h>
#include <Forms/SurfaceLizard.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace PanelStepChecks
{
constexpr auto directions = 24;

Vec2 directionAt(int index)
{
    auto angle = twoPi * (float) index / (float) directions;
    return {std::sin(angle), std::cos(angle)};
}

// All over a patch, its edges and corners too.
Vector<Vec2> placesOn(const SurfacePatch& patch)
{
    constexpr auto across = 8;

    auto low = Vec2 {1.e6f, 1.e6f};
    auto high = Vec2 {-1.e6f, -1.e6f};

    for (auto index = 0; index < patch.edgeCount(-1); ++index)
    {
        const auto& corner = patch.edges[index].from;
        low = {std::min(low.x, corner.x), std::min(low.y, corner.y)};
        high = {std::max(high.x, corner.x), std::max(high.y, corner.y)};
    }

    auto result = Vector<Vec2> {};

    for (auto column = 0; column <= across; ++column)
        for (auto row = 0; row <= across; ++row)
            result.add(patch.clampedInside(
                {mix(low.x, high.x, (float) column / (float) across),
                 mix(low.y, high.y, (float) row / (float) across)}));

    return result;
}
} // namespace PanelStepChecks

using namespace PanelStepChecks;

auto panelLying = test("Game/lyingOnThePanelTakesFewLegs") = []
{
    // Far below where a way is given up.
    constexpr auto allowed = 24;

    auto network = canalGround(CanalSpan::Standing).network;
    auto lizard = SurfaceLizard {network, {}};
    auto most = 0;
    auto mostOn = std::string {};
    auto patches = 0;

    for (const auto& patch: network.patches())
    {
        if (!patch.id.starts_with("panel."))
            continue;

        ++patches;

        for (const auto& position: placesOn(patch))
            for (auto size: {CanalPuzzle::lizardScale, PlayerForms {}.lizardScale})
            {
                auto place =
                    Steering {network, {patch.id, position, {0.f, 1.f}}}.placeAt(
                        1.f);
                lizard.stand(place, size);

                for (auto index = 0; index < directions; ++index)
                    for (auto reach: {0.6f, 1.2f, 2.f})
                    {
                        auto legs = lizard.legsTo(place, directionAt(index) * reach);

                        if (legs > most)
                        {
                            most = legs;
                            mostOn = patch.id;
                        }
                    }
            }
    }

    std::printf("  at most %d legs, on %s\n", most, mostOn.c_str());
    check(patches > 0);
    check(most > 1);
    check(most <= allowed);
};
