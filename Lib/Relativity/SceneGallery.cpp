#include "SceneParts.h"

#include <Court/CourtBuilder.h>

namespace MissingFigure
{
// Group B's way from the cloister to the shared stair, which Lib/Court leaves in the
// air. It climbs behind the tower, where the print cannot see it, and comes down to
// the stair's foot in the shade under the ceiling.
CourtLayout rightwardGallery()
{
    constexpr auto rail = 0.3f;

    auto pale = FaceTones {.all = 0.6f, .left = 0.8f, .down = 0.4f, .up = 0.8f};
    auto stair = FaceTones {.all = 0.6f, .left = 0.86f, .down = 0.5f};

    auto layout = CourtLayout {};
    auto builder = CourtBuilder {layout};
    builder.beginElement("rightward gallery");

    // Up over the coping, then the pier.
    builder.addBox({15.125f, 13.f, 34.9f}, {15.5f, 13.5f, 39.f}, pale);
    builder.addBox({14.9f, 13.5f, 34.9f}, {15.5f, 14.f, 39.f}, pale);
    builder.addBox({14.9f, 14.6f, 34.9f}, {16.9f, 37.f, 39.f}, pale);

    // Four steps up from it and along the tower's roof.
    auto roof = Outline {{16.9f, 24.f}, {11.8f, 24.f}, {11.8f, 32.05f}};

    for (auto step = 2; step >= 0; --step)
    {
        auto x = 14.9f - 0.775f * (float) (step + 1);
        auto z = 34.9f - 0.95f * (float) step;
        roof.add({x, z - 0.95f});
        roof.add({x, z});
    }

    roof.add({16.9f, 34.9f});
    builder.addExtrusion(CourtAxis::Y, 33.5f, 37.f, roof, pale);

    // Under the ceiling, from the upper wall's face to the shared stair's foot.
    builder.addExtrusion(CourtAxis::Y,
                         33.45f,
                         35.7f,
                         {{7.75f, 14.f},
                          {10.f, 14.f},
                          {10.f, 14.75f},
                          {11.8f, 14.75f},
                          {11.8f, 18.f},
                          {10.7875f, 18.f},
                          {10.7875f, 17.f},
                          {9.775f, 17.f},
                          {9.775f, 16.f},
                          {8.7625f, 16.f},
                          {8.7625f, 15.f},
                          {7.75f, 15.f}},
                         stair);
    builder.addBox({7.75f, 33.25f, 13.f}, {10.f, 35.7f, 14.f}, stair);

    builder.beginElement("rightward gallery rail");
    builder.addBalustrade({{11.9f, 14.8f, 38.8f},
                           {11.9f, 36.8f, 38.8f},
                           {11.9f, 36.8f, 35.f},
                           {8.8f, 36.8f, 31.2f},
                           {8.8f, 36.8f, 24.3f}},
                          {{14.9f, 14.8f, 38.8f},
                           {14.9f, 36.8f, 38.8f},
                           {14.9f, 36.8f, 35.f},
                           {11.8f, 36.8f, 31.2f},
                           {11.8f, 36.8f, 24.3f}},
                          1.6f,
                          rail);
    return layout;
}
} // namespace MissingFigure
