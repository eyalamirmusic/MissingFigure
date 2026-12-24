#include "CourtParts.h"

#include <algorithm>

namespace MissingFigure
{
namespace
{
constexpr auto A = CourtGravity::A;
constexpr auto B = CourtGravity::B;
constexpr auto C = CourtGravity::C;

// Between two opposite corners at one level of the group's up.
void addFloor(CourtLayout& layout,
              std::string_view id,
              CourtGravity gravity,
              const Vec3& corner,
              const Vec3& opposite)
{
    auto up = courtUp(gravity);
    auto low = Vec3 {std::min(corner.x, opposite.x),
                     std::min(corner.y, opposite.y),
                     std::min(corner.z, opposite.z)};
    auto size = Vec3 {std::max(corner.x, opposite.x),
                      std::max(corner.y, opposite.y),
                      std::max(corner.z, opposite.z)}
                - low;

    auto first = Vec3 {};
    auto second = Vec3 {0.f, 0.f, size.z};

    if (gravity == A)
        first.x = size.x;
    else
        first.y = size.y;

    if (gravity == C)
        second = {size.x, 0.f, 0.f};

    if (dot(cross(first, second), up) < 0.f)
        std::swap(first, second);

    auto floor = CourtFloor {std::string {id}, gravity, {}};

    for (const auto& point:
         {low, low + first, low + first + second, low + second})
        floor.corners.add(point * courtUnit);

    layout.floors.add(floor);
}

struct Steps
{
    float run = 1.f;
    float rise = 1.f;
    int count = 0;
    float width = 0.f;
};

void addFlight(CourtLayout& layout,
               std::string_view id,
               CourtGravity gravity,
               const Vec3& foot,
               const Vec3& forward,
               const Steps& steps)
{
    layout.flights.add({std::string {id},
                        gravity,
                        {foot * courtUnit, courtUp(gravity), forward},
                        steps.run * courtUnit,
                        steps.rise * courtUnit,
                        steps.count,
                        steps.width * courtUnit});
}

void addCourtFloorSurfaces(CourtLayout& layout)
{
    constexpr auto y = courtGround;

    auto add = [&](std::string_view id, const Vec2& from, const Vec2& to)
    { addFloor(layout, id, A, {from.x, y, from.y}, {to.x, y, to.y}); };

    add("court.west", {-33.8f, 0.2f}, {-9.4f, 51.8f});
    add("court.arcade", {-32.4f, -6.6f}, {-20.f, 0.2f});
    add("court.mill", {-17.4f, -6.6f}, {-0.2f, 0.2f});
    add("court.foot", {-9.4f, 0.2f}, {-0.2f, 6.8f});
    add("court.step", {-9.4f, 6.8f}, {-8.f, 13.7f});
    add("court.east", {-9.4f, 13.7f}, {15.2f, 24.1f});
    add("court.middle", {-9.4f, 24.1f}, {4.8f, 34.2f});
    add("court.south", {-9.4f, 34.2f}, {9.35f, 51.8f});

    add("mill.door", {-7.f, -8.1f}, {-2.4f, -6.6f});
    add("mill.passage", {-9.3f, -16.8f}, {-0.7f, -8.1f});
    add("garden.door", {15.2f, 16.4f}, {20.f, 19.f});
}

void addPlayerSurfaces(CourtLayout& layout)
{
    auto add =
        [&](std::string_view id, float y, const Vec2& from, const Vec2& to)
    { addFloor(layout, id, A, {from.x, y, from.y}, {to.x, y, to.y}); };

    auto right = Vec3 {1.f, 0.f, 0.f};
    auto near = Vec3 {0.f, 0.f, 1.f};

    addFlight(layout,
              "near.stair",
              A,
              {-8.f, -9.f, 10.6f},
              right,
              {.count = 9, .width = 5.4f});
    add("near.landing", 0.f, {1.f, 6.f}, {9.8f, 13.3f});
    add("near.recess", 0.f, {5.2f, recessWall + recessRadius}, {9.8f, 6.f});

    addFlight(layout,
              "middle.stair",
              A,
              {2.5f, 0.f, 6.f},
              -near,
              {.rise = 6.f / 7.f, .count = 7, .width = 4.4f});
    add("corner.landing", 6.f, {-2.f, -6.6f}, {5.9f, -1.f});

    addFlight(layout,
              "left.stair",
              A,
              {-2.f, 6.f, -2.35f},
              -right,
              {.count = 9, .width = 3.7f});
    add("left.landing.edge", 15.f, {-13.4f, -4.2f}, {-11.f, -0.45f});
    add("left.landing", 15.f, {-33.8f, -6.5f}, {-13.4f, -0.45f});

    addFlight(layout,
              "reader.stair",
              A,
              {-13.4f, 15.f, -5.6f},
              right,
              {.run = 0.85f, .rise = 0.8125f, .count = 4, .width = 1.9f});
    add("reader.gallery", readerFloor, {-10.f, -6.55f}, {-2.f, -4.85f});
    add("reader.floor", readerFloor, {-7.5f, -4.85f}, {-2.6f, 0.f});
    add("reader.ledge", readerFloor, {-8.4f, 0.f}, {-5.7f, 2.2f});
    add("reader.threshold", readerFloor, {-2.6f, -4.85f}, {-2.f, -1.f});
    add("reader.room", readerFloor, {-2.f, -6.55f}, {9.8f, -1.f});

    addFlight(layout,
              "corner.steps",
              A,
              {5.9f, 6.f, -3.8f},
              right,
              {.run = 0.6f, .count = 3, .width = 5.2f});
    add("right.foot", 9.f, {7.7f, -6.4f}, {9.8f, 2.75f});
    addFlight(layout,
              "right.stair.low",
              A,
              {8.8f, 9.f, 2.75f},
              near,
              {.count = 2, .width = 1.9f});
    addFlight(layout,
              "right.stair",
              A,
              {7.55f, 11.f, 4.75f},
              near,
              {.count = 10, .width = 4.4f});
    add("upper.landing", 21.f, {5.35f, 14.75f}, {11.6f, 23.8f});
    add("upper.alcove", 21.f, {11.6f, 16.9f}, {15.6f, 21.4f});
    add("tower.door", 21.f, {7.4f, 23.8f}, {10.f, 25.4f});
    add("tower.room", 21.f, {6.4f, 25.4f}, {15.6f, 32.6f});
    add("tower.balcony.door", 21.f, {4.9f, 25.95f}, {6.4f, 28.25f});
    add("tower.balcony", 21.f, {3.3f, 25.8f}, {4.9f, 28.95f});

    addFlight(layout,
              "garden.stair",
              A,
              {20.f, courtGround, 17.5f},
              right,
              {.rise = 12.25f / 12.f, .count = 12, .width = 3.6f});
    add("garden.landing", gardenPath, {32.f, 15.4f}, {35.3f, 19.3f});
    add("garden.walk",
        gardenPath,
        {gardenCoveStart, gardenWall + gardenRadius},
        {35.3f, 15.4f});
}

void addRightwardSurfaces(CourtLayout& layout)
{
    // Up is -x here, so a level is an x; corners are (y, z).
    auto add =
        [&](std::string_view id, float x, const Vec2& from, const Vec2& to)
    { addFloor(layout, id, B, {x, from.x, from.y}, {x, to.x, to.y}); };

    auto rising = Vec3 {0.f, 1.f, 0.f};
    auto away = Vec3 {0.f, 0.f, -1.f};

    add("left.wall", 0.f, {-8.8f, -6.5f}, {-0.1f, 6.7f});
    add("left.wall.head", 0.f, {-0.1f, -6.5f}, {3.75f, -0.65f});
    addFlight(layout,
              "left.underside",
              B,
              {0.f, 3.75f, -3.575f},
              rising,
              {.count = 9, .width = 5.85f});

    add("mill.side", -0.5f, {-1.4f, -16.8f}, {2.2f, -6.8f});

    addFlight(layout,
              "recess.stair",
              B,
              {7.2f, 14.3f, 2.5f},
              rising,
              {.run = 2.4f, .rise = 0.55f, .count = 4, .width = 2.4f});
    add("recess.foot", 7.2f, {13.6f, 1.3f}, {14.3f, 3.7f});
    add("corner.wall", 5.f, {23.9f, 0.3f}, {24.65f, 6.4f});
    add("corner.wall.side", 5.f, {21.6f, 3.9f}, {23.9f, 6.4f});

    add("box.side", -6.5f, {28.6f, -5.7f}, {35.5f, -1.9f});
    add("sill.terrace", -9.5f, {23.2f, -12.8f}, {35.3f, -8.1f});
    add("couple.floor", -10.25f, {36.7f, -7.9f}, {51.8f, 6.1f});

    addFlight(layout,
              "top.stair.B.low",
              B,
              {7.75f, 31.5f, 13.f},
              away,
              {.count = 6, .width = 3.2f});
    addFlight(layout,
              "top.stair.B",
              B,
              {1.75f, 32.65f, 7.f},
              away,
              {.count = 6, .width = 5.5f});

    add("cloister.wall", 15.35f, {-3.f, 34.2f}, {13.8f, 51.8f});
}

void addOutwardSurfaces(CourtLayout& layout)
{
    // Up is +z here, so a level is a z; corners are (x, y).
    auto add =
        [&](std::string_view id, float z, const Vec2& from, const Vec2& to)
    { addFloor(layout, id, C, {from.x, from.y, z}, {to.x, to.y, z}); };

    add("right.wall", recessWall, {5.4f, recessRadius}, {9.8f, 8.f});
    addFlight(layout,
              "right.underside",
              C,
              {6.8f, 8.f, 2.75f},
              {0.f, 1.f, 0.f},
              {.count = 6, .width = 2.8f});

    addFlight(layout,
              "top.stair.C",
              C,
              {-3.25f, 31.5f, 2.f},
              {1.f, 0.f, 0.f},
              {.count = 12, .width = 3.2f});
    add("top.landing.C", 14.f, {8.75f, 29.9f}, {9.9f, 33.1f});

    add("terrace", 12.5f, {10.9f, 0.3f}, {15.2f, 16.9f});
    add("garden.foot",
        gardenWall,
        {gardenCoveStart, gardenPath + gardenRadius},
        {35.3f, 8.f});
    add("garden.ground", gardenWall, {15.2f, 8.f}, {30.8f, 17.f});
    add("near.wall", 13.5f, {0.3f, -8.8f}, {15.f, -0.9f});
}
} // namespace

void addCourtSurfaces(CourtLayout& layout)
{
    addCourtFloorSurfaces(layout);
    addPlayerSurfaces(layout);
    addRightwardSurfaces(layout);
    addOutwardSurfaces(layout);

    layout.cove = {"cove",
                   A,
                   B,
                   {Vec3 {9.35f, courtGround, 43.f} * courtUnit,
                    {0.f, 1.f, 0.f},
                    {1.f, 0.f, 0.f}},
                   6.f * courtUnit,
                   17.6f * courtUnit};

    layout.recessCove = {"recess.cove",
                         A,
                         C,
                         {Vec3 {7.6f, 0.f, recessWall + recessRadius} * courtUnit,
                          {0.f, 1.f, 0.f},
                          {0.f, 0.f, -1.f}},
                         recessRadius * courtUnit,
                         4.4f * courtUnit};

    layout.gardenCove = {"garden.cove",
                         A,
                         C,
                         {Vec3 {(gardenCoveStart + 35.3f) * 0.5f,
                                gardenPath,
                                gardenWall + gardenRadius}
                              * courtUnit,
                          {0.f, 1.f, 0.f},
                          {0.f, 0.f, -1.f}},
                         gardenRadius * courtUnit,
                         (35.3f - gardenCoveStart) * courtUnit};
}

void addCourtAnchors(CourtLayout& layout)
{
    auto add = [&](std::string_view id,
                   CourtGravity gravity,
                   const Vec3& foot,
                   const Vec3& facing,
                   std::string_view surface)
    {
        layout.anchors.add({std::string {id},
                            gravity,
                            Frame::fromUpAndForward(
                                foot * courtUnit, courtUp(gravity), facing),
                            std::string {surface}});
    };

    auto right = Vec3 {1.f, 0.f, 0.f};
    auto above = Vec3 {0.f, 1.f, 0.f};
    auto near = Vec3 {0.f, 0.f, 1.f};

    // The study's sixteen, set down on their steps.
    add("figure.A1", A, {-1.9f, -2.f, 12.f}, right, "near.stair");
    add("figure.A2", A, {-16.75f, 15.f, -1.f}, -right, "left.landing");
    add("figure.A3", A, {-7.5f, 12.f, -0.6f}, right, "left.stair");
    add("figure.A4", A, {6.f, 16.f, 9.5f}, near, "right.stair");
    add("figure.A5", A, {5.5f, 21.f, 20.5f}, -right, "upper.landing");
    add("figure.A6",
        A,
        {-7.5f, readerFloor, 1.5f},
        {-1.f, 0.f, 0.5f},
        "reader.ledge");

    add("figure.B1", B, {-10.25f, 40.f, -4.5f}, above, "couple.floor");
    add("figure.B2", B, {-10.25f, 38.f, -5.25f}, above, "couple.floor");
    add("figure.B3", B, {-9.5f, 32.f, -8.3f}, near, "sill.terrace");
    add("figure.B4", B, {-1.25f, 34.8f, 4.7f}, near, "top.stair.B");
    add("figure.B5", B, {5.f, 21.75f, 2.5f}, -above, "recess.stair");
    add("figure.B6", B, {-1.f, 4.2f, -5.f}, above, "left.underside");

    add("figure.C1", C, {-1.6f, 31.f, 4.f}, right, "top.stair.C");
    add("figure.C2", C, {7.f, 10.2f, 5.75f}, above, "right.underside");
    add("figure.C3", C, {18.f, 11.25f, 12.5f}, -above, "garden.ground");
    add("figure.C4", C, {18.f, 8.75f, 12.5f}, above, "garden.ground");

    // The ways out: the player's threshold first, then the opening's own people's.
    add("garden.opening", A, {24.f, gardenPath, 14.45f}, right, "garden.walk");
    add("garden.opening.C", C, {16.f, 10.f, 12.5f}, right, "garden.ground");
    add("mill.opening", A, {-4.7f, courtGround, -7.4f}, -near, "mill.door");
    add("mill.opening.B", B, {-0.5f, 0.4f, -7.4f}, -near, "mill.side");
    add("reader.balustrade", A, {-7.1f, readerFloor, -2.2f}, near, "reader.floor");

    add("cove.foot", A, {9.2f, courtGround, 44.f}, right, "court.south");
    add("cove.head", B, {15.35f, -2.8f, 44.f}, above, "cloister.wall");
}
} // namespace MissingFigure
