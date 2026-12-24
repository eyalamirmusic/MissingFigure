#include "FieldsGround.h"

#include "FieldTile.h"
#include "FieldsLand.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto upward = Vec3 {0.f, 1.f, 0.f};

// The ridge is walked on facets, its middle one level. Beyond them the land is flat.
constexpr auto facetSize = Vec2 {6.f, 3.5f};
constexpr auto facetColumns = 27;
constexpr auto facetRows = 21;
constexpr auto ridgeSide = facetSize.x * (float) facetColumns * 0.5f;
constexpr auto ridgeHalfDepth = facetSize.y * (float) facetRows * 0.5f;
constexpr auto ridgeSouth = FieldsLayout::ridgeMiddle.y + ridgeHalfDepth;
constexpr auto ridgeNorth = FieldsLayout::ridgeMiddle.y - ridgeHalfDepth;

// The land's edge south of the dikes' stretch, on the night side: from behind the
// apex, inside the canal and past the mill to the foot of the dike.
constexpr Vec2 southEdge[] = {
    {0.f, -90.f}, {48.f, -98.f}, {54.f, -113.f}, {87.f, -145.f}};

constexpr auto fenceClear = 0.35f;
constexpr auto toeClear = 0.3f;
constexpr auto watersideClear = 0.3f;
constexpr auto southStairs = -166.f;
constexpr auto northStairs = -218.f;
constexpr auto stairWidth = 2.f;

// The cottage at the road's top end, as FieldsBuildings has it, with room to pass.
constexpr auto cottage = fieldsPlan(61.5f, -121.f);
constexpr auto cottageSize = fieldsPlan(5.5f, 2.6f);
constexpr auto cottageTurn = radians(100.f);
constexpr auto cottageRidge = fieldsPlan(4.6f);

// The barn behind the fence, as FieldsTowns has it: only the camera comes near it.
constexpr auto barn = Vec2 {58.4f, -110.6f};
constexpr auto barnSize = Vec2 {8.f, 6.f};
constexpr auto barnRidge = 6.9f;
constexpr auto barnAlong = Vec2 {0.735f, -0.68f};

// Of the gate, along the fence from its corner: before the door of FieldsArrival.
constexpr auto arrivalAlong = 2.76f;

constexpr auto fenceObject = 950u;
constexpr auto stairObject = 951u;

float across(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

// One half of the land, given by its night side.
struct Half
{
    Vec3 at(const Vec2& place, float height) const
    {
        return {place.x * sign, height, place.y};
    }

    std::string id(const std::string& name) const
    {
        return "fields." + name + (sign < 0.f ? ".day" : ".night");
    }

    float sign = 1.f;
};

constexpr Half halves[] = {{-1.f}, {1.f}};

const Vector<RiverDike>& dikes()
{
    return fieldsLayout().innerDike;
}

int firstDikeBeyond(float z)
{
    return dikes().getIndexIf([&](const RiverDike& dike)
                              { return dike.waterside.y < z; });
}

// The dike from this section to the next has its middle nearest to z.
int dikeStretchAt(float z)
{
    auto next = firstDikeBeyond(z);
    auto middle = (dikes()[next].waterside.y + dikes()[next - 1].waterside.y) * 0.5f;
    return middle < z ? next - 1 : next;
}

Vec2 toeOf(const RiverDike& dike)
{
    constexpr auto footDepth = 0.5f;
    return dike.crestFar
           + (dike.foot - dike.crestFar) * (dike.height / (dike.height + footDepth));
}

// Where the land's floor ends, a foot's length from the bank.
Vec2 landEdgeAt(const RiverDike& dike)
{
    return toeOf(dike) + normalize(dike.foot - dike.crestFar) * toeClear;
}

// From the first section of the walked crest to behind the ridge, with a point at each
// end of the ridge's rows.
Vector<Vec2> landEdge()
{
    auto edge = Vector<Vec2> {};

    for (auto index = firstDikeBeyond(fieldsCrestSouth); index < dikes().size();
         ++index)
    {
        auto next = landEdgeAt(dikes()[index]);

        for (auto z: {ridgeSouth, ridgeNorth})
        {
            if (edge.empty() || edge.back().y <= z || next.y > z)
                continue;

            auto last = edge.back();
            auto share = (z - last.y) / (next.y - last.y);
            edge.add({std::lerp(last.x, next.x, share), z});
        }

        if (!edge.empty() && edge.back().y <= ridgeNorth)
            break;

        if (edge.empty() || next.y < edge.back().y)
            edge.add(next);
    }

    return edge;
}

// Up the bank, from a small level landing at its foot.
struct DikeStairs
{
    explicit DikeStairs(float z)
        : stretch(dikeStretchAt(z))
    {
        const auto& from = dikes()[stretch];
        const auto& to = dikes()[stretch + 1];
        auto top = (from.crestFar + to.crestFar) * 0.5f;
        auto along = normalize(to.crestFar - from.crestFar);
        inland = {-along.y, along.x};

        if (inland.x > 0.f)
            inland = -inland;

        auto toe = (toeOf(from) + toeOf(to)) * 0.5f;
        auto run = dot(toe - top, inland);
        auto rise = (from.height + to.height) * 0.5f - fieldsGroundLift;

        foot = top + inland * run;
        side = along * (stairWidth * 0.5f);
        flight.stepCount = std::max(1, (int) std::lround(rise / 0.15f));
        flight.run = run / (float) flight.stepCount;
        flight.rise = rise / (float) flight.stepCount;
        flight.width = stairWidth;
    }

    StairPatch patch(const Half& half, const std::string& name) const
    {
        auto stair = StairPatch {};
        stair.id = half.id(name);
        stair.foot = Frame::fromUpAndForward(
            half.at(foot, fieldsGroundLift), upward, half.at(-inland, 0.f));
        stair.stair = flight;
        return stair;
    }

    // Where the landing's side meets the land's edge.
    Vec2 onLandEdge(const Vec2& corner) const
    {
        auto from = landEdgeAt(dikes()[stretch]);
        auto along = landEdgeAt(dikes()[stretch + 1]) - from;
        return corner
               + inland * (across(from - corner, along) / across(inland, along));
    }

    Vector<Vec2> landing() const
    {
        return {foot - side,
                foot + side,
                onLandEdge(foot + side),
                onLandEdge(foot - side)};
    }

    int stretch;
    Vec2 inland;
    Vec2 foot;
    Vec2 side;
    StairFlight flight;
};

const DikeStairs& stairsAt(bool isSouth)
{
    static const auto south = DikeStairs {southStairs};
    static const auto north = DikeStairs {northStairs};
    return isSouth ? south : north;
}

Vector<Vec2> cottageOutline(const Half& half, float room)
{
    auto along = Vec2 {std::cos(cottageTurn), -std::sin(cottageTurn)};
    auto aside = Vec2 {along.y, -along.x} * (cottageSize.y * 0.5f + room);
    along = along * (cottageSize.x * 0.5f + room);

    auto outline = Vector<Vec2> {cottage - along - aside,
                                 cottage + along - aside,
                                 cottage + along + aside,
                                 cottage - along + aside};

    for (auto& corner: outline)
        corner.x *= half.sign;

    return outline;
}

class GroundBuilder
{
public:
    explicit GroundBuilder(FieldsStream streamToUse)
        : stream(streamToUse)
    {
    }

    SurfaceNetwork build()
    {
        addSouth();
        addFlats();
        addRidge();

        for (const auto& half: halves)
        {
            addCrest(half);

            for (auto isSouth: {true, false})
                addStairs(half, isSouth);
        }

        joinNeighbours();

        for (const auto& half: halves)
            addRoofs(half);

        addStreamRoofs();

        if (stream == FieldsStream::There)
            addStreamWalk();

        return std::move(network);
    }

private:
    void addStreamRoofs()
    {
        constexpr auto height = 3.f;
        auto number = 0;

        for (const auto& outline: streamCourse().footprint)
        {
            auto middle = Vec2 {};

            for (const auto& corner: outline)
                middle += corner * (1.f / (float) outline.size());

            auto roof = FloorPatch {};
            roof.id = "fields.roof.stream." + std::to_string(number++);
            roof.frame = Frame::at({middle.x, height, middle.y});
            roof.transitional = true;

            for (const auto& corner: outline)
                roof.corners.add({corner.x - middle.x, middle.y - corner.y});

            network.add(roof);
        }
    }

    void addStreamWalk()
    {
        auto first = network.patches().size();

        for (const auto& floor: streamCourse().floors)
            addFloor(floor.id, floor.corners);

        joinNeighbours(first);

        // The ramps' feet are on the edge of what the stream takes of the land, each
        // on one patch. What is taken of that reaches out over others.
        for (auto land = 0; land < first; ++land)
        {
            const auto& patch = network.patch(land);

            for (auto taken = 0; taken < patch.blockerCount(); ++taken)
            {
                for (auto edge = 0; edge < patch.edgeCount(taken); ++edge)
                {
                    const auto& side = patch.edges[patch.firstEdge(taken) + edge];

                    if (!patch.isInside(side.from, 0.f)
                        || !patch.isInside(side.pointAt(side.length), 0.f))
                        continue;

                    for (const auto* name: {"ridge", "dike", "mill"})
                        joinRamp({patch.id, edge, taken},
                                 std::string {"fields.stream.ramp."} + name);
                }
            }
        }
    }

    void joinRamp(const EdgeName& land, const std::string& ramp)
    {
        for (auto edge = 0; edge < 4; ++edge)
            network.join(land, {ramp, edge});
    }

    void addTaken(FloorPatch& floor, const Vector<Vec3>& points) const
    {
        for (const auto& outline: streamCourse().footprint)
            addBlocker(floor, points, outline);
    }

    // Joined to nothing and not to be landed on, and with room to spare: whoever glides
    // down to the ground keeps out from under them.
    void addRoofs(const Half& half)
    {
        constexpr auto room = 1.5f;
        constexpr auto sails = 5.f;
        constexpr auto sailRoom = 4.5f;

        auto addRoof = [&](const std::string& name,
                           const Vec2& middle,
                           const Vec2& along,
                           const Vec2& size,
                           float height)
        {
            auto roof = FloorPatch {};
            roof.id = half.id("roof." + name);
            roof.frame = Frame::fromUpAndForward(
                half.at(middle, height), upward, half.at(along, 0.f));
            roof.corners =
                FloorPatch::rectangle(size.y, size.x);
            roof.transitional = true;
            network.add(roof);
        };

        auto around = Vec2 {room, room} * 2.f;
        addRoof("cottage",
                cottage,
                {std::cos(cottageTurn), -std::sin(cottageTurn)},
                cottageSize + around,
                cottageRidge);
        addRoof("barn", barn, barnAlong, barnSize + around, barnRidge);

        constexpr auto width = (FieldsLayout::millRadius + sailRoom) * 2.f;
        addRoof("mill",
                FieldsLayout::mill,
                {0.f, 1.f},
                {width, width},
                FieldsLayout::millHeight + sails);

        // The fences are as good as walls to feet a little too low.
        auto addFenceTop = [&](const std::string& name, Vec2 from, Vec2 to)
        {
            constexpr auto top = 1.3f;
            constexpr auto thickness = 0.3f;

            auto along = normalize(to - from);
            auto outward = Vec2 {-along.y, along.x} * fenceClear;
            addRoof("fence." + name,
                    (from + to) * 0.5f + outward,
                    along,
                    {distance(from, to), thickness},
                    top);
        };

        for (auto index = 0; index < 3; ++index)
            addFenceTop(std::to_string(index), southEdge[index], southEdge[index + 1]);

        addFenceTop("north", {edge.back().x, ridgeNorth}, {0.f, ridgeNorth});
    }

    // A flat convex floor through these points, whichever way round they are, on which
    // people stand upright however it slopes.
    void addFloor(const std::string& id, const Vector<Vec3>& points)
    {
        auto middle = Vec3 {};

        for (const auto& point: points)
            middle += point / (float) points.size();

        auto up = normalize(cross(points[1] - points[0], points[2] - points[0]));
        up = up.y < 0.f ? -up : up;

        auto isLevel =
            std::all_of(points.begin(),
                        points.end(),
                        [&](const Vec3& point)
                        { return std::abs(point.y - middle.y) < 1.e-4f; });

        auto floor = FloorPatch {};
        floor.id = id;
        floor.frame = Frame::at(middle);

        if (!isLevel)
        {
            floor.frame =
                Frame::fromUpAndForward(middle, upward, {-up.x, 0.f, -up.z});
            floor.slope = std::atan2(std::hypot(up.x, up.z), up.y);
        }

        for (const auto& point: points)
        {
            auto local = floor.frame.pointToLocal(point);
            floor.corners.add({local.x,
                               -local.z * std::cos(floor.slope)
                                   + local.y * std::sin(floor.slope)});
        }

        constexpr auto roomAtCottage = 0.45f;

        for (const auto& half: halves)
            addBlocker(floor, points, cottageOutline(half, roomAtCottage));

        if (stream != FieldsStream::None && isLevel
            && std::abs(middle.y - fieldsGroundLift) < 1.e-3f)
            addTaken(floor, points);

        network.add(floor);
    }

    // If it is anywhere near.
    static void addBlocker(FloorPatch& floor,
                           const Vector<Vec3>& points,
                           const Vector<Vec2>& outline)
    {
        auto least = Vec2 {1.e6f, 1.e6f};
        auto most = -least;
        auto blocker = Blocker {};

        for (const auto& corner: outline)
        {
            least = min(least, corner);
            most = max(most, corner);
            auto local = floor.frame.pointToLocal(
                {corner.x, floor.frame.position.y, corner.y});
            blocker.corners.add({local.x, -local.z});
        }

        auto isApart = [&](auto axis, float from, float to)
        {
            return std::all_of(points.begin(),
                               points.end(),
                               [&](const Vec3& p) { return axis(p) <= from; })
                   || std::all_of(points.begin(),
                                  points.end(),
                                  [&](const Vec3& p) { return axis(p) >= to; });
        };

        if (!isApart([](const Vec3& p) { return p.x; }, least.x, most.x)
            && !isApart([](const Vec3& p) { return p.z; }, least.y, most.y))
            floor.blockers.add(blocker);
    }

    // Between two places and the same on the other side.
    void addAcross(const std::string& name, const Vec2& from, const Vec2& to)
    {
        const auto& day = halves[0];
        const auto& night = halves[1];
        addFloor("fields." + name,
                 {day.at(from, fieldsGroundLift),
                  night.at(from, fieldsGroundLift),
                  night.at(to, fieldsGroundLift),
                  day.at(to, fieldsGroundLift)});
    }

    void addSouth()
    {
        const auto& day = halves[0];
        const auto& night = halves[1];
        addFloor("fields.south",
                 {night.at(southEdge[0], fieldsGroundLift),
                  night.at(southEdge[1], fieldsGroundLift),
                  night.at(southEdge[2], fieldsGroundLift),
                  day.at(southEdge[2], fieldsGroundLift),
                  day.at(southEdge[1], fieldsGroundLift)});
        addAcross("front", southEdge[2], southEdge[3]);
        addAcross("dikefoot", southEdge[3], edge[0]);
    }

    void addFlats()
    {
        for (auto index = 0; index + 1 < edge.size(); ++index)
        {
            const auto& from = edge[index];
            const auto& to = edge[index + 1];
            auto number = std::to_string(index);

            if (to.y >= ridgeSouth - 1.e-3f)
            {
                addAcross("middle." + number, from, to);
                continue;
            }

            for (const auto& half: halves)
                addFloor(half.id("side." + number),
                         {half.at({ridgeSide, from.y}, fieldsGroundLift),
                          half.at(from, fieldsGroundLift),
                          half.at(to, fieldsGroundLift),
                          half.at({ridgeSide, to.y}, fieldsGroundLift)});
        }
    }

    void addRidge()
    {
        auto corner = [](int column, int row)
        {
            auto place = Vec2 {(float) column * facetSize.x - ridgeSide,
                               ridgeSouth - (float) row * facetSize.y};
            auto height = fieldsLayout().heightAt(place) + fieldsGroundLift;
            return Vec3 {place.x, height, place.y};
        };

        for (auto row = 0; row < facetRows; ++row)
        {
            for (auto column = 0; column < facetColumns; ++column)
            {
                auto id = "fields.ridge." + std::to_string(row) + "."
                          + std::to_string(column);
                auto a = corner(column, row);
                auto b = corner(column + 1, row);
                auto c = corner(column + 1, row + 1);
                auto d = corner(column, row + 1);
                auto isLevel =
                    std::abs(a.y - b.y) + std::abs(a.y - c.y) + std::abs(a.y - d.y)
                    < 1.e-4f;

                if (isLevel)
                {
                    addFloor(id, {a, b, c, d});
                    continue;
                }

                addFloor(id + ".south", {a, b, c});
                addFloor(id + ".north", {a, c, d});
            }
        }
    }

    void addCrest(const Half& half)
    {
        auto near = [](const RiverDike& dike)
        {
            return dike.crestNear
                   + normalize(dike.crestFar - dike.crestNear) * watersideClear;
        };

        auto last = firstDikeBeyond(fieldsCrestNorth);

        for (auto index = firstDikeBeyond(fieldsCrestSouth); index < last; ++index)
        {
            const auto& from = dikes()[index];
            const auto& to = dikes()[index + 1];
            auto id = half.id("dike." + std::to_string(index));
            auto a = half.at(near(from), from.height);
            auto b = half.at(from.crestFar, from.height);
            auto c = half.at(to.crestFar, to.height);
            auto d = half.at(near(to), to.height);

            if (std::abs(from.height - to.height) < 1.e-4f)
            {
                addFloor(id, {a, b, c, d});
                continue;
            }

            addFloor(id + ".land", {a, b, c});
            addFloor(id + ".water", {a, c, d});
        }
    }

    void addStairs(const Half& half, bool isSouth)
    {
        const auto& stairs = stairsAt(isSouth);
        auto name = std::string {isSouth ? "stairs.south" : "stairs.north"};
        auto landing = Vector<Vec3> {};

        for (const auto& corner: stairs.landing())
            landing.add(half.at(corner, fieldsGroundLift));

        addFloor(half.id(name + ".foot"), landing);
        network.add(stairs.patch(half, name));
    }

    // Also where the land bends, and where a stair ends on a crest that is not quite
    // level. Only what touches a patch from `firstNew` on.
    void joinNeighbours(int firstNew = 0)
    {
        constexpr auto allowed = 0.01f;
        constexpr auto allowedOnStairs = 0.05f;

        struct Side
        {
            EdgeName name;
            Vec2 least;
            Vec2 most;
            bool isStairs;
            bool isNew;
        };

        auto sides = Vector<Side> {};

        for (auto number = 0; number < network.patches().size(); ++number)
        {
            const auto& patch = network.patch(number);

            for (auto index = 0; index < patch.edgeCount(-1); ++index)
            {
                const auto& side = patch.edges[index];
                auto from = patch.axesAt(side.from).position;
                auto to = patch.axesAt(side.pointAt(side.length)).position;
                auto room = Vec2 {allowedOnStairs, allowedOnStairs};
                sides.add({{patch.id, index},
                           min(Vec2 {from.x, from.z}, Vec2 {to.x, to.z}) - room,
                           max(Vec2 {from.x, from.z}, Vec2 {to.x, to.z}) + room,
                           patch.id.find("stairs") != std::string::npos,
                           number >= firstNew});
            }
        }

        for (auto i = 0; i < sides.size(); ++i)
        {
            for (auto j = i + 1; j < sides.size(); ++j)
            {
                const auto& a = sides[i];
                const auto& b = sides[j];

                if (a.least.x > b.most.x || b.least.x > a.most.x
                    || a.least.y > b.most.y || b.least.y > a.most.y
                    || a.name.patch == b.name.patch || !(a.isNew || b.isNew))
                    continue;

                auto isStairs = a.isStairs || b.isStairs;
                network.join(
                    a.name, b.name, {}, isStairs ? allowedOnStairs : allowed);
            }
        }
    }

    FieldsStream stream;
    Vector<Vec2> edge = landEdge();
    SurfaceNetwork network;
};

class WorkBuilder
{
public:
    WorkBuilder(MeshData& meshToFill, const Half& halfToBuild, bool isGateOpenToUse)
        : mesh(meshToFill)
        , half(halfToBuild)
        , isGateOpen(isGateOpenToUse)
        , wood {.tone = halfToBuild.sign < 0.f ? 0.3f : 0.45f,
                .medium = Medium::Paper,
                .objectId = fenceObject}
    {
    }

    void addAll()
    {
        auto edge = landEdge();
        auto places = Vector<Vec2> {};

        for (const auto& place: southEdge)
            places.add(place);

        // Run on into the bank.
        places.add(edge[0] + normalize(edge[0] - southEdge[3]) * (toeClear * 2.f));
        places = outset(places);

        addFence(places[0], places[1]);
        addFence(places[1], places[2]);

        auto along = normalize(places[3] - places[2]);
        constexpr auto gateStart = arrivalAlong - 1.3f;
        constexpr auto gateEnd = arrivalAlong + 1.3f;
        addFence(places[2], places[2] + along * gateStart);
        addArrivalGate(places[2] + along * gateStart, places[2] + along * gateEnd);
        addFence(places[2] + along * gateEnd, places[3]);
        addFence(places[3], places[4]);

        auto north = ridgeNorth - fenceClear;
        addFence({0.f, north}, {edge.back().x + toeClear * 2.f, north});

        addCrestGate(firstDikeBeyond(fieldsCrestSouth), -1.f);
        addCrestGate(firstDikeBeyond(fieldsCrestNorth), 1.f);

        auto stone = SurfaceStyle {.tone = half.sign < 0.f ? 0.92f : 0.6f,
                                   .medium = Medium::Paper,
                                   .objectId = stairObject};

        for (auto isSouth: {true, false})
        {
            auto stair = stairsAt(isSouth).patch(half, "stairs");
            stair.stair.width += 0.3f;
            addStairFlight(mesh, stair.foot, stair.stair, stone);
        }
    }

private:
    // Outward of the land, each corner by its two sides.
    static Vector<Vec2> outset(const Vector<Vec2>& places)
    {
        auto result = Vector<Vec2> {};

        for (auto index = 0; index < places.size(); ++index)
        {
            auto normalOf = [&](int from)
            {
                auto side =
                    normalize(places[std::clamp(from + 1, 1, places.size() - 1)]
                              - places[std::clamp(from, 0, places.size() - 2)]);
                return Vec2 {-side.y, side.x};
            };

            auto before = normalOf(index - 1);
            auto mean = normalize(before + normalOf(index));
            result.add(places[index] + mean * (fenceClear / dot(mean, before)));
        }

        // The two halves meet there.
        result[0].x = 0.f;
        return result;
    }

    void addPost(const Vec2& place, float ground, float height, float width)
    {
        constexpr auto sunk = 0.3f;
        addBox(mesh,
               Frame::at(half.at(place, ground + (height - sunk) * 0.5f)),
               {width, height + sunk, width},
               wood);
    }

    void addBar(const Vec3& from, const Vec3& to, float thickness)
    {
        addBox(mesh,
               Frame::fromUpAndForward((from + to) * 0.5f, upward, to - from),
               {0.04f, thickness, distance(from, to)},
               wood);
    }

    void addFence(const Vec2& from, const Vec2& to)
    {
        auto reach = distance(from, to);
        auto spans = std::max(1, (int) std::lround(reach / 2.8f));

        for (auto post = 0; post <= spans; ++post)
            addPost(from + (to - from) * ((float) post / (float) spans),
                    0.f,
                    1.1f,
                    0.1f);

        for (auto height: {0.5f, 0.95f})
            addBar(half.at(from, height), half.at(to, height), 0.09f);
    }

    void addGate(const Vec2& from, const Vec2& to, float ground)
    {
        for (const auto& place: {from, to})
            addPost(place, ground, 1.35f, 0.18f);

        for (auto height: {0.25f, 0.5f, 0.75f, 1.1f})
            addBar(
                half.at(from, ground + height), half.at(to, ground + height), 0.08f);

        for (auto share: {0.02f, 0.5f, 0.98f})
            addPost(from + (to - from) * share, ground + 0.45f, 0.7f, 0.07f);
    }

    // Open, it is folded back along the outside of the fence.
    void addArrivalGate(const Vec2& from, const Vec2& to)
    {
        if (!isGateOpen)
            return addGate(from, to, 0.f);

        for (const auto& place: {from, to})
            addPost(place, 0.f, 1.35f, 0.18f);

        auto way = to - from;
        auto aside = normalize(Vec2 {-way.y, way.x}) * 0.2f;
        addGate(to + aside, to + way + aside, 0.f);
    }

    // Just past the end of the walk.
    void addCrestGate(int index, float northward)
    {
        const auto& dike = dikes()[index];
        auto across = normalize(dike.crestFar - dike.crestNear);
        auto beyond = Vec2 {-across.y, across.x};

        if (beyond.y * northward > 0.f)
            beyond = -beyond;

        auto shift = beyond * fenceClear;
        addGate(dike.crestNear + shift, dike.crestFar + shift, dike.height);
    }

    MeshData& mesh;
    Half half;
    bool isGateOpen = false;
    SurfaceStyle wood;
};

// The solid below four points that lie all but flat.
CameraObstacle slabUnder(const Array<Vec3, 4>& corners, float thickness)
{
    auto middle = Vec3 {};

    for (const auto& corner: corners)
        middle += corner * 0.25f;

    auto up = normalize(cross(corners[2] - corners[0], corners[3] - corners[1]));
    auto top = Frame::fromUpAndForward(
        middle, up.y < 0.f ? -up : up, corners[1] - corners[0]);
    auto reach = Vec2 {};

    for (const auto& corner: corners)
    {
        auto local = top.pointToLocal(corner);
        reach = max(reach, Vec2 {std::abs(local.x), std::abs(local.z)});
    }

    return {top.movedTo(top.pointAlong(0.f, -thickness * 0.5f, 0.f)),
            {reach.x * 2.f, thickness, reach.y * 2.f}};
}

void addDikeObstacles(Vector<CameraObstacle>& obstacles, const Half& half)
{
    // As far as a camera looks out from the walk.
    constexpr auto south = -80.f;
    constexpr auto north = fieldsCrestNorth - 40.f;

    for (auto index = firstDikeBeyond(south); dikes()[index].waterside.y > north;
         ++index)
    {
        const auto& from = dikes()[index];
        const auto& to = dikes()[index + 1];

        auto addStrip = [&](auto lineOf, float thickness)
        {
            auto [nearFrom, farFrom] = lineOf(from);
            auto [nearTo, farTo] = lineOf(to);
            obstacles.add(slabUnder({nearFrom, nearTo, farTo, farFrom}, thickness));
        };

        using Line = std::pair<Vec3, Vec3>;

        addStrip(
            [&](const RiverDike& dike)
            {
                return Line {half.at(dike.waterside, 0.f),
                             half.at(dike.crestNear, dike.height)};
            },
            0.4f);
        addStrip(
            [&](const RiverDike& dike)
            {
                return Line {half.at(dike.crestNear, dike.height),
                             half.at(dike.crestFar, dike.height)};
            },
            std::max(0.4f, from.height));
        addStrip(
            [&](const RiverDike& dike)
            {
                return Line {half.at(dike.crestFar, dike.height),
                             half.at(toeOf(dike), 0.f)};
            },
            0.4f);
    }
}

void addRidgeObstacles(Vector<CameraObstacle>& obstacles)
{
    constexpr auto size = Vec2 {9.f, facetSize.y};
    constexpr auto columns = 18;

    auto corner = [](int column, int row)
    {
        auto place = Vec2 {(float) column * size.x - ridgeSide,
                           ridgeSouth - (float) row * size.y};
        return Vec3 {place.x, fieldsLayout().heightAt(place), place.y};
    };

    for (auto row = 0; row < facetRows; ++row)
        for (auto column = 0; column < columns; ++column)
            obstacles.add(slabUnder({corner(column, row),
                                     corner(column, row + 1),
                                     corner(column + 1, row + 1),
                                     corner(column + 1, row)},
                                    1.f));
}

// Walls up to half the roof, which is as wide as the camera needs it there.
void addBuildingObstacles(Vector<CameraObstacle>& obstacles, const Half& half)
{
    // With the eaves, which hang over the walls.
    auto addGabled =
        [&](const Vec2& middle, const Vec2& along, const Vec2& size, float ridge)
    {
        constexpr auto eaves = 0.3f * 2.f;
        obstacles.add({Frame::fromUpAndForward(half.at(middle, ridge * 0.5f),
                                               upward,
                                               half.at(along, 0.f)),
                       {size.y + eaves, ridge, size.x + eaves}});
    };

    addGabled(cottage,
              {std::cos(cottageTurn), -std::sin(cottageTurn)},
              cottageSize,
              cottageRidge);
    addGabled(barn, barnAlong, barnSize, barnRidge);

    constexpr auto width = FieldsLayout::millRadius * 1.85f;

    for (auto turn: {0.f, halfPi * 0.5f})
        obstacles.add(
            {Frame::at(half.at(FieldsLayout::mill, FieldsLayout::millHeight * 0.5f))
                 .turnedAbout(upward, turn),
             {width, FieldsLayout::millHeight, width}});
}

// The banks with the water between them, the ramps and the bridge.
void addStreamObstacles(Vector<CameraObstacle>& obstacles)
{
    constexpr auto reach = StreamCourse::crestFar + 0.6f;
    constexpr auto height = StreamCourse::bankHeight;
    const auto& course = streamCourse();

    for (auto index = 0; index + 1 < course.stations.size(); ++index)
    {
        const auto& from = course.stations[index];
        const auto& to = course.stations[index + 1];

        if (to.bank > 0.5f)
            obstacles.add(slabUnder({from.aside(reach, height),
                                     from.aside(-reach, height),
                                     to.aside(-reach, height),
                                     to.aside(reach, height)},
                                    height));
    }

    for (const auto& floor: course.floors)
        if (floor.id.find("ramp") != std::string::npos
            || floor.id.find("bridge") != std::string::npos)
            obstacles.add(slabUnder({floor.corners[0],
                                     floor.corners[1],
                                     floor.corners[2],
                                     floor.corners[3]},
                                    0.3f));
}

Vec3 walkable(const Vec2& place)
{
    return {place.x, fieldsLayout().heightAt(place) + fieldsGroundLift, place.y};
}
} // namespace

const SurfaceNetwork& fieldsNetwork(FieldsStream stream)
{
    if (stream == FieldsStream::Rising)
    {
        static const auto rising = GroundBuilder {stream}.build();
        return rising;
    }

    if (stream == FieldsStream::There)
    {
        static const auto there = GroundBuilder {stream}.build();
        return there;
    }

    static const auto network = GroundBuilder {FieldsStream::None}.build();
    return network;
}

void addFieldsWalkworks(MeshData& mesh, bool isArrivalOpen)
{
    for (const auto& half: halves)
        WorkBuilder {mesh, half, isArrivalOpen && half.sign < 0.f}.addAll();
}

void settleFieldsMarks(MeshData& mesh)
{
    constexpr auto kept = 0.25f;

    // Where the land bends, less would sink into it.
    constexpr auto keptOnRidge = 0.5f;
    constexpr auto mostLift = 0.3f;

    for (auto& vertex: mesh.vertices)
    {
        if (vertex.objectId != landObject && vertex.objectId != roadObject)
            continue;

        auto place = Vec2 {vertex.position.x, vertex.position.z};
        auto land = fieldsLayout().heightAt(place);
        auto lift = vertex.position.y - land;

        if (lift > 0.f && lift < mostLift)
            vertex.position.y =
                land + lift * (fieldsLayout().isOnRidge(place) ? keptOnRidge : kept);
    }
}

Vector<CameraObstacle> fieldsObstacles(FieldsStream stream)
{
    auto obstacles = Vector<CameraObstacle> {};

    // The land, and over the water just the same.
    obstacles.add({Frame::at({0.f, -1.f, -200.f}), {400.f, 2.f, 340.f}});
    addRidgeObstacles(obstacles);

    for (const auto& half: halves)
    {
        addDikeObstacles(obstacles, half);
        addBuildingObstacles(obstacles, half);

        for (auto isSouth: {true, false})
            addObstacle(obstacles, stairsAt(isSouth).patch(half, "stairs"));
    }

    if (stream != FieldsStream::None)
        addStreamObstacles(obstacles);

    return obstacles;
}

Frame fieldsArrival()
{
    // So far in that a camera behind has room before the barn.
    constexpr auto inside = 4.6f;

    auto along = normalize(southEdge[3] - southEdge[2]);
    auto inward = Vec2 {along.y, -along.x};
    auto place = southEdge[2] + along * arrivalAlong + inward * inside;
    return Frame::fromUpAndForward(
        walkable({-place.x, place.y}), upward, halves[0].at(inward, 0.f));
}

Frame fieldsTakeOff()
{
    const auto& network = fieldsNetwork();
    auto top = Frame::at(walkable(FieldsLayout::ridgeMiddle));
    auto place = network.axesAt(*network.closestTo(top, 1.f)).position;
    return Frame::fromUpAndForward(place, upward, {-1.f, 0.f, 0.f});
}

Frame fieldsLanding()
{
    auto place = FieldsLayout::frontPlace(10.f, 49.f);
    return Frame::fromUpAndForward(walkable(place), upward, {-1.f, 0.f, 0.f});
}

Frame fieldsDikeWalk(bool isNight)
{
    auto index = firstDikeBeyond(-206.f);
    const auto& from = dikes()[index];
    const auto& to = dikes()[index + 1];
    const auto& half = halves[isNight ? 1 : 0];
    auto place =
        (from.crestNear + from.crestFar + to.crestNear + to.crestFar) * 0.25f;
    return Frame::fromUpAndForward(half.at(place, from.height),
                                   upward,
                                   half.at(to.crestNear - from.crestNear, 0.f));
}

WalkerPose fieldsPose(const Frame& spot, FieldsStream stream)
{
    const auto& network = fieldsNetwork(stream);
    auto point = *network.closestTo(spot, 1.f);
    auto axes = network.axesAt(point);
    auto heading =
        Vec2 {dot(spot.forward, axes.right()), dot(spot.forward, axes.forward)};
    return {network.patch(point.patch).id, point.position, normalize(heading)};
}

Vector<RouteStop> fieldsRoute(const Vector<Vec3>& points, FieldsStream stream)
{
    constexpr auto longestStep = 0.1f;
    constexpr auto shortestStep = 0.002f;

    // A walker is content with coming this near to a stop, so one closer to the edge
    // may be done with while the patch before is still walked on.
    constexpr auto clearOfEdge = 0.2f;

    const auto& network = fieldsNetwork(stream);
    auto stops = Vector<RouteStop> {};
    auto here = *network.closestTo(Frame::at(points[0]), 1.f);
    auto isStopDue = false;
    auto sinceEdge = 0.f;

    auto addStop = [&] { stops.add({network.patch(here.patch).id, here.position}); };

    for (const auto& point: points)
    {
        auto legLeft = distance(point, network.axesAt(here).position) * 1.5f + 1.f;

        while (legLeft > 0.f)
        {
            auto axes = network.axesAt(here);
            auto way = point - axes.position;
            auto flat = Vec2 {dot(way, axes.right()), dot(way, axes.forward)};

            if (length(flat) < longestStep)
                break;

            // Shorter where it would cut a corner, onto a patch that only touches.
            auto step = longestStep;
            auto next = network.walk(here, normalize(flat), step).end;

            while (next.patch != here.patch && !network.cross(here, next)
                   && step > shortestStep)
            {
                step *= 0.5f;
                next = network.walk(here, normalize(flat), step).end;
            }

            auto isNew = next.patch != here.patch;

            // On a narrow patch, as far in as the way goes.
            if (isNew && isStopDue)
            {
                if (auto crossing = network.cross(here, next))
                    here = crossing->leaving;

                addStop();
            }

            here = next;
            legLeft -= step;
            sinceEdge = isNew ? 0.f : sinceEdge + step;
            isStopDue |= isNew;

            if (isStopDue && sinceEdge >= clearOfEdge)
            {
                addStop();
                isStopDue = false;
            }
        }

        addStop();
        isStopDue = false;
    }

    return stops;
}

Vector<RouteStop> fieldsTour(FieldsStream stream)
{
    auto points = Vector<Vec3> {fieldsArrival().position};

    if (stream == FieldsStream::There)
    {
        const auto& course = streamCourse();
        const auto& from = course.stations[course.bridge];
        const auto& to = course.stations[course.bridge + 1];
        constexpr auto beside = StreamCourse::rampReach + 1.f;

        for (auto aside: {-beside, beside})
            points.add((from.aside(aside, fieldsGroundLift)
                        + to.aside(aside, fieldsGroundLift))
                       * 0.5f);
    }

    // Of a stair, and of the crest above it.
    auto onHalf = [&](int half, bool isSouth, bool isUp)
    {
        const auto& stairs = stairsAt(isSouth);
        const auto& dike = dikes()[stairs.stretch];
        auto foot = stairs.foot + stairs.inland;
        auto top = stairs.foot - stairs.inland * (stairs.flight.totalRun() + 1.2f);
        auto low = halves[half].at(foot, fieldsGroundLift);
        auto high = halves[half].at(top, dike.height);
        points.add(isUp ? low : high);
        points.add(isUp ? high : low);
    };

    // By every bend of the crest, both ends included.
    auto alongCrest = [&](int half, int from, int to)
    {
        auto onward = from < to ? 1 : -1;

        for (auto index = from; index != to + onward; index += onward)
        {
            const auto& dike = dikes()[index];
            points.add(halves[half].at((dike.crestNear + dike.crestFar) * 0.5f,
                                       dike.height));
        }
    };

    // From one stair to the other, and a little way past the northern.
    auto south = stairsAt(true).stretch;
    auto north = stairsAt(false).stretch;
    constexpr auto past = 5;

    onHalf(0, true, true);
    alongCrest(0, south + 1, north + past);
    alongCrest(0, north + past - 1, north + 1);
    onHalf(0, false, false);
    points.add(fieldsTakeOff().position);
    onHalf(1, false, true);
    alongCrest(1, north + 1, north + past);
    alongCrest(1, north + past - 1, south + 1);
    onHalf(1, true, false);

    points.add(walkable({60.f, -168.f}));

    auto corner = [&](int right, int left)
    {
        points.add(walkable(FieldsLayout::frontPlace(
            FieldsLayout::rightBorders[right], FieldsLayout::leftBorders[left])));
    };

    corner(3, 1);
    corner(1, 1);
    corner(1, 2);
    points.add(fieldsTakeOff().position);
    corner(2, 2);
    corner(0, 2);
    corner(0, 1);
    corner(1, 0);
    points.add(fieldsArrival().position);
    return fieldsRoute(points, stream);
}
} // namespace MissingFigure
