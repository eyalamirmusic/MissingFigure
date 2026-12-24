#include <Canal/CanalPlace.h>
#include <Traversal/Walker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace CanalChecks
{
constexpr auto headroom = 1.9f;
constexpr auto nothing = 1000.f;

const SurfaceNetwork& network(bool spanBuilt)
{
    static const auto untouched = canalNetwork(false);
    static const auto built = canalNetwork(true);
    return spanBuilt ? built : untouched;
}

MeshData wholeMesh(bool spanBuilt)
{
    const auto& layout = canalLayout();
    const auto& panel = canalSpanPanel();
    auto fold = spanBuilt ? 1.f : 0.f;
    auto mesh = layout.stone;
    mesh.append(layout.wheel, layout.wheelFrame);
    mesh.append(layout.bird, layout.birdFrame);
    mesh.append(panel.sheetMesh(fold, spanBuilt), panel.frame());
    mesh.append(panel.detailMesh(fold, spanBuilt), panel.frame());
    return mesh;
}

// The nearest surface straight above a point, and straight below it.
struct Clearance
{
    float above = nothing;
    float below = nothing;
};

Clearance clearanceAt(const MeshData& mesh, const Vec3& from)
{
    auto result = Clearance {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        const auto& b = mesh.vertices[(int) mesh.indices[index + 1]].position;
        const auto& c = mesh.vertices[(int) mesh.indices[index + 2]].position;

        if (std::max({a.x, b.x, c.x}) < from.x || std::min({a.x, b.x, c.x}) > from.x
            || std::max({a.z, b.z, c.z}) < from.z
            || std::min({a.z, b.z, c.z}) > from.z)
            continue;

        auto side = [&](const Vec3& p, const Vec3& q)
        {
            return (q.x - p.x) * (from.z - p.z) - (q.z - p.z) * (from.x - p.x);
        };

        auto nearA = side(b, c);
        auto nearB = side(c, a);
        auto nearC = side(a, b);
        auto area = nearA + nearB + nearC;

        if (std::abs(area) < 1.e-9f || nearA * area < 0.f || nearB * area < 0.f
            || nearC * area < 0.f)
            continue;

        auto height = (a.y * nearA + b.y * nearB + c.y * nearC) / area - from.y;

        if (height >= 0.f)
            result.above = std::min(result.above, height);
        else
            result.below = std::min(result.below, -height);
    }

    return result;
}

Vector<SurfacePoint> samplesOf(const SurfaceNetwork& surfaces, int patch)
{
    auto low = Vec2 {nothing, nothing};
    auto high = -low;
    const auto& surface = surfaces.patch(patch);

    for (const auto& edge: surface.edges)
    {
        low = {std::min(low.x, edge.from.x), std::min(low.y, edge.from.y)};
        high = {std::max(high.x, edge.from.x), std::max(high.y, edge.from.y)};
    }

    auto samples = Vector<SurfacePoint> {};
    auto size = high - low;
    auto columns = std::max(4, (int) (size.x / 0.45f));
    auto rows = std::max(4, (int) (size.y / 0.45f));

    for (auto row = 0; row <= rows; ++row)
    {
        for (auto column = 0; column <= columns; ++column)
        {
            // Just inside the edges, where a body still has the floor under it.
            auto share = [](int i, int count)
            { return 0.02f + 0.96f * (float) i / (float) count; };
            samples.add({patch,
                         {low.x + size.x * share(column, columns),
                          low.y + size.y * share(row, rows)}});
        }
    }

    return samples;
}

std::set<std::string> reachableFrom(const SurfaceNetwork& surfaces,
                                    const std::string& start)
{
    auto found = std::set<std::string> {};
    auto waiting = Vector<int> {surfaces.find(start)};

    while (!waiting.empty())
    {
        auto patch = waiting.back();
        waiting.resize(waiting.size() - 1);

        if (patch < 0 || !found.insert(surfaces.patch(patch).id).second)
            continue;

        for (const auto& edge: surfaces.patch(patch).edges)
            for (const auto& portal: edge.portals)
                waiting.add(portal.patch);
    }

    return found;
}

// Walks straight at each point in turn. The name of the first leg that fails, or "".
std::string walkThrough(const SurfaceNetwork& surfaces, const Vector<Vec3>& stops)
{
    auto walker = Walker {surfaces};
    walker.turnSpeed = 0.f;

    if (!walker.placeNear(Frame::at(stops[0])))
        return "start";

    constexpr auto seconds = 1.f / 60.f;

    for (auto stop = 1; stop < stops.size(); ++stop)
    {
        auto left = distance(stops[stop - 1], stops[stop]) * 2.f + 1.f;

        for (;; left -= 1.4f * seconds)
        {
            auto wish = stops[stop] - walker.frame().position;

            if (length(wish) < 0.12f)
                break;

            if (left < 0.f)
                return walker.patchId() + " to stop " + std::to_string(stop);

            walker.advance(normalize(wish), 1.4f, seconds);
        }
    }

    return "";
}

Vector<Vec3> reversed(Vector<Vec3> stops)
{
    std::reverse(stops.begin(), stops.end());
    return stops;
}

// From the low door round behind the mill and down to the worn tread.
Vector<Vec3> longWay()
{
    return {{-7.f, 0.f, 9.2f},
            {2.f, 0.f, 8.f},
            {2.f, 0.f, 15.f},
            {1.8f, 0.f, 16.9f},
            {4.6f, 1.02f, 16.9f},
            {16.6f, 1.02f, 16.9f},
            {16.6f, 1.02f, 11.4f},
            {16.6f, 2.04f, 8.f},
            {16.6f, 3.06f, 4.5f},
            {16.f, 3.06f, -8.f},
            {0.f, 3.06f, -8.f},
            {0.f, 3.06f, -6.8f},
            {0.f, 1.36f, -3.4f}};
}

using GridPoint = std::tuple<int, int, int>;

GridPoint gridPoint(const Vec3& position)
{
    auto round = [](float value) { return (int) std::lround(value * 5000.f); };
    return {round(position.x), round(position.y), round(position.z)};
}

struct SolidReport
{
    int solids = 0;
    int open = 0;
    int insideOut = 0;
    int againstNormals = 0;
};

// Each run of one objectId is a solid.
SolidReport inspect(const MeshData& mesh)
{
    auto report = SolidReport {};
    auto balance = std::map<std::pair<GridPoint, GridPoint>, int> {};
    auto volume = 0.0;
    auto origin = Vec3 {};

    auto finish = [&]
    {
        auto isOpen = std::any_of(balance.begin(),
                                  balance.end(),
                                  [](const auto& edge) { return edge.second != 0; });
        report.open += isOpen ? 1 : 0;
        report.insideOut += volume <= 0.0 ? 1 : 0;
        ++report.solids;
        balance.clear();
        volume = 0.0;
    };

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        auto at = [&](int corner) -> const MeshVertex&
        { return mesh.vertices[(int) mesh.indices[index + corner]]; };

        auto isNew =
            index == 0
            || at(0).objectId
                   != mesh.vertices[(int) mesh.indices[index - 1]].objectId;

        if (isNew)
        {
            if (index > 0)
                finish();

            origin = at(0).position;
        }

        auto a = at(0).position - origin;
        auto b = at(1).position - origin;
        auto c = at(2).position - origin;
        auto normal = cross(b - a, c - a);
        volume += (double) dot(a, cross(b, c));

        if (dot(normal, at(0).normal + at(1).normal + at(2).normal) < 0.f)
            ++report.againstNormals;

        for (auto side = 0; side < 3; ++side)
        {
            auto from = gridPoint(at(side).position);
            auto to = gridPoint(at((side + 1) % 3).position);

            if (from < to)
                ++balance[{from, to}];
            else if (to < from)
                --balance[{to, from}];
        }
    }

    finish();
    return report;
}
} // namespace CanalChecks

auto tCanalSpan = test("Canal/theSpanMeetsBothLandings") = []
{
    const auto& panel = canalSpanPanel();
    auto treads = panel.treads();
    const auto& first = treads[0];
    const auto& last = treads.back();
    auto start = first.frame.pointAlong(0.f, 0.f, -first.depth * 0.5f);
    auto end = last.frame.pointAlong(0.f, 0.f, last.depth * 0.5f);

    check(distance(start, {0.f, 0.f, 0.f}) < 0.002f);

    // The worn tread begins where the rolled edge ends.
    auto far = canalLayout().findAnchor("far.tread");
    check(far != nullptr);
    check(std::abs(end.y - far->frame.position.y) < 0.002f);
    auto edge = CanalChecks::clearanceAt(canalLayout().stone,
                                         end + Vec3 {0.f, 0.2f, -0.005f});
    check(std::abs(edge.below - 0.2f) < 0.004f);
    auto air = CanalChecks::clearanceAt(canalLayout().stone,
                                        end + Vec3 {0.f, 0.2f, 0.01f});
    check(air.below > 1.5f);
};

auto tCanalFold = test("Canal/theFoldClearsTheStoneAroundIt") = []
{
    const auto& panel = canalSpanPanel();
    auto widest = 0.f;
    auto furthest = 0.f;
    auto lowestOverLedge = CanalChecks::nothing;

    for (auto step = 0; step <= 40; ++step)
    {
        auto mesh = panel.sheetMesh((float) step / 40.f, true);

        for (const auto& vertex: mesh.vertices)
        {
            auto place = panel.frame().pointToWorld(vertex.position);
            widest = std::max(widest, std::abs(place.x));
            furthest = std::max(furthest, -place.z);

            if (place.z < -2.3f)
                lowestOverLedge = std::min(lowestOverLedge, place.y);
        }
    }

    // The steps beside it start at 1.155, the posts at 1.2, the worn tread at 3.2.
    check(widest < 1.154f);
    check(furthest < 3.205f);
    check(lowestOverLedge > 0.5f);
};

auto tCanalLong = test("Canal/theLongRouteIsAlwaysOpen") = []
{
    for (auto isBuilt: {false, true})
    {
        auto found = CanalChecks::reachableFrom(CanalChecks::network(isBuilt),
                                                "towpath.west");

        for (const auto* id: {"service.ledge",
                              "span.threshold",
                              "spur",
                              "bridge.deck",
                              "mill.yard",
                              "mill.landing",
                              "terrace.walk",
                              "terrace.lip.east",
                              "terrace.lip.west",
                              "far.stair",
                              "far.tread"})
            check(found.contains(id));
    }
};

auto tCanalUnder = test("Canal/theUndersideOpensOnlyWithTheSpan") = []
{
    const auto& untouched = CanalChecks::network(false);
    const auto& built = CanalChecks::network(true);
    auto before = CanalChecks::reachableFrom(untouched, "far.tread");
    auto after = CanalChecks::reachableFrom(built, "far.tread");

    for (const auto& patch: untouched.patches())
    {
        auto isUnder =
            patch.id.starts_with("under.") || patch.id == "span.underside";
        check(before.contains(patch.id) == !isUnder);
    }

    check(after.size() == (std::size_t) built.patches().size());
};

auto tCanalHeadroom = test("Canal/everyWalkableIsSolidWithRoomToStand") = []
{
    for (auto isBuilt: {false, true})
    {
        auto mesh = CanalChecks::wholeMesh(isBuilt);
        const auto& surfaces = CanalChecks::network(isBuilt);

        for (auto patch = 0; patch < surfaces.patches().size(); ++patch)
        {
            auto least = CanalChecks::nothing;
            auto worstStep = 0.f;

            for (const auto& sample: CanalChecks::samplesOf(surfaces, patch))
            {
                auto feet = surfaces.treadPointAt(sample);
                auto clear =
                    CanalChecks::clearanceAt(mesh, feet + Vec3 {0.f, 0.06f, 0.f});
                least = std::min(least, clear.above + 0.06f);
                worstStep = std::max(worstStep, std::abs(clear.below - 0.06f));
            }

            if (least < CanalChecks::headroom || worstStep > 0.03f)
                std::cout << surfaces.patch(patch).id << ": headroom " << least
                          << ", floor off by " << worstStep << "\n";

            check(least >= CanalChecks::headroom);
            check(worstStep <= 0.03f);
        }
    }
};

auto tCanalSolids = test("Canal/solidsAreClosedAndFaceOutward") = []
{
    const auto& layout = canalLayout();

    for (const auto* mesh:
         {&layout.stone, &layout.water, &layout.wheel, &layout.bird})
    {
        auto report = CanalChecks::inspect(*mesh);

        if (report.open + report.insideOut + report.againstNormals > 0)
            std::cout << report.solids << " solids, " << report.open << " open, "
                      << report.insideOut << " inside out, "
                      << report.againstNormals << " against their normals\n";

        check(report.solids > 0);
        check(report.open == 0);
        check(report.insideOut == 0);
        check(report.againstNormals == 0);
    }
};

auto tCanalWalk = test("Canal/theLongLoopIsWalkedBothWays") = []
{
    auto way = CanalChecks::longWay();
    check(CanalChecks::walkThrough(CanalChecks::network(false), way) == "");
    check(CanalChecks::walkThrough(CanalChecks::network(false),
                                   CanalChecks::reversed(way))
          == "");

    // With the span built the long way closes into a loop.
    way.add({0.f, 0.f, 1.f});
    way.add({0.f, 0.f, 7.f});
    way.add({-7.f, 0.f, 9.2f});
    check(CanalChecks::walkThrough(CanalChecks::network(true), way) == "");
    check(CanalChecks::walkThrough(CanalChecks::network(true),
                                   CanalChecks::reversed(way))
          == "");
};

auto tCanalCross = test("Canal/theShortCrossingIsWalkedBothWays") = []
{
    auto way =
        Vector<Vec3> {{0.f, 0.f, 2.4f}, {0.f, 1.36f, -3.4f}, {0.f, 3.06f, -7.f}};
    check(CanalChecks::walkThrough(CanalChecks::network(true), way) == "");
    check(CanalChecks::walkThrough(CanalChecks::network(true),
                                   CanalChecks::reversed(way))
          == "");
    check(CanalChecks::walkThrough(CanalChecks::network(false), way) != "");
};

auto tCanalUnderWalk = test("Canal/theUndersideIsWalkedFromTheSpan") = []
{
    auto way = Vector<Vec3> {{0.f, 0.f, 2.4f},
                             {0.9f, 0.68f, -1.65f},
                             {1.5f, 0.75f, -1.9f},
                             {1.6f, 1.02f, -2.8f},
                             {5.4f, -0.79f, -2.8f},
                             {5.4f, -0.79f, -3.9f},
                             {0.f, -0.79f, -3.9f},
                             {0.f, -0.79f, -3.f},
                             {0.f, -0.79f, -4.f},
                             {0.f, -0.79f, -6.f},
                             {3.f, -0.79f, -8.6f}};
    check(CanalChecks::walkThrough(CanalChecks::network(true), way) == "");
    check(CanalChecks::walkThrough(CanalChecks::network(true),
                                   CanalChecks::reversed(way))
          == "");
};

auto tCanalAnchors = test("Canal/anchorsStandOnTheirOwnWalkables") = []
{
    auto ids = std::set<std::string> {};

    for (const auto& anchor: canalLayout().anchors)
    {
        const auto& surfaces = CanalChecks::network(false);
        auto patch = surfaces.find(anchor.patch);
        check(ids.insert(anchor.id).second);
        check(patch >= 0);

        auto on = surfaces.patch(patch).closestTo(anchor.frame.position);
        auto away = distance(surfaces.patch(patch).axesAt(on).position,
                             anchor.frame.position);
        check(away < 0.002f);
        check(nearlyEqual(anchor.frame, anchor.frame.orthonormalized()));
    }
};

auto tCanalWater = test("Canal/waterIsLevelAndFlowsRoundTheBend") = []
{
    const auto& water = canalLayout().water;
    auto isAlongTowpath = true;
    auto isSouthPastBridge = true;

    for (const auto& vertex: water.vertices)
    {
        if (vertex.normal.y < 0.99f)
            continue;

        auto flow = vertex.markDirection;
        check(std::abs(length(flow) - 1.f) < 1.e-3f);
        check(std::abs(flow.y) < 1.e-3f);

        if (vertex.position.x < 0.f)
            isAlongTowpath = isAlongTowpath && flow.x > 0.99f;
        else if (vertex.position.x > 4.f && vertex.position.z > 5.f)
            isSouthPastBridge = isSouthPastBridge && flow.z > 0.99f;
    }

    check(isAlongTowpath);
    check(isSouthPastBridge);
};

auto tCanalViews = test("Canal/theNamedViewsOpen") = []
{
    std::cout << "Canal triangles: " << canalLayout().stone.triangleCount()
              << " stone, " << canalLayout().water.triangleCount() << " water, "
              << canalLayout().wheel.triangleCount() << " wheel, "
              << canalLayout().bird.triangleCount() << " bird\n";

    for (const auto& view: canalNamedViews())
    {
        auto place = view.open();
        check(place != nullptr);
        auto camera = place->cameraView(1.f);
        check(nearlyEqual(camera.frame, camera.frame.orthonormalized()));

        for (const auto& instance: place->instances(1.f))
            check(!place->meshes().dynamicMeshes[instance.meshIndex].isEmpty());
    }
};
