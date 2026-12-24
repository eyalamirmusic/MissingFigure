#include "DeskSite.h"

#include "PaperStrip.h"

#include <BookPassage/BookPassage.h>
#include <Desk/DeskObjects.h>
#include <Desk/DeskPlace.h>
#include <Figures/Curves.h>
#include <Reptiles/DeskGround.h>
#include <Reptiles/ReptileCircuit.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto scale = passageDeskScale;

// The passage comes in over where the print has it, so here it lies on the desk
// behind the page.
constexpr auto smallBookMovedBy =
    Vec3 {1.9f, -DeskLayout::pageHeight, -3.2f};

// The passage's stones lie on the page and not in it.
constexpr auto groundLift = 0.01f;

const Frame& deskPlacement()
{
    static const auto placement = passageDesk();
    return placement;
}

// The page under the passage, in convex pieces that overlap. The first leaves room
// for whatever stands at the court's end.
Vector<Vector<Vec3>> underPassage()
{
    constexpr auto pieces = 10;
    constexpr auto overlap = 0.05f;
    constexpr auto beforeLanding = 4.f;
    constexpr auto depth = 1.5f;

    auto result = Vector<Vector<Vec3>> {};
    auto toDesk = deskPlacement().inverse();

    auto add = [&](float from, float to)
    {
        auto corners = Vector<Vec3> {};

        for (auto along: {from, to})
            for (auto out: {-depth, passageWidth(std::max(along, 0.f))})
                corners.add(toDesk.pointToWorld(passageGroundPoint(along, out))
                            * (1.f / scale));

        result.add(corners);
    };

    add(-passageLandingLength - beforeLanding, 0.f);

    for (auto piece = 0; piece < pieces; ++piece)
    {
        constexpr auto length = passageLength / (float) pieces;
        auto from = (float) piece * length;
        add(from - overlap, from + length);
    }

    return result;
}

// A closed book lying round the passage behind a door, as low and high along the
// right, up and forward of the door's frame. The front is just before the door, where
// the vestibule's cut still reaches.
struct Housing
{
    static constexpr auto low = Vec3 {-5.25f, -DeskLayout::pageHeight * scale, -0.02f};
    static constexpr auto high = Vec3 {1.05f, 2.5f, 5.f};
};

Frame courtDoorFrame()
{
    return bookPassage().findEnd("passage.court")->joint();
}

Frame marginDoorFrame()
{
    auto margin = DeskLayout::margin();
    return deskToSite(
        margin.movedTo(margin.pointAlong(0.f, 0.f, DeskLayout::marginLength)));
}

CameraObstacle housingPart(const Frame& door, const Vec3& low, const Vec3& high)
{
    auto middle = (low + high) * 0.5f;
    return {door.movedTo(door.pointAlong(middle.x, middle.y, middle.z)), high - low};
}

constexpr auto housingRoom = 0.35f;

// The ground under the book behind a door, with room for a body round it, and as much
// as `before` in front.
Vector<Vec3> underHousing(const Frame& door, float before)
{
    constexpr auto room = housingRoom;

    auto toDesk = deskPlacement().inverse();
    auto result = Vector<Vec3> {};

    for (auto side: {Housing::low.x - room, Housing::high.x + room})
        for (auto onward: {Housing::low.z - before, Housing::high.z + room})
            result.add(toDesk.pointToWorld(door.pointAlong(side, 0.f, onward))
                       * (1.f / scale));

    return result;
}

void addHousing(DeskSite& site, const Frame& door)
{
    constexpr auto low = Housing::low;
    constexpr auto high = Housing::high;
    constexpr auto cover = 0.13f;
    constexpr auto overhang = 0.1f;

    constexpr auto pages =
        SurfaceStyle {.tone = 0.8f, .medium = Medium::Paper, .objectId = 960};
    constexpr auto boards =
        SurfaceStyle {.tone = 0.3f, .medium = Medium::Cloth, .objectId = 961};
    constexpr auto leaf =
        SurfaceStyle {.tone = 0.42f, .medium = Medium::Wood, .objectId = 962};
    constexpr auto ink =
        SurfaceStyle {.tone = 0.15f, .medium = Medium::Cloth, .objectId = 963};

    // Without the faces turned to any of `open`, which only a camera inside the book
    // would see, and which it has to see past.
    auto add = [&](const Vec3& from,
                   const Vec3& to,
                   const SurfaceStyle& style,
                   const Vector<Vec3>& open = {})
    {
        auto part = housingPart(door, from, to);
        auto box = MeshData {};
        addBox(box, part.centre, part.size, style);

        auto seen = MeshData {};
        seen.vertices = box.vertices;

        for (auto index = 0; index + 2 < box.indices.size(); index += 3)
        {
            const auto& normal = box.vertices[(int) box.indices[index]].normal;
            auto isOpen = false;

            for (const auto& way: open)
                isOpen = isOpen || dot(normal, way) > 0.5f;

            if (!isOpen)
                seen.addTriangle(box.indices[index],
                                 box.indices[index + 1],
                                 box.indices[index + 2]);
        }

        site.staticMesh.append(seen);
    };

    add(low, high, pages);

    // Gatherings of leaves.
    constexpr auto gatherings = 18;
    constexpr auto line = 0.008f;
    constexpr auto proud = 0.012f;

    for (auto index = 1; index < gatherings; ++index)
    {
        auto level = mix(low.y, high.y, (float) index / (float) gatherings);
        add({low.x - proud, level - line, low.z - proud},
            {high.x + proud, level + line, high.z + proud},
            ink,
            {door.up, -door.up});
    }

    auto topLow = Vec3 {low.x - overhang, high.y, low.z - overhang};
    auto topHigh = Vec3 {high.x + overhang, high.y + cover, high.z + overhang};
    add(topLow, topHigh, boards);

    // The spine, and the lower board where the door's own paper leaves room for it.
    add({low.x - overhang, low.y, high.z},
        {high.x + overhang, high.y, high.z + overhang},
        boards);
    add({low.x - overhang, low.y, 0.02f},
        {high.x + overhang, low.y + cover, high.z + overhang},
        boards);

    // A border that stays, round a door that the cut takes away.
    constexpr auto opening = 0.535f;
    constexpr auto lintel = 1.91f;
    constexpr auto border = 0.07f;
    constexpr auto borderFront = low.z - 0.03f;

    auto addToFront = [&](const Vec3& from, const Vec3& to, const SurfaceStyle& style)
    {
        add(from,
            to,
            style,
            {door.forward, door.up, -door.up, door.right(), -door.right()});
    };

    for (auto side: {-opening - border, opening})
        addToFront({side, 0.012f, borderFront},
                   {side + border, lintel + border, low.z},
                   ink);

    addToFront(
        {-opening, lintel, borderFront}, {opening, lintel + border, low.z}, ink);

    // The cut reaches 5 cm out of the door.
    addToFront({-0.5f, 0.012f, low.z - 0.022f}, {0.5f, 1.88f, low.z}, leaf);
    addToFront(
        {0.36f, 0.92f, low.z - 0.028f}, {0.42f, 0.98f, low.z - 0.022f}, ink);

    site.housings.add(housingPart(door, low, high));

    // Open behind the door, for the camera of someone who stands with their back to
    // it. The walls of a vestibule close what is left open here.
    constexpr auto behindDoor = 0.84f;
    site.obstacles.add(housingPart(door, low, {-behindDoor, high.y, high.z}));
    site.obstacles.add(housingPart(door, {behindDoor, low.y, low.z}, high));
    site.obstacles.add(housingPart(door, topLow, topHigh));
}

class SiteBuilder
{
public:
    DeskSite build()
    {
        addMeshes();

        auto pageHoles = underPassage();
        pageHoles.add(underHousing(courtDoorFrame(), 0.f));

        auto ground = makeDeskGround({.placement = deskPlacement(),
                                      .scale = scale,
                                      .bodyRoom = 0.25f,
                                      .pageBend = 0.22f,
                                      .pageHoles = pageHoles,
                                      .deskHoles = {underHousing(marginDoorFrame(),
                                                                 housingRoom)},
                                      .neighbour = bookPassage().network,
                                      .smallBookMovedBy = smallBookMovedBy,
                                      .hasMargin = true});

        site.network = ground.network;
        site.obstacles = bookPassage().cameraObstacles;

        for (const auto& obstacle: ground.obstacles)
            site.obstacles.add(obstacle);

        site.start = {"passage.landing", {}, {0.f, 1.f}};
        site.courtDoor = {"passage.landing", courtDoorFrame()};
        site.marginDoor = {"margin", marginDoorFrame()};

        for (const auto& door: {site.courtDoor, site.marginDoor})
            addHousing(site, door.frame);

        addWalks(ground.round);
        addPaperStrip(site.staticMesh, site.network, ground.round);
        return site;
    }

private:
    void addMeshes()
    {
        auto tiles = Vector<int> {};

        for (const auto& station: deskCircuit().stations())
            tiles.add(station.tile);

        site.staticMesh = buildDeskMesh(tiles, smallBookMovedBy);
        addPageMargin(site.staticMesh);

        for (auto& vertex: site.staticMesh.vertices)
            placeOnSite(vertex);

        auto first = site.staticMesh.vertices.size();
        const auto& passage = bookPassage();
        site.staticMesh.append(passage.mesh);

        auto lifts = Vector<float> {};
        lifts.resize(passage.mesh.vertices.size());

        for (const auto& solid: passage.solids)
            if (solid.name == "ground")
                for (auto index = 0; index < solid.indexCount; ++index)
                    lifts[(int) passage.mesh.indices[solid.firstIndex + index]] =
                        groundLift;

        for (auto index = 0; index < lifts.size(); ++index)
            site.staticMesh.vertices[first + index].position.y += lifts[index];

        site.room = buildRoomMesh();

        for (auto& vertex: site.room.vertices)
            placeOnSite(vertex);
    }

    // Places are on the desk's plan.
    void add(Vector<RouteStop>& stops, const std::string& id, const Vec2& plan) const
    {
        const auto& patch = site.network.patch(site.network.find(id));
        auto height = id == "desk" ? 0.f : DeskLayout::pageHeight;
        stops.add({id, patch.closestTo(deskToSite(Vec3 {plan.x, height, plan.y}))});
    }

    // Down a side of the page, this far along it from the middle, as a stop in the
    // middle of each of its three patches.
    void addPageSide(Vector<RouteStop>& stops,
                     const std::string& side,
                     const Vec2& along) const
    {
        for (const auto& id: {side + "-page", side, "desk-" + side})
        {
            const auto& patch = site.network.patch(site.network.find(id));
            auto middle = Vec2 {};
            auto count = patch.edgeCount(-1);

            for (auto edge = 0; edge < count; ++edge)
                middle += patch.edges[edge].from / (float) count;

            auto aside = deskToSite(Vec3 {along.x, 0.f, along.y})
                         - deskToSite(Vec3 {});
            auto place = patch.axesAt(middle).position + aside;
            stops.add({id, patch.closestTo(place)});
        }
    }

    void addWalks(const Vector<RouteStop>& round)
    {
        // Off the page beside the big book, round its near end and the glass, and up
        // to where the animals rise.
        auto toRound = Vector<RouteStop> {};
        add(toRound, "page", {5.4f, -1.85f});
        addPageSide(toRound, "right", {});
        add(toRound, "desk", {6.25f, -0.9f});
        add(toRound, "desk", {6.9f, 3.f});
        add(toRound, "desk", {6.4f, 6.3f});
        add(toRound, "desk", {4.9f, 8.2f});
        add(toRound, "desk", {2.4f, 8.4f});
        add(toRound, "desk", {-0.2f, 7.8f});
        add(toRound, "desk", {-0.75f, 6.75f});

        auto up = Vector<RouteStop> {};
        addPageSide(up, "near-left", {2.27f, 1.75f});

        for (auto index = up.size() - 1; index >= 0; --index)
            toRound.add(up[index]);

        add(toRound, "page", {-0.9f, 5.4f});

        site.walkOut = passageWalk();

        for (const auto& stop: toRound)
            site.walkOut.add(stop);

        // Joining the round where the animals turn for the book, never against them.
        constexpr auto joins = 3;

        for (auto index = 0; index <= round.size(); ++index)
            site.walkOut.add(round[(joins + index) % round.size()]);

        for (auto index = toRound.size() - 1; index >= 0; --index)
            site.walkOut.add(toRound[index]);

        auto& margin = site.network.patch(site.network.find("margin"));
        auto end =
            margin.closestTo(site.marginDoor.frame.pointAlong(0.f, 0.f, -0.3f));

        // Wide of the passage, where the change begins.
        add(site.walkOut, "page", {5.65f, -1.9f});
        add(site.walkOut, "page", {6.f, -2.4f});
        site.walkOut.add({"margin", end});

        site.walkBack.add({"margin", end});
        add(site.walkBack, "page", {5.95f, -2.7f});
        add(site.walkBack, "page", {5.45f, -2.1f});

        const auto& passage = passageWalk();

        for (auto index = passage.size() - 1; index >= 0; --index)
            site.walkBack.add(passage[index]);
    }

    DeskSite site;
};
} // namespace

const DeskSite& deskSite()
{
    static const auto site = SiteBuilder {}.build();
    return site;
}

namespace
{
// Along the passage, and on past its end by the way to it.
float alongOrPast(const Vec3& ground)
{
    // On top of the big book one is beyond the change, however near its foot.
    constexpr auto heightCounts = 4.f;
    constexpr auto lowEnough = 0.4f;

    auto along = passageAlong(ground);
    auto here = passageSection(std::min(along, passageLength)).pointToLocal(ground);
    auto isInPassage = along <= passageLength && here.x < 0.f
                       && here.x > -passageWidth(along) && here.y < lowEnough;

    if (isInPassage)
        return along;

    auto last = passageSection(passageLength).pointToLocal(ground);
    auto aside = last.x - std::clamp(last.x, -passageWidth(passageLength), 0.f);
    auto away = length(Vec2 {aside, last.z}) + std::abs(last.y) * heightCounts;
    return passageLength + away;
}
} // namespace

float deskForm(const Vec3& ground)
{
    // All of it before the desk's first slopes.
    constexpr auto start = (passageLength - 4.6f) / passageLength;
    constexpr auto end = (passageLength + 1.f) / passageLength;

    return passageEase(alongOrPast(ground), start, end);
}

namespace
{
// How far the ground is level, 0 to 1, here and as far ahead as the camera looks.
float levelAhead(const Frame& body)
{
    constexpr auto within = 0.3f;
    constexpr auto stride = 0.35f;
    constexpr auto strides = 8;
    const auto steep = std::cos(radians(30.f));

    const auto& network = deskSite().network;
    auto level = body.up.y;

    if (auto point = network.closestTo(body, within))
    {
        auto axes = network.axesAt(*point);
        auto way =
            Vec2 {dot(body.forward, axes.right()), dot(body.forward, axes.forward)};

        // A little further off it counts a little less, so that it slows down evenly.
        for (auto index = 1; index <= strides; ++index)
        {
            auto end = network.walk(*point, way, stride * (float) index).end;
            auto far = (float) index / (float) (strides + 1);
            auto there = network.axesAt(end).up.y;
            level = std::min(level, mix(there, 1.f, far * far));
        }
    }

    return easeBetween(steep, 1.f, level);
}
} // namespace

void DeskPace::step(const Frame& body, float room, float seconds)
{
    constexpr auto gainedInASecond = 0.6f;
    constexpr auto careful = 1.5f;
    constexpr auto careless = 4.f;

    auto most = mix(1.f, at(body), easeBetween(careful, careless, room));
    pace = std::min(most, pace + gainedInASecond * seconds);
}

float DeskPace::at(const Frame& body)
{
    constexpr auto fastest = 2.5f;

    // Once a lizard altogether, and not on the last of the margin.
    constexpr auto from = passageLength + 1.f;
    constexpr auto gains = 4.f;
    constexpr auto beforeDoor = 1.f;

    auto toDoor = distance(body.position, deskSite().marginDoor.frame.position);
    auto share = easeBetween(from, from + gains, alongOrPast(body.position))
                 * easeBetween(beforeDoor, beforeDoor + gains, toDoor);

    // The turning of up is already as fast as is comfortable to watch.
    if (share > 0.f)
        share *= levelAhead(body);

    return 1.f + (fastest - 1.f) * share;
}

void placeOnSite(MeshVertex& vertex)
{
    const auto& placement = deskPlacement();
    vertex.position = placement.pointToWorld(vertex.position * scale);
    vertex.normal = placement.directionToWorld(vertex.normal);
    vertex.markDirection = placement.directionToWorld(vertex.markDirection);
    vertex.surface = vertex.surface * scale;
}

Vec3 deskToSite(const Vec3& point)
{
    return deskPlacement().pointToWorld(point * scale);
}

Frame deskToSite(Frame frame)
{
    frame.position = frame.position * scale;
    return deskPlacement() * frame;
}

Frame siteToDesk(const Frame& frame)
{
    auto result = deskPlacement().inverse() * frame;
    result.position = result.position * (1.f / scale);
    return result;
}
} // namespace MissingFigure
