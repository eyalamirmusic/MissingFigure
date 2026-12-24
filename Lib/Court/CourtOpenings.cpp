#include "CourtParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto outside = -7.95f;

// An arch for group B: it stands on x = foot and rises toward -x. Gives (x, other).
Outline sidewaysArch(float from, float to, float foot, float crown)
{
    auto result = Outline {};

    for (const auto& corner: archOpening(from, to, -foot, -crown))
        result.add({-corner.y, corner.x});

    return result;
}

void addVoussoirs(CourtBuilder& builder)
{
    constexpr auto inner = 1.9f;
    constexpr auto outer = 2.6f;
    constexpr auto blocks = 9;
    auto centre = Vec2 {-7.425f, 0.375f};

    builder.beginElement("mill door stones");

    for (auto block = 0; block < blocks; ++block)
    {
        auto from = 90.f + 20.f * (float) block + 0.8f;
        auto to = from + 18.4f;
        auto outline = Outline {};
        addArc(outline, centre, {outer, outer}, from, to, 3);
        addArc(outline, centre, {inner, inner}, to, from, 3);

        builder.addExtrusion(CourtAxis::Z,
                             courtBackWall - 0.2f,
                             courtBackWall + 0.16f,
                             outline,
                             {.all = block % 2 == 0 ? 0.88f : 0.78f});
    }

    builder.addBox({-7.4f, 2.27f, courtBackWall - 0.2f},
                   {-0.5f, 2.97f, courtBackWall + 0.16f},
                   {.all = 0.84f});
}

void addBackWall(CourtBuilder& builder)
{
    auto barred = rectangle({-19.4f, -1.4f}, {-10.95f, 11.f});
    auto treeArch = treeArchOpening();
    auto upperArch = sidewaysArch(25.1f, 33.f, -11.75f, -18.6f);
    auto millDoor = sidewaysArch(-1.5f, 2.25f, -0.5f, -9.3f);
    auto lowDoor = rectangle({-7.2f, courtGround}, {-2.2f, -2.6f});
    auto farWindow = archOpening(-31.f, -27.f, 18.5f, 25.f);

    builder.beginElement("back wall");
    builder.addExtrusion(
        CourtAxis::Z,
        outside,
        courtBackWall,
        rectangle({-35.5f, courtFooting}, {10.2f, 36.2f}),
        {.all = 0.6f, .left = 0.7f, .down = 0.35f, .front = 0.9f},
        {barred, treeArch, upperArch, millDoor, lowDoor, farWindow});

    addVoussoirs(builder);

    builder.beginElement("window bars");

    for (auto x: {-13.1f, -15.2f, -17.3f})
        builder.addTube(
            {{x, -1.6f, -7.2f}, {x, 11.2f, -7.2f}}, 0.17f, 0.5f);

    for (auto y: {3.2f, 7.7f})
        builder.addTube(
            {{-19.6f, y, -7.2f}, {-10.8f, y, -7.2f}}, 0.17f, 0.5f);

    auto dark = FaceTones {.all = 0.2f, .up = 0.35f};

    builder.beginElement("barred room");
    builder.addExtrusion(CourtAxis::Z,
                         -13.f,
                         outside,
                         rectangle({-21.5f, -3.5f}, {-9.9f, 13.f}),
                         dark,
                         {rectangle({-20.5f, -2.5f}, {-10.9f, 12.f})});
    builder.addBox({-21.5f, -3.5f, -14.f}, {-9.9f, 13.f, -13.f}, dark);

    builder.beginElement("mill passage");
    builder.addExtrusion(CourtAxis::Z,
                         -17.f,
                         outside,
                         rectangle({-10.8f, -10.f}, {1.f, 4.f}),
                         dark,
                         {rectangle({-9.5f, courtGround}, {-0.5f, 2.6f})});
    builder.addBox({-10.8f, -10.f, -18.f}, {1.f, 4.f, -17.f}, dark);

    builder.beginElement("sill terrace");
    builder.addBox({-9.5f, 23.f, -13.f}, {-8.6f, 35.5f, outside}, {.all = 0.86f});
}

// The left landing on its arcade.
void addLeftLanding(CourtBuilder& builder)
{
    auto vaults = [](float highest, bool hasCurb)
    {
        auto outline = Outline {{-10.f, 13.05f}, {-10.f, 15.f}};

        if (hasCurb)
            outline.add({{-11.2f, 15.f}, {-11.2f, 15.8f}, {-35.f, 15.8f}});
        else
            outline.add({-35.f, 15.f});

        outline.add({{-35.f, courtFooting}, {-32.6f, courtFooting}});

        addArc(outline,
               {-26.2f, 9.5f},
               {6.4f, std::min(5.4f, highest - 9.5f)},
               180.f,
               0.f,
               24);

        outline.add({{-19.8f, courtFooting}, {-17.6f, courtFooting}});

        for (const auto& corner: Outline {{-17.6f, 9.5f},
                                          {-17.45f, 11.2f},
                                          {-17.1f, 12.4f},
                                          {-16.5f, 13.35f},
                                          {-15.8f, 14.35f},
                                          {-15.1f, 15.f},
                                          {-14.3f, 15.2f},
                                          {-13.4f, 15.05f},
                                          {-12.5f, 14.6f},
                                          {-11.7f, 13.9f},
                                          {-10.9f, 13.05f}})
            outline.add({corner.x, std::min(corner.y, highest)});

        return outline;
    };

    auto tones =
        FaceTones {.all = 0.6f, .down = 0.2f, .up = 0.82f, .front = 0.74f};

    builder.beginElement("left landing");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.3f,
                         -0.35f,
                         vaults(14.3f, false),
                         tones);
    builder.addExtrusion(CourtAxis::Z, -0.35f, 0.f, vaults(15.2f, true), tones);
}

// The top flight stands 1.5 above the ceiling, in a pocket cut round it.
void addCeiling(CourtBuilder& builder)
{
    // The study's crown, x = -17.8, does not project to where it measured it; an
    // arch reaching nearly to the back wall does, and brings the couple into sight.
    constexpr auto wall = -6.2f;
    constexpr auto far = 5.2f;
    constexpr auto sill = -10.7f;
    constexpr auto springing = -14.2f;
    constexpr auto crown = -18.65f;

    auto upperArch = Outline {{sill, wall}, {sill, far}};
    addArc(upperArch,
           {springing, (wall + far) * 0.5f},
           {springing - crown, (far - wall) * 0.5f},
           90.f,
           270.f,
           32);

    auto tones =
        FaceTones {.all = 0.6f, .left = 0.8f, .down = 0.38f, .up = 0.7f};

    builder.beginElement("ceiling");
    builder.addExtrusion(CourtAxis::Y,
                         courtCeiling,
                         36.5f,
                         {{-35.5f, -8.05f},
                          {17.f, -8.05f},
                          {17.f, 24.f},
                          {4.5f, 24.f},
                          {4.5f, 8.1f},
                          {1.8f, 8.1f},
                          {1.8f, 0.05f},
                          {-3.2f, 0.05f},
                          {-3.2f, -0.7f},
                          {-5.6f, -0.7f},
                          {-5.6f, 4.f},
                          {0.3f, 9.9f},
                          {0.75f, 9.9f},
                          {0.75f, 11.87f},
                          {-35.5f, 11.87f}},
                         tones,
                         {upperArch});

    auto rim = Outline {{-6.4f, -1.4f},
                        {2.6f, -1.4f},
                        {2.6f, 10.7f},
                        {0.f, 10.7f},
                        {-6.4f, 4.3f}};

    builder.beginElement("ceiling pocket");
    builder.addExtrusion(CourtAxis::Y,
                         36.45f,
                         38.f,
                         rim,
                         {.all = 0.3f, .down = 0.38f},
                         {{{-5.6f, -0.7f},
                           {1.8f, -0.7f},
                           {1.8f, 9.9f},
                           {0.3f, 9.9f},
                           {-5.6f, 4.f}}});
    builder.addExtrusion(
        CourtAxis::Y, 38.f, 38.6f, rim, {.all = 0.6f, .down = 0.2f});

    builder.beginElement("couple's floor");
    builder.addBox({-10.25f, 36.45f, -8.05f},
                   {-9.3f, 52.f, 6.2f},
                   {.all = 0.7f, .left = 0.88f});
    builder.addBox({-19.5f, 36.45f, -9.f}, {-9.3f, 52.f, -8.05f}, {.all = 0.86f});
}

// Seen through the gap in the ceiling: a row of arches and group B's railing.
void addColonnade(CourtBuilder& builder)
{
    auto bays = Vector<Outline> {};

    for (auto bay = 0; bay < 5; ++bay)
    {
        auto middle = 0.55f - 4.28f * (float) bay;
        bays.add(archOpening(middle - 1.6f, middle + 1.6f, 36.9f, 40.6f));
    }

    auto pale = FaceTones {.all = 0.8f, .down = 0.6f, .front = 0.84f};

    builder.beginElement("colonnade");
    builder.addExtrusion(CourtAxis::Z,
                         10.75f,
                         11.87f,
                         rectangle({-19.f, 36.45f}, {2.6f, 42.f}),
                         pale,
                         bays);

    builder.beginElement("colonnade rail");

    for (auto z: {8.5f, 13.1f, 18.1f, 23.f})
        builder.addTurned({4.6f, 36.1f, z},
                          {-1.f, 0.f, 0.f},
                          {{0.f, 0.f},
                           {0.26f, 0.f},
                           {0.26f, 0.5f},
                           {0.17f, 0.7f},
                           {0.17f, 3.f},
                           {0.27f, 3.15f},
                           {0.f, 4.1f}},
                          0.35f);

    for (auto x: {1.7f, 3.1f})
        builder.addTube({{x, 36.1f, 8.4f}, {x, 36.1f, 23.4f}}, 0.09f, 0.35f);
}
} // namespace

void addCourtOpenings(CourtBuilder& builder)
{
    addBackWall(builder);
    addLeftLanding(builder);
    addCeiling(builder);
    addColonnade(builder);
}
} // namespace MissingFigure
