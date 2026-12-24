#include "CourtParts.h"

namespace MissingFigure
{
namespace
{
// Going down to the right for the player, with group B's stair cut beneath.
void addLeftFlight(CourtBuilder& builder)
{
    // Group B's steps hang a little low, or the two stairs would meet at a line.
    constexpr auto drop = 0.25f;

    auto outline = Outline {{0.f, 6.f}, {-2.f, 6.f}};

    for (auto step = 7; step >= 0; --step)
    {
        auto x = -10.f + (float) step;
        auto y = 14.f - (float) step;
        outline.add({x + 1.f, y});

        if (step > 0)
            outline.add({x, y});
    }

    outline.add({-10.f, 14.f});

    for (auto step = 0; step < 10; ++step)
    {
        auto x = -10.f + (float) step;
        auto y = 13.f - drop - (float) step;
        outline.add({x, y});
        outline.add({x + 1.f, y});
    }

    builder.beginElement("left flight");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.3f,
                         0.f,
                         outline,
                         {.all = 0.86f, .left = 0.8f, .down = 0.3f});
}

// The floor at the left flight's foot, and the three steps up behind the corner.
void addCornerLanding(CourtBuilder& builder)
{
    builder.beginElement("corner landing");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.3f,
                         0.f,
                         {// The study's last corner of group B's stair.
                          {0.f, 2.75f},
                          {0.f, courtFooting},
                          {10.2f, courtFooting},
                          {10.2f, 9.f},
                          {7.1f, 9.f},
                          {7.1f, 8.f},
                          {6.5f, 8.f},
                          {6.5f, 7.f},
                          {5.9f, 7.f},
                          {5.9f, 6.f},
                          {0.f, 6.f}},
                         {.all = 0.8f, .left = 0.55f});
}

// From the landing up to the corner, shut in by its dark side.
void addMiddleFlight(CourtBuilder& builder)
{
    constexpr auto rise = 6.f / 7.f;
    auto outline = Outline {{0.f, courtFooting}, {7.f, courtFooting}, {7.f, 0.f}};

    for (auto step = 6; step >= 0; --step)
    {
        auto z = (float) step;
        outline.add({z, 6.f - rise * (float) (step + 1)});

        if (step > 0)
            outline.add({z, 6.f - rise * (float) step});
    }

    builder.beginElement("middle flight");
    builder.addExtrusion(
        CourtAxis::X, 0.f, 5.f, outline, {.all = 0.86f, .left = 0.33f});
}

// Where the player begins.
void addNearFlight(CourtBuilder& builder)
{
    auto outline = Outline {{15.6f, courtFooting}, {15.6f, 0.f}, {0.f, 0.f}};

    for (auto step = 0; step < 8; ++step)
    {
        auto x = -(float) step;
        outline.add({x, x - 1.f});
        outline.add({x - 1.f, x - 1.f});
    }

    outline.add({-8.f, courtFooting});

    builder.beginElement("near flight");
    builder.addExtrusion(CourtAxis::Z,
                         7.f,
                         13.5f,
                         outline,
                         {.all = 0.86f, .left = 0.8f, .front = 0.81f});

    builder.beginElement("near landing");
    builder.addBox({5.f, courtFooting, 2.75f}, {10.2f, 0.f, 7.f}, {.all = 0.8f});
}

// Up to the right for the player; group C climbs the steps cut beneath.
void addRightFlight(CourtBuilder& builder)
{
    auto outline = Outline {{0.f, courtFooting}, {0.f, 9.f}};

    for (auto step = 0; step < 12; ++step)
    {
        auto z = 2.75f + (float) step;
        outline.add({z, 9.f + (float) step});
        outline.add({z, 10.f + (float) step});
    }

    outline.add({14.75f, 21.f});

    for (auto step = 12; step > 0; --step)
    {
        auto z = 2.75f + (float) step;
        outline.add({z, 7.f + (float) step});
        outline.add({z - 1.f, 7.f + (float) step});
    }

    outline.add({2.75f, courtFooting});

    builder.beginElement("right flight");
    builder.addExtrusion(
        CourtAxis::X,
        5.f,
        10.2f,
        outline,
        {.all = 0.86f, .left = 0.84f, .down = 0.2f, .front = 0.76f});

    // The landing's floor curves up into this wall to become group C's.
    constexpr auto inset = 0.1f;
    constexpr auto foot = recessWall + recessRadius;

    auto cove = Outline {{recessWall - inset, -inset}, {foot, -inset}};
    addArc(cove, {foot, recessRadius}, {recessRadius, recessRadius}, 270.f, 180.f, 14);
    cove.add({recessWall - inset, recessRadius});

    builder.addExtrusion(CourtAxis::X,
                         5.02f,
                         10.1f,
                         cove,
                         {.all = 0.8f, .left = 0.84f, .front = 0.76f});
}

// The treads low on the great arch run down the dark wall as ribs.
void addCurvedRibs(CourtBuilder& builder)
{
    builder.beginElement("curved ribs");

    for (auto rib = 0; rib < 4; ++rib)
    {
        auto z = 10.3f + (float) rib;
        auto top = 15.4f + (float) rib;
        auto foot = 11.6f + 0.35f * (float) rib;

        auto outline = Outline {};
        addArc(outline,
               {5.1f, foot},
               {4.6f, top - foot - 0.35f},
               90.f,
               0.f,
               14);
        outline.add({10.1f, foot});
        outline.add({10.1f, top + 0.4f});
        outline.add({5.1f, top + 0.4f});

        builder.addExtrusion(CourtAxis::Z,
                             z,
                             z + 0.42f,
                             outline,
                             {.all = 0.6f, .left = 0.8f, .down = 0.72f});
    }
}

// The bridge groups B and C share: one's treads are the other's risers. Its foot is
// taller for the first six steps, as drawn. The far edge of its underside is set so as
// to be seen as the print's one low arch.
void addTopFlight(CourtBuilder& builder)
{
    auto tones =
        FaceTones {.all = 0.5f, .left = 0.86f, .down = 0.07f, .front = 0.55f};

    constexpr auto soffit = 29.5f;
    constexpr auto splitX = 1.75f;
    constexpr auto splitZ = 4.75f;

    auto addSteps = [](Outline& outline, int first, int last)
    {
        for (auto step = first; step <= last; ++step)
        {
            auto x = -4.25f + (float) step;
            auto z = 2.f + (float) step;

            if (step > first)
                outline.add({x, z - 1.f});

            outline.add({x, z});
        }
    };

    auto tall = Outline {{-4.25f, -1.f}};
    addSteps(tall, 0, 5);
    tall.add({splitX, 7.f});
    tall.add({splitX, splitZ});
    tall.add({0.95f, 3.85f});
    tall.add({0.25f, 2.85f});
    tall.add({-0.35f, 1.75f});
    tall.add({-0.8f, 0.7f});
    tall.add({-1.05f, -0.35f});
    tall.add({-1.15f, -1.f});

    auto low = Outline {{splitX, splitZ}};
    addSteps(low, 6, 12);
    low.add({12.2f, 14.f});
    low.add({12.2f, 8.05f});
    low.add({9.1f, 7.95f});
    low.add({6.85f, 7.6f});
    low.add({4.7f, 6.85f});
    low.add({2.75f, 5.7f});

    builder.beginElement("top flight");
    builder.addExtrusion(CourtAxis::Y, soffit, 37.25f, tall, tones);
    builder.addExtrusion(CourtAxis::Y, soffit, 33.25f, low, tones);
}

// From the left landing up to the reader's floor, along the back wall.
void addReaderSteps(CourtBuilder& builder)
{
    auto outline = Outline {{-13.4f, 14.5f}, {-13.4f, 15.8125f}};

    for (auto step = 1; step < 4; ++step)
    {
        auto x = -13.4f + 0.85f * (float) step;
        outline.add({x, 15.f + 0.8125f * (float) step});
        outline.add({x, 15.f + 0.8125f * (float) (step + 1)});
    }

    outline.add({-8.f, readerFloor});
    outline.add({-8.f, 12.5f});
    outline.add({-9.f, 12.5f});
    outline.add({-9.f, 13.5f});
    outline.add({-10.f, 13.5f});
    outline.add({-10.f, 14.5f});

    builder.beginElement("reader's stair");
    builder.addExtrusion(CourtAxis::Z,
                         courtBackWall - 0.3f,
                         -4.3f,
                         outline,
                         {.all = 0.8f, .front = 0.5f});
}
} // namespace

void addCourtStairs(CourtBuilder& builder)
{
    addLeftFlight(builder);
    addCornerLanding(builder);
    addMiddleFlight(builder);
    addNearFlight(builder);
    addRightFlight(builder);
    addCurvedRibs(builder);
    addTopFlight(builder);
    addReaderSteps(builder);
}
} // namespace MissingFigure
