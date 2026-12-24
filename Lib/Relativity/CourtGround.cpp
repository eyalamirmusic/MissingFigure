#include "CourtGround.h"

#include "CourtObstacles.h"
#include "SceneParts.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto A = CourtGravity::A;
constexpr auto B = CourtGravity::B;
constexpr auto C = CourtGravity::C;

const auto above = Vec3 {0.f, 1.f, 0.f};
const auto away = Vec3 {0.f, 0.f, -1.f};

// What may be stepped over, and what is walked under. An obstacle's box may be a hand
// lower than the arch it stands for.
constexpr auto kneeHeight = 0.4f;
constexpr auto headRoom = 1.6f;

struct Surfaces
{
    Vector<FloorPatch> floors;
    Vector<StairPatch> stairs;
    Vector<CurvedPatch> coves;
};

Vector<Vec2> rectangleBetween(const Vec2& low, const Vec2& high)
{
    return {low, {high.x, low.y}, high, {low.x, high.y}};
}

FloorPatch floorThrough(const std::string& id,
                        CourtGravity gravity,
                        const Vector<Vec3>& corners)
{
    auto up = courtUp(gravity);
    auto floor = FloorPatch {};
    floor.id = id;
    floor.frame = Frame::fromUpAndForward(
        up * dot(corners.front(), up), up, gravity == A ? away : above);

    for (const auto& corner: corners)
    {
        auto local = floor.frame.pointToLocal(corner);
        floor.corners.add({local.x, -local.z});
    }

    return floor;
}

// Between two opposite corners, in the study's units.
FloorPatch floorBetween(const std::string& id,
                        CourtGravity gravity,
                        const Vec3& low,
                        const Vec3& high)
{
    auto floor =
        floorThrough(id, gravity, {low * courtUnit, high * courtUnit});
    auto a = floor.corners[0];
    auto b = floor.corners[1];
    floor.corners = rectangleBetween({std::min(a.x, b.x), std::min(a.y, b.y)},
                                     {std::max(a.x, b.x), std::max(a.y, b.y)});
    return floor;
}

struct Steps
{
    float run = 1.f;
    float rise = 1.f;
    int count = 0;
    float width = 0.f;
};

StairPatch stairFrom(const std::string& id,
                     CourtGravity gravity,
                     const Vec3& foot,
                     const Vec3& forward,
                     const Steps& steps)
{
    auto stair = StairPatch {};
    stair.id = id;
    stair.foot = {foot * courtUnit, courtUp(gravity), forward};
    stair.stair.run = steps.run * courtUnit;
    stair.stair.rise = steps.rise * courtUnit;
    stair.stair.stepCount = steps.count;
    stair.stair.width = steps.width * courtUnit;
    return stair;
}

// As rightwardGallery() builds it, and the ends of the shared stair.
void addGallery(Surfaces& surfaces)
{
    auto& floors = surfaces.floors;
    auto& stairs = surfaces.stairs;

    stairs.add(stairFrom("gallery.steps",
                         B,
                         {15.35f, 13.f, 36.95f},
                         above,
                         {.run = 0.5f, .rise = 0.225f, .count = 2, .width = 4.1f}));
    floors.add(floorBetween(
        "gallery.pier", B, {14.9f, 14.f, 34.9f}, {14.9f, 37.f, 39.f}));
    stairs.add(
        stairFrom("gallery.stair",
                  B,
                  {14.9f, 35.25f, 34.9f},
                  away,
                  {.run = 0.95f, .rise = 0.775f, .count = 4, .width = 3.5f}));
    floors.add(floorBetween(
        "gallery.roof", B, {11.8f, 33.5f, 24.f}, {11.8f, 37.f, 31.1f}));
    floors.add(floorBetween(
        "gallery.wall", B, {11.8f, 33.45f, 18.f}, {11.8f, 35.7f, 24.f}));
    stairs.add(stairFrom("gallery.descent",
                         B,
                         {11.8f, 34.575f, 18.f},
                         away,
                         {.rise = 1.0125f, .count = 4, .width = 2.25f}));

    floors.add(floorBetween(
        "top.foot.B", B, {7.75f, 29.9f, 13.f}, {7.75f, 35.7f, 14.f}));
    floors.add(floorBetween(
        "top.head.B", B, {-4.25f, 29.9f, -0.7f}, {-4.25f, 35.4f, 1.f}));
    floors.add(floorBetween(
        "top.foot.C", C, {-4.25f, 29.9f, 2.f}, {-3.25f, 33.1f, 2.f}));
}

Surfaces courtSurfaces()
{
    const auto& court = courtLayout();
    auto surfaces = Surfaces {};

    for (const auto& floor: court.floors)
    {
        // Short of the coping, which has steps over it.
        if (floor.id == "cloister.wall")
            surfaces.floors.add(floorBetween(
                floor.id, B, {15.35f, -3.f, 34.2f}, {15.35f, 13.f, 51.8f}));
        else
            surfaces.floors.add(
                floorThrough(floor.id, floor.gravity, floor.corners));
    }

    for (const auto& flight: court.flights)
    {
        auto& stair = surfaces.stairs.create();
        stair.id = flight.id;
        stair.foot = flight.foot;
        stair.stair.run = flight.run;
        stair.stair.rise = flight.rise;
        stair.stair.stepCount = flight.stepCount;
        stair.stair.width = flight.width;
    }

    addGallery(surfaces);

    for (const auto* cove: {&court.cove, &court.recessCove, &court.gardenCove})
    {
        auto& curve = surfaces.coves.create();
        curve.id = cove->id;
        curve.start = cove->start;
        curve.width = cove->width;
        curve.radius = cove->radius;
    }

    return surfaces;
}

SurfaceNetwork joined(const Surfaces& surfaces)
{
    auto network = SurfaceNetwork {};

    for (const auto& floor: surfaces.floors)
        network.add(floor);

    for (const auto& stair: surfaces.stairs)
        network.add(stair);

    for (const auto& cove: surfaces.coves)
        network.add(cove);

    network.joinMatchingEdges();
    return network;
}

// How far blockers stand out over a patch's outline: one that only came up to it
// would leave a way through along the edge itself.
constexpr auto overlap = 0.1f;

// Strips along the parts of the outline that lead nowhere, reaching a little into
// those that do, round the corner of whatever is there.
void addEdges(Vector<Blocker>& blockers, const SurfacePatch& bare)
{
    constexpr auto shortest = 0.01f;

    // The shared stair has only air on both sides, and two must pass on it, as they must
    // under the right flight. Its foot is but a step deep. The reader's floor ends short
    // of its rail, and leaves little enough room to go round behind the book.
    auto isNarrow = bare.id.starts_with("top.") || bare.id == "right.underside"
                    || bare.id == "reader.floor" || bare.id == "reader.ledge";
    auto width = bare.id == "top.foot.B" ? 0.08f : isNarrow ? 0.14f : bodyRadius;

    for (auto index = 0; index < bare.edgeCount(-1); ++index)
    {
        const auto& edge = bare.edges[index];
        auto open = edge.portals;
        std::sort(open.begin(),
                  open.end(),
                  [](const Portal& a, const Portal& b) { return a.start < b.start; });

        auto addStrip = [&](float from, float to)
        {
            if (to - from < shortest)
                return;

            from -= from > shortest ? width : overlap;
            to += to < edge.length - shortest ? width : overlap;
            auto inward = edge.outward * -width;
            auto a = edge.pointAt(from);
            auto b = edge.pointAt(to);
            auto beyond = edge.outward * overlap;
            blockers.add(
                Blocker {{a + beyond, b + beyond, b + inward, a + inward}});
        };

        auto done = 0.f;

        for (const auto& portal: open)
        {
            addStrip(done, portal.start);
            done = std::max(done, portal.end);
        }

        addStrip(done, edge.length);
    }
}

// An obstacle as the walker's frame sees it.
struct Extent
{
    Extent(const CameraObstacle& obstacle, const Frame& frame)
    {
        auto middle = frame.pointToLocal(obstacle.centre.position);
        auto half = Vec3 {};

        for (const auto& side: {obstacle.centre.right() * obstacle.size.x,
                                obstacle.centre.up * obstacle.size.y,
                                obstacle.centre.forward * obstacle.size.z})
        {
            auto local = frame.directionToLocal(side) * 0.5f;
            half += {std::abs(local.x), std::abs(local.y), std::abs(local.z)};
        }

        low = {middle.x - half.x, middle.y - half.y, -middle.z - half.z};
        high = {middle.x + half.x, middle.y + half.y, -middle.z + half.z};
    }

    // Right, up and forward.
    Vec3 low;
    Vec3 high;
};

void addObstacles(FloorPatch& floor)
{
    constexpr auto beside = 0.01f;

    // The diners' platform and the round bed are too high to walk through, though only
    // the feet have to keep off them.
    constexpr auto ankleHeight = 0.12f;
    constexpr auto besideFeet = 0.08f;
    auto keepsOffLow = floor.id == "terrace" || floor.id == "garden.ground"
                       || floor.id == "garden.foot";
    auto lowest = keepsOffLow ? ankleHeight : kneeHeight;

    auto low = floor.corners.front();
    auto high = low;

    for (const auto& corner: floor.corners)
    {
        low = {std::min(low.x, corner.x), std::min(low.y, corner.y)};
        high = {std::max(high.x, corner.x), std::max(high.y, corner.y)};
    }

    for (const auto& obstacle: courtObstacles())
    {
        auto extent = Extent {obstacle, floor.frame};

        if (extent.high.y < lowest || extent.low.y > headRoom)
            continue;

        auto margin = extent.high.y < kneeHeight ? besideFeet : bodyRadius;

        // One beyond the floor's edge is that edge's business.
        if (extent.high.x < low.x + beside || extent.low.x > high.x - beside
            || extent.high.z < low.y + beside || extent.low.z > high.y - beside)
            continue;

        floor.blockers.add(Blocker {
            rectangleBetween({std::max(extent.low.x - margin, low.x - overlap),
                              std::max(extent.low.z - margin, low.y - overlap)},
                             {std::min(extent.high.x + margin, high.x + overlap),
                              std::min(extent.high.z + margin, high.y + overlap)})});
    }
}

void addObstacles(StairPatch& stair)
{
    constexpr auto beside = 0.01f;

    const auto& flight = stair.stair;
    auto side = flight.width * 0.5f;
    auto run = flight.totalRun();
    auto climb = flight.rise / flight.run;
    auto unrolled = stair.slopeLength() / run;

    for (const auto& obstacle: courtObstacles())
    {
        auto extent = Extent {obstacle, stair.foot};

        if (extent.high.x < beside - side || extent.low.x > side - beside)
            continue;

        // Where along the flight it is neither underfoot nor overhead.
        auto from =
            std::max({extent.low.z, (extent.low.y - headRoom) / climb, 0.f});
        auto to = std::min(
            {extent.high.z, (extent.high.y - kneeHeight) / climb, run});

        if (to - from < beside)
            continue;

        from = std::max(from - bodyRadius, -overlap);
        to = std::min(to + bodyRadius, run + overlap);
        stair.blockers.add(Blocker {rectangleBetween(
            {std::max(extent.low.x - bodyRadius, -side - overlap), from * unrolled},
            {std::min(extent.high.x + bodyRadius, side + overlap),
             to * unrolled})});
    }
}

SurfaceNetwork buildPlayersGround()
{
    const auto& bare = peoplesGround();
    auto surfaces = courtSurfaces();

    auto patchOf = [&](const std::string& id) -> const SurfacePatch&
    { return bare.patch(bare.find(id)); };

    for (auto& floor: surfaces.floors)
    {
        addEdges(floor.blockers, patchOf(floor.id));
        addObstacles(floor);
    }

    for (auto& stair: surfaces.stairs)
    {
        addEdges(stair.blockers, patchOf(stair.id));
        addObstacles(stair);
    }

    for (auto& cove: surfaces.coves)
        addEdges(cove.blockers, patchOf(cove.id));

    return joined(surfaces);
}
} // namespace

const SurfaceNetwork& peoplesGround()
{
    static const auto network = joined(courtSurfaces());
    return network;
}

const SurfaceNetwork& playersGround()
{
    static const auto network = buildPlayersGround();
    return network;
}

RouteStop courtStop(std::string_view surface, const Vec3& study)
{
    const auto& ground = peoplesGround();
    auto index = ground.find(surface);
    assert(index >= 0);

    // By the plan, whatever level the point is at.
    auto origin = ground.axesAt({index, {}});
    auto beyond = ground.axesAt({index, {0.f, 1.f}});
    auto offset = study * courtUnit - origin.position;
    auto level = dot(beyond.position - origin.position, origin.forward);

    return {std::string {surface},
            {dot(offset, origin.right()), dot(offset, origin.forward) / level}};
}

RouteStop coveStop(float across, float along)
{
    return {"cove", {across, along}};
}
} // namespace MissingFigure
