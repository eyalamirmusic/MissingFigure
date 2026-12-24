#include "DeskGround.h"

#include "DeskSurface.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto up = Vec3 {0.f, 1.f, 0.f};

// Clear of the surface, so that nothing drawn shows through.
constexpr auto lift = 0.02f;

Vec3 levelled(const Vec3& direction)
{
    return normalize(Vec3 {direction.x, 0.f, direction.z});
}

// Counter-clockwise.
Vector<Vec2> hullOf(Vector<Vec2> points)
{
    std::sort(points.begin(),
              points.end(),
              [](const Vec2& a, const Vec2& b)
              { return a.x < b.x || (a.x == b.x && a.y < b.y); });

    auto halfHull = [&](bool isUpper)
    {
        auto half = Vector<Vec2> {};

        for (auto index = 0; index < points.size(); ++index)
        {
            const auto& point = points[isUpper ? points.size() - 1 - index : index];

            while (half.size() >= 2)
            {
                auto before = half[half.size() - 2];

                if (cross2(half.back() - before, point - before) > 1.e-5f)
                    break;

                half.pop_back();
            }

            half.add(point);
        }

        half.pop_back();
        return half;
    };

    auto result = halfHull(false);

    for (const auto& point: halfHull(true))
        result.add(point);

    return result;
}

// Flat levels, joined by bends that touch both.
class GroundBuilder
{
public:
    // The outline of a level, or one of its holes.
    struct Side
    {
        int level = 0;
        int hole = -1;
    };

    int addLevel(const std::string& id, const Vec3& point, const Vec3& normal)
    {
        auto unit = normalize(normal);
        levels.add({id,
                    Frame::fromUpAndForward(point, unit, anyPerpendicular(unit)),
                    {},
                    {}});
        return levels.size() - 1;
    }

    void widen(const Side& side, const Vector<Vec3>& points)
    {
        for (const auto& point: points)
        {
            auto local = levels[side.level].frame.pointToLocal(point);
            pointsOf(side).add({local.x, -local.z});
        }
    }

    Side addHole(int level, const Vector<Vec3>& points)
    {
        levels[level].holes.add(Vector<Vec2> {});
        auto side = Side {level, levels[level].holes.size() - 1};
        widen(side, points);
        return side;
    }

    // Bends one level into the other where they meet, between the places on that
    // line nearest to `one` and `other`. `ahead` leads roughly from first to second.
    void bend(const Side& first,
              const Side& second,
              const Vec3& one,
              const Vec3& other,
              const Vec3& ahead,
              float radius)
    {
        const auto& from = levels[first.level];
        const auto& to = levels[second.level];
        const auto& fromUp = from.frame.up;
        const auto& toUp = to.frame.up;

        auto right = normalize(cross(fromUp, toUp));

        if (dot(cross(fromUp, right), ahead) < 0.f)
            right = -right;

        auto leaving = cross(fromUp, right);
        auto entering = cross(toUp, right);
        auto angle = std::atan2(dot(entering, fromUp), dot(entering, leaving));
        auto tangent = radius * std::tan(std::abs(angle) * 0.5f);

        auto onLine = [&](const Vec3& near)
        {
            auto onFirst =
                near - fromUp * dot(near - from.frame.position, fromUp);
            auto height = dot(onFirst - to.frame.position, toUp);
            return onFirst - leaving * (height / dot(leaving, toUp));
        };

        auto start = onLine(one);
        auto end = start + right * dot(onLine(other) - start, right);

        widen(first, {start - leaving * tangent, end - leaving * tangent});
        widen(second, {start + entering * tangent, end + entering * tangent});

        curves.add(CurvedPatch {
            .id = from.id + "-" + to.id,
            .start = {(start + end) * 0.5f - leaving * tangent, fromUp, leaving},
            .width = distance(start, end),
            .radius = radius,
            .angle = angle});
    }

    // Adds everything to `network`, put where the options have it.
    void addTo(SurfaceNetwork& network, const DeskGroundOptions& options) const
    {
        auto scale = options.scale;

        auto placed = [&](Frame frame)
        {
            frame.position = frame.position * scale;
            return options.placement * frame;
        };

        auto scaled = [&](Vector<Vec2> points)
        {
            for (auto& point: points)
                point = point * scale;

            return points;
        };

        for (auto curve: curves)
        {
            curve.start = placed(curve.start);
            curve.width *= scale;
            curve.radius *= scale;
            network.add(curve);
        }

        for (const auto& level: levels)
        {
            auto floor = FloorPatch {.id = level.id,
                                     .frame = placed(level.frame),
                                     .corners = scaled(hullOf(level.outline))};

            for (const auto& hole: level.holes)
                floor.blockers.add({scaled(hullOf(hole))});

            network.add(floor);
        }

        network.joinMatchingEdges();
    }

private:
    struct Level
    {
        std::string id;
        Frame frame;
        Vector<Vec2> outline;
        Vector<Vector<Vec2>> holes;
    };

    Vector<Vec2>& pointsOf(const Side& side)
    {
        auto& level = levels[side.level];
        return side.hole < 0 ? level.outline : level.holes[side.hole];
    }

    Vector<Level> levels;
    Vector<CurvedPatch> curves;
};

using AddObject = void (*)(MeshData&);

struct Extent
{
    Vec3 smallest;
    Vec3 largest;
};

Extent extentOf(AddObject add)
{
    // The aloe's leaves are higher, and reach out over the desk.
    constexpr auto overhead = 0.9f;

    auto mesh = MeshData {};
    add(mesh);

    auto result = Extent {{1.e6f, 1.e6f, 1.e6f}, {-1.e6f, -1.e6f, -1.e6f}};
    auto height = 0.f;

    for (const auto& vertex: mesh.vertices)
    {
        height = std::max(height, vertex.position.y);

        if (vertex.position.y <= overhead)
        {
            result.smallest = min(result.smallest, vertex.position);
            result.largest = max(result.largest, vertex.position);
        }
    }

    result.largest.y = height;
    return result;
}

Vector<Vec3> around(const Extent& extent, float room)
{
    const auto& a = extent.smallest;
    const auto& b = extent.largest;

    return {{a.x - room, 0.f, a.z},
            {a.x, 0.f, a.z - room},
            {b.x, 0.f, a.z - room},
            {b.x + room, 0.f, a.z},
            {b.x + room, 0.f, b.z},
            {b.x, 0.f, b.z + room},
            {a.x, 0.f, b.z + room},
            {a.x - room, 0.f, b.z}};
}

Vector<Vec3> circle(const Vec3& centre, float radius)
{
    constexpr auto sides = 12;
    auto result = Vector<Vec3> {};

    for (auto side = 0; side < sides; ++side)
    {
        auto angle = twoPi * (float) side / (float) sides;
        result.add(centre + Vec3 {std::cos(angle), 0.f, std::sin(angle)} * radius);
    }

    return result;
}

const ConvexSolid& solidOf(DeskObject object)
{
    const auto& solids = deskSurface().flatFaced();
    auto index = solids.getIndexIf([&](const ConvexSolid& solid)
                                   { return solid.thing() == object; });
    assert(index >= 0);
    return solids[index];
}

// The upper side of a box that leans: its four corners, the two highest first and
// the third below the second.
struct LeaningTop
{
    explicit LeaningTop(DeskObject object)
    {
        const auto& solid = solidOf(object);
        auto face = 0;

        for (auto other = 1; other < solid.faceCount(); ++other)
            if (solid.faceNormal(other).y > solid.faceNormal(face).y)
                face = other;

        normal = solid.faceNormal(face);
        auto unordered = solid.faceCorners(face);
        auto first = 0;
        auto lowest = 1.e6f;

        for (auto index = 0; index < 4; ++index)
        {
            auto height = -unordered[index].y - unordered[(index + 1) % 4].y;

            if (height < lowest)
            {
                lowest = height;
                first = index;
            }
        }

        for (auto index = 0; index < 4; ++index)
            corners.add(unordered[(first + index) % 4] + normal * lift);
    }

    Vec3 normal;
    Vector<Vec3> corners;
};

class DeskGroundPlan
{
public:
    explicit DeskGroundPlan(const DeskGroundOptions& optionsToUse)
        : options(optionsToUse)
    {
    }

    DeskGround build()
    {
        addDeskAndPage();
        addBook();
        addSetSquare();
        addPolyhedron();
        addVessel();

        auto ground = DeskGround {};
        ground.network = options.neighbour;
        builder.addTo(ground.network, options);
        ground.obstacles = obstacles();

        for (auto& obstacle: ground.obstacles)
        {
            obstacle.centre.position = obstacle.centre.position * options.scale;
            obstacle.centre = options.placement * obstacle.centre;
            obstacle.size = obstacle.size * options.scale;
        }

        ground.round = roundOn(ground.network);

        const auto& first = ground.round[0];
        ground.start = {
            first.patch, first.position, ground.round[1].position - first.position};
        return ground;
    }

private:
    using Side = GroundBuilder::Side;

    static Vec3 onPage(const Vec2& plan)
    {
        return {plan.x, DeskLayout::pageHeight, plan.y};
    }

    void addDeskAndPage()
    {
        constexpr auto fromEdge = 0.6f;

        desk = builder.addLevel("desk", {}, up);
        page = builder.addLevel("page", {0.f, DeskLayout::pageHeight, 0.f}, up);

        for (const auto& surface: deskWalkables())
            if (surface.name == "desk")
                for (const auto& corner: surface.corners)
                    builder.widen({desk},
                                  {{corner.x - std::copysign(fromEdge, corner.x),
                                    0.f,
                                    corner.z - std::copysign(fromEdge, corner.z)}});

        // Sides of the page that can be walked up, clear of what lies across them.
        const auto& corners = DeskLayout::sketchbook();
        auto underPage = builder.addHole(desk, {});
        const auto& left = corners.leftCorner;
        const auto& near = corners.nearCorner;
        const auto& right = corners.rightCorner;
        const auto& far = corners.farCorner;
        addPageSide(underPage, "near-left", left, near, 0.05f, 0.95f);
        addPageSide(underPage, "near-right", near, right, 0.04f, 0.2f);

        // The margin leaves over the rest of that side.
        if (options.hasMargin)
        {
            addPageSide(underPage, "right", near, right, 0.72f, 0.79f);
            addMargin();
        }
        else
            addPageSide(underPage, "right", near, right, 0.76f, 0.95f);

        addPageSide(underPage, "far", right, far, 0.05f, 0.95f);
        addPageSide(underPage, "far-left", far, left, 0.05f, 0.2f);
        addPageSide(underPage, "left", far, left, 0.8f, 0.95f);

        for (auto add: {&addPlantPot, &addBottle, &addGlass, &addMatchbook})
            builder.addHole(desk, around(extentOf(add), options.bodyRoom));

        auto smallBook = around(smallBookExtent(), options.bodyRoom);
        builder.addHole(page, smallBook);

        if (options.smallBookMovedBy != Vec3 {})
            builder.addHole(desk, smallBook);

        for (const auto& hole: options.pageHoles)
            builder.addHole(page, hole);

        for (const auto& hole: options.deskHoles)
            builder.addHole(desk, hole);
    }

    Extent smallBookExtent() const
    {
        auto extent = extentOf(&addSmallBook);
        extent.smallest += options.smallBookMovedBy;
        extent.largest += options.smallBookMovedBy;
        return extent;
    }

    void addMargin()
    {
        constexpr auto half = DeskLayout::marginWidth * 0.5f - 0.1f;

        // In line with the ends of the slopes beside it.
        auto start =
            pageSideBeyond - options.pageBend * std::tan(pageSideSlope * 0.5f);

        auto frame = DeskLayout::margin();
        auto at = [&](float side, float along)
        { return frame.pointAlong(side * half, 0.f, along); };

        builder.widen({page}, {at(-1.f, start), at(1.f, start)});

        auto margin = builder.addLevel("margin", frame.position, up);
        builder.widen({margin},
                      {at(-1.f, start),
                       at(1.f, start),
                       at(1.f, DeskLayout::marginLength),
                       at(-1.f, DeskLayout::marginLength)});

        auto room = options.bodyRoom * 0.5f;
        auto side = DeskLayout::marginWidth * 0.5f + room;
        auto end = DeskLayout::marginLength + room;
        builder.addHole(desk,
                        {frame.pointAlong(-side, 0.f, 0.f),
                         frame.pointAlong(side, 0.f, 0.f),
                         frame.pointAlong(side, 0.f, end),
                         frame.pointAlong(-side, 0.f, end)});
    }

    static constexpr auto pageSideBeyond = 0.04f;
    static constexpr auto pageSideSlope = radians(40.f);

    // A short slope with a bend at either end; a lizard hardly notices the page.
    void addPageSide(const Side& underPage,
                     const std::string& id,
                     const Vec2& from,
                     const Vec2& to,
                     float start,
                     float end)
    {
        constexpr auto slope = pageSideSlope;
        auto radius = options.pageBend;
        constexpr auto beyond = pageSideBeyond;

        auto along = onPage(to) - onPage(from);
        auto outward = cross(normalize(along), up);

        if (dot(outward, onPage(from)) < 0.f)
            outward = -outward;

        auto one = onPage(from) + along * start + outward * beyond;
        auto other = onPage(from) + along * end + outward * beyond;
        auto level = builder.addLevel(
            id, one, outward * std::sin(slope) + up * std::cos(slope));

        builder.bend(underPage, {level}, one, other, -outward, radius);
        builder.bend({level}, {page}, one, other, -outward, radius);
    }

    void addBook()
    {
        constexpr auto slope = radians(60.f);

        // Just clear of the round of the spine.
        constexpr auto ridge = -1.97f;

        // Clear of the set square, which hangs over the rest of the spine.
        constexpr auto nearEnd = -2.4f;
        constexpr auto farEnd = -0.2f;

        auto book = DeskLayout::bigBook();
        auto half = DeskLayout::bigBookSize * 0.5f;
        auto top = DeskLayout::bigBookSize.y;
        auto right = book.right();

        auto expanded = [&](float room)
        {
            auto result = Vector<Vec3> {};

            for (auto side: {-1.f, 1.f})
                for (auto end: {-1.f, 1.f})
                {
                    result.add(
                        book.pointAlong(side * (half.x + room), 0.f, end * half.z));
                    result.add(
                        book.pointAlong(side * half.x, 0.f, end * (half.z + room)));
                }

            return result;
        };

        builder.addHole(desk, expanded(options.bodyRoom));
        auto underBook = builder.addHole(page, expanded(options.bodyRoom));

        cover = builder.addLevel("cover", book.pointAlong(0.f, top, 0.f), up);
        builder.widen({cover},
                      {book.pointAlong(-half.x + 0.2f, top, -half.z + 0.3f),
                       book.pointAlong(half.x - 0.3f, top, -half.z + 0.3f),
                       book.pointAlong(half.x - 0.3f, top, half.z - 0.3f),
                       book.pointAlong(-half.x + 0.2f, top, half.z - 0.3f)});

        auto one = book.pointAlong(ridge, top, nearEnd);
        auto other = book.pointAlong(ridge, top, farEnd);
        auto spine = builder.addLevel(
            "spine", one, up * std::cos(slope) - right * std::sin(slope));

        builder.bend(underBook, {spine}, one, other, right, 0.45f);
        builder.bend({spine}, {cover}, one, other, right, 0.25f);
    }

    // On the upper face, from the right angle's corner.
    static Vec3 onPlate(float across, float along)
    {
        return DeskLayout::setSquare().pointAlong(
            across, DeskLayout::setSquareThickness + lift, along);
    }

    void addSetSquare()
    {
        auto frame = DeskLayout::setSquare();
        auto legs = DeskLayout::setSquareLegs;

        plate = builder.addLevel("set-square", onPlate(0.f, 0.f), frame.up);
        builder.widen({plate},
                      {onPlate(0.2f, 0.5f), onPlate(3.f, 0.3f), onPlate(0.4f, 5.f)});

        auto underPlate =
            builder.addHole(cover,
                            {onPlate(-0.3f, 0.3f),
                             onPlate(legs.x + 0.2f, 0.f),
                             onPlate(-0.3f, legs.y)});

        builder.bend(underPlate,
                     {plate},
                     onPlate(0.2f, 0.f),
                     onPlate(2.6f, 0.f),
                     levelled(frame.forward),
                     1.f);
    }

    // Down off the plate's long edge, near its tip, where it hangs over the top.
    void addPolyhedron()
    {
        constexpr auto slope = radians(31.f);
        constexpr auto startAlong = 5.2f;
        constexpr auto endAlong = 5.85f;
        constexpr auto height = DeskLayout::dodecahedronTop + lift;

        auto frame = DeskLayout::setSquare();
        auto middle = DeskLayout::dodecahedron().position;
        auto centre = Vec3 {middle.x, height, middle.z};
        top = builder.addLevel("polyhedron", centre, up);

        // Without the corner by the light box, which the way on cuts off.
        for (const auto& surface: deskWalkables())
            if (surface.name == "dodecahedron-top")
                for (const auto& corner: surface.corners)
                    if (corner.x > -2.f)
                        builder.widen({top}, {lerp(centre, corner, 0.9f)});

        builder.addHole(page, circle(onPage({middle.x, middle.z}), 2.1f));

        auto aside = -frame.right();
        auto down = aside * std::cos(slope) - up * std::sin(slope);
        auto normal = cross(frame.forward, down);
        auto level = builder.addLevel(
            "tip", onPlate(0.f, 0.f), normal.y > 0.f ? normal : -normal);

        auto below = [&](float along)
        {
            auto edge = onPlate(0.f, along);
            return edge + down * ((edge.y - height) / std::sin(slope));
        };

        auto underTip = builder.addHole(
            top, {onPlate(0.3f, 4.9f), onPlate(0.6f, 4.9f), onPlate(0.05f, 6.f)});

        builder.bend({plate},
                     {level},
                     onPlate(0.f, startAlong),
                     onPlate(0.f, endAlong),
                     aside,
                     0.25f);
        builder.bend(
            {level}, underTip, below(startAlong), below(endAlong), aside, 0.25f);
    }

    void addVessel()
    {
        const auto box = LeaningTop {DeskObject::LightBox};
        const auto packet = LeaningTop {DeskObject::Packet};
        auto height = Vec3 {0.f, DeskLayout::dodecahedronTop + lift, 0.f};

        // Across to the upper end of the light box.
        auto boxDown = levelled(box.normal);
        auto edge = box.corners[1] - box.corners[0];
        auto leaving = Vec3 {-1.95f, 0.f, -3.45f} + height;
        auto normal = cross(edge, box.corners[0] - leaving);
        auto bridge = builder.addLevel(
            "bridge", box.corners[0], normal.y > 0.f ? normal : -normal);
        auto light = builder.addLevel("light-box", box.corners[0], box.normal);

        auto alongEdge = normalize(edge) * 0.42f;
        builder.bend({top},
                     {bridge},
                     leaving - alongEdge,
                     leaving + alongEdge,
                     boxDown,
                     0.4f);
        builder.bend({bridge},
                     {light},
                     lerp(box.corners[0], box.corners[1], 0.08f),
                     lerp(box.corners[0], box.corners[1], 0.92f),
                     boxDown,
                     0.25f);

        // Over the hollow between the two, up to the packet's end.
        constexpr auto climb = radians(22.f);
        auto packetDown = levelled(packet.normal);
        edge = packet.corners[1] - packet.corners[0];
        normal = cross(edge, packetDown * std::cos(climb) + up * std::sin(climb));
        auto rise = builder.addLevel(
            "rise", packet.corners[0], normal.y > 0.f ? normal : -normal);
        auto dark = builder.addLevel("packet", packet.corners[0], packet.normal);

        builder.bend({light},
                     {rise},
                     {-3.36f, 3.1f, -3.3f},
                     {-3.46f, 3.f, -4.1f},
                     packetDown,
                     0.25f);

        auto isFirstNearer = packet.corners[0].z > packet.corners[1].z;
        auto upper = packet.corners[isFirstNearer ? 0 : 1];
        auto lower = packet.corners[isFirstNearer ? 3 : 2];
        auto far = packet.corners[isFirstNearer ? 1 : 0];

        // Less wide at the side where the way goes on, which bends as well.
        builder.bend({rise},
                     {dark},
                     lerp(upper, far, 0.2f),
                     lerp(upper, far, 0.92f),
                     packetDown,
                     0.3f);

        // Off its side to the rim, and down past the vessel onto the page.
        constexpr auto steep = radians(78.f);
        constexpr auto rim = Vec3 {-4.3f, 2.36f, -2.35f};
        normal = cross(lower - upper, rim - upper);
        normal = normal.y > 0.f ? normal : -normal;

        auto side = builder.addLevel("packet-side", upper, normal);
        auto outward = levelled(normal);
        auto wall = builder.addLevel(
            "vessel", rim, outward * std::sin(steep) + up * std::cos(steep));

        auto foot = DeskLayout::vessel().position;
        builder.addHole(desk, circle(foot, 1.95f));
        auto underVessel = builder.addHole(page, circle(foot, 1.95f));

        builder.bend({dark},
                     {side},
                     lerp(upper, lower, 0.22f),
                     lerp(upper, lower, 0.85f),
                     outward,
                     0.25f);
        builder.bend({side},
                     {wall},
                     {-5.f, rim.y, rim.z},
                     {-4.f, rim.y, rim.z},
                     outward,
                     0.4f);
        builder.bend({wall},
                     underVessel,
                     {-4.4f, 0.18f, -1.9f},
                     {-3.5f, 0.18f, -1.9f},
                     outward,
                     0.5f);
    }

    Vector<RouteStop> roundOn(const SurfaceNetwork& network) const
    {
        auto result = Vector<RouteStop> {};

        auto add = [&](const std::string& id, const Vector<Vec3>& places)
        {
            const auto& patch = network.patch(network.find(id));

            for (const auto& place: places)
                result.add({id,
                            patch.closestTo(options.placement.pointToWorld(
                                place * options.scale))});
        };

        auto addMiddles = [&](const Vector<std::string>& ids)
        {
            for (const auto& id: ids)
            {
                const auto& patch = network.patch(network.find(id));
                auto middle = Vec2 {};

                for (auto edge = 0; edge < patch.edgeCount(-1); ++edge)
                    middle += patch.edges[edge].from / (float) patch.edgeCount(-1);

                result.add({id, middle});
            }
        };

        add("page",
            {onPage({-2.6f, 1.9f}),
             onPage({-1.9f, 3.7f}),
             onPage({-1.6f, 4.8f}),
             onPage({-0.8f, 4.7f}),
             onPage({0.1f, 3.6f})});
        addMiddles({"page-spine", "spine", "spine-cover"});
        add("cover", {{2.9f, 0.f, 2.6f}, {3.8f, 0.f, 2.1f}});
        addMiddles({"cover-set-square"});
        add("set-square", {onPlate(1.f, 2.5f), onPlate(0.3f, 4.9f)});
        addMiddles({"set-square-tip", "tip", "tip-polyhedron"});
        add("polyhedron", {{-1.3f, 0.f, -2.75f}, {-1.6f, 0.f, -3.2f}});
        addMiddles({"polyhedron-bridge",
                    "bridge",
                    "bridge-light-box",
                    "light-box",
                    "light-box-rise",
                    "rise",
                    "rise-packet",
                    "packet",
                    "packet-packet-side",
                    "packet-side",
                    "packet-side-vessel",
                    "vessel",
                    "vessel-page"});
        add("page", {onPage({-4.1f, -0.7f}), onPage({-3.5f, 0.8f})});
        return result;
    }

    static CameraObstacle boxOf(const Extent& extent)
    {
        return {Frame::at((extent.smallest + extent.largest) * 0.5f),
                extent.largest - extent.smallest};
    }

    static CameraObstacle boxOf(DeskObject object)
    {
        constexpr auto thickness = 0.19f;
        const auto face = LeaningTop {object};
        const auto& corners = face.corners;
        auto middle = (corners[0] + corners[2]) * 0.5f;

        return {Frame::fromUpAndForward(
                    middle - face.normal * (thickness * 0.5f + lift),
                    face.normal,
                    corners[0] - corners[3]),
                {distance(corners[0], corners[1]),
                 thickness,
                 distance(corners[0], corners[3])}};
    }

    Vector<CameraObstacle> obstacles() const
    {
        constexpr auto plateSlabs = 5;

        auto size = DeskLayout::bigBookSize;
        auto book = DeskLayout::bigBook();
        auto polyhedron = DeskLayout::dodecahedron();
        auto polyhedronHeight =
            DeskLayout::dodecahedronTop - DeskLayout::pageHeight;

        // The desk's own thickness does not matter: nobody gets under it.
        auto result = Vector<CameraObstacle> {
            {Frame::at({0.f, -0.5f, -1.f}), {30.f, 1.f, 24.f}},
            {book.movedTo(book.pointAlong(0.f, size.y * 0.5f, 0.f)), size},
            {polyhedron.movedTo(
                 polyhedron.pointAlong(0.f, polyhedronHeight * 0.5f, 0.f)),
             {2.6f, polyhedronHeight, 2.6f}},
            {Frame::at(DeskLayout::vessel().pointAlong(0.f, 1.16f, 0.f)),
             {2.3f, 2.32f, 2.3f}},
            boxOf(DeskObject::LightBox),
            boxOf(DeskObject::Packet)};

        for (auto add:
             {&addPlantPot, &addBottle, &addGlass, &addMatchbook})
            result.add(boxOf(extentOf(add)));

        result.add(boxOf(smallBookExtent()));

        if (options.hasMargin)
        {
            constexpr auto deep = DeskLayout::pageHeight;
            constexpr auto along = DeskLayout::marginLength;
            auto margin = DeskLayout::margin();
            result.add(
                {margin.movedTo(margin.pointAlong(0.f, -deep * 0.5f, along * 0.5f)),
                 {DeskLayout::marginWidth, deep, along}});
        }

        auto frame = DeskLayout::setSquare();
        auto legs = DeskLayout::setSquareLegs;
        auto thickness = DeskLayout::setSquareThickness;
        auto slab = legs.y / (float) plateSlabs;

        for (auto index = 0; index < plateSlabs; ++index)
        {
            auto along = ((float) index + 0.5f) * slab;
            auto width = legs.x * (1.f - along / legs.y);
            result.add({frame.movedTo(frame.pointAlong(
                            width * 0.5f, thickness * 0.5f, along)),
                        {width, thickness, slab}});
        }

        return result;
    }

    const DeskGroundOptions& options;
    GroundBuilder builder;
    int desk = 0;
    int page = 0;
    int cover = 0;
    int plate = 0;
    int top = 0;
};
} // namespace

DeskGround makeDeskGround(const DeskGroundOptions& options)
{
    return DeskGroundPlan {options}.build();
}

const DeskGround& deskGround()
{
    static const auto ground = makeDeskGround({});
    return ground;
}
} // namespace MissingFigure
