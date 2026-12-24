#include "CourtParts.h"

namespace MissingFigure
{
namespace
{
const auto plain =
    FaceTones {.all = 0.9f, .down = 0.45f, .up = 0.78f, .front = 0.8f};

// The wall between the court and the garden, with group C's opening in it.
void addGardenWall(CourtBuilder& builder)
{
    auto garden = Outline {{12.45f, 3.25f},
                           {12.45f, 17.1f},
                           {18.6f, 17.1f},
                           {19.5f, 15.6f},
                           {20.f, 13.4f},
                           {20.2f, 11.4f},
                           {20.2f, 9.2f},
                           {20.f, 7.1f},
                           {19.5f, 5.f},
                           {18.4f, 3.25f}};

    builder.beginElement("garden wall");
    builder.addExtrusion(CourtAxis::X,
                         15.5f,
                         16.5f,
                         {{12.4f, courtFooting},
                          {53.5f, courtFooting},
                          {53.5f, 14.f},
                          {34.f, 14.f},
                          {34.f, 20.5f},
                          {12.4f, 20.5f}},
                         {.all = 0.7f, .left = 0.24f, .up = 0.8f},
                         {garden, rectangle({16.2f, courtGround}, {19.2f, -2.4f})});

    // Pale again below the opening.
    builder.beginElement("garden wall foot");
    builder.addExtrusion(CourtAxis::X,
                         15.3f,
                         15.5f,
                         rectangle({13.4f, courtFooting}, {24.4f, 2.8f}),
                         {.all = 0.88f},
                         {rectangle({16.2f, courtGround}, {19.2f, -2.4f})});

    // Paler beyond the tower, where the court is open to the light.
    builder.beginElement("cloister wall");
    builder.addBox({15.35f, courtFooting, 34.f}, {15.5f, 14.f, 53.5f}, plain);
}

// Group C's ground, its boundary walls, and the player's path along the edge.
void addGarden(CourtBuilder& builder)
{
    builder.beginElement("garden ground");
    builder.addBox({16.5f, 3.25f, 11.5f}, {31.f, 17.25f, 12.5f}, {.all = 1.f});

    // On under the boundary wall, at the back of the path's landing.
    builder.addBox({31.f, 3.25f, 11.5f}, {35.5f, 9.3f, 12.5f}, {.all = 1.f});

    builder.beginElement("garden boundary");
    builder.addBox({16.5f, 17.25f, 11.f}, {32.f, 18.25f, 13.4f}, {.all = 0.97f});
    builder.addBox({31.f, 9.3f, 11.f}, {32.f, 17.25f, 13.4f}, {.all = 0.97f});

    builder.beginElement("garden path");
    builder.addBox({16.5f, courtFooting, 11.f}, {35.5f, 3.25f, 15.5f}, plain);
    builder.addBox({32.f, courtFooting, 15.5f}, {35.5f, 3.25f, 19.5f}, plain);

    constexpr auto rise = 12.25f / 12.f;
    auto steps = Outline {{32.f, courtFooting}, {20.f, courtFooting}};

    for (auto step = 0; step < 12; ++step)
    {
        auto x = 20.f + (float) step;
        steps.add({x, courtGround + rise * (float) (step + 1)});

        if (step < 11)
            steps.add({x + 1.f, courtGround + rise * (float) (step + 1)});
    }

    steps.add({32.f, 3.25f});

    builder.beginElement("garden stair");
    builder.addExtrusion(
        CourtAxis::Z, 15.5f, 19.5f, steps, {.all = 0.84f, .left = 0.8f});
    builder.addBox({16.5f, -10.f, 15.5f}, {20.5f, courtGround, 19.5f}, plain);

    builder.beginElement("garden retaining wall");
    builder.addExtrusion(CourtAxis::Z,
                         19.5f,
                         20.5f,
                         {{16.5f, -10.f},
                          {36.5f, -10.f},
                          {36.5f, 7.f},
                          {30.5f, 7.f},
                          {18.f, -4.f},
                          {16.5f, -4.f}},
                         plain);
    builder.addBox({35.5f, -10.f, 11.f}, {36.5f, 7.f, 19.5f}, plain);
}

// The court closes behind the reader of the picture with two arcaded walls.
void addNearWalls(CourtBuilder& builder)
{
    builder.beginElement("court floor");
    builder.addBox({-35.5f, -10.f, -8.f}, {16.5f, courtGround, 53.5f}, plain);

    builder.beginElement("west wall");
    builder.addExtrusion(CourtAxis::X,
                         -35.5f,
                         -34.f,
                         {{-7.95f, courtFooting},
                          {53.5f, courtFooting},
                          {53.5f, 14.f},
                          {11.87f, 14.f},
                          {11.87f, 35.8f},
                          {-7.95f, 35.8f}},
                         plain,
                         {archOpening(-5.f, -1.f, 18.f, 25.f),
                          archOpening(16.f, 22.f, -3.f, 9.f),
                          archOpening(27.f, 33.f, -3.f, 9.f),
                          archOpening(38.f, 44.f, -3.f, 9.f)});

    builder.beginElement("south wall");
    builder.addExtrusion(CourtAxis::Z,
                         52.f,
                         53.5f,
                         rectangle({-34.f, courtFooting}, {15.35f, 14.f}),
                         plain,
                         {archOpening(-29.f, -23.f, -3.f, 9.f),
                          archOpening(-18.f, -12.f, -3.f, 9.f),
                          archOpening(-7.f, -1.f, -3.f, 9.f)});

    builder.beginElement("wall coping");
    builder.addBox({-35.9f, 14.f, 11.87f}, {-33.6f, 14.6f, 53.9f}, plain);
    builder.addBox({-33.6f, 14.f, 51.6f}, {14.9f, 14.6f, 53.9f}, plain);
    builder.addBox({14.9f, 14.f, 34.f}, {16.9f, 14.6f, 53.9f}, plain);
}

// The court's floor curves up to become group B's.
void addCove(CourtBuilder& builder)
{
    auto outline = Outline {{15.45f, courtFooting}, {9.35f, courtFooting}};
    addArc(outline, {9.35f, -3.f}, {6.f, 6.f}, -90.f, 0.f, 18);
    outline.add({15.45f, -3.f});

    builder.beginElement("cove");
    builder.addExtrusion(
        CourtAxis::Z, 34.f, 52.f, outline, {.all = 0.84f, .left = 0.8f, .up = 0.8f});
}

// The garden's path curves up into the diners' ground, under their opening's sill.
void addGardenCove(CourtBuilder& builder)
{
    constexpr auto inset = 0.1f;
    constexpr auto foot = gardenWall + gardenRadius;
    constexpr auto head = gardenPath + gardenRadius;

    auto outline = Outline {{gardenWall - inset, gardenPath - inset},
                            {foot, gardenPath - inset}};
    addArc(outline, {foot, head}, {gardenRadius, gardenRadius}, 270.f, 180.f, 14);
    outline.add({gardenWall - inset, head});

    builder.beginElement("garden cove");
    builder.addExtrusion(
        CourtAxis::X, gardenCoveStart, 35.6f, outline, {.all = 0.95f});
}
} // namespace

void addCourtSurroundings(CourtBuilder& builder)
{
    addGardenWall(builder);
    addGarden(builder);
    addNearWalls(builder);
    addCove(builder);
    addGardenCove(builder);
}
} // namespace MissingFigure
