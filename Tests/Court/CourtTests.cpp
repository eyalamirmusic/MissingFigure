#include <Court/CourtPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <map>
#include <set>
#include <string>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace CourtChecks
{
constexpr auto personHeight = 1.7f;

struct Ray
{
    Vec3 from;
    Vec3 direction;
};

// Metres to the nearest surface, front or back, or infinity.
float distanceToMesh(const Ray& ray)
{
    const auto& mesh = courtLayout().mesh;
    auto nearest = std::numeric_limits<float>::infinity();

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        const auto& a = mesh.vertices[(int) mesh.indices[index]].position;
        auto ab = mesh.vertices[(int) mesh.indices[index + 1]].position - a;
        auto ac = mesh.vertices[(int) mesh.indices[index + 2]].position - a;

        auto p = cross(ray.direction, ac);
        auto determinant = dot(ab, p);

        if (std::abs(determinant) < 1.e-9f)
            continue;

        auto offset = ray.from - a;
        auto u = dot(offset, p) / determinant;
        auto q = cross(offset, ab);
        auto v = dot(ray.direction, q) / determinant;
        auto along = dot(ac, q) / determinant;

        if (u >= 0.f && v >= 0.f && u + v <= 1.f && along > 0.f)
            nearest = std::min(nearest, along);
    }

    return nearest;
}

Vec2 project(const Vec3& unitPoint)
{
    auto matrix = courtReferenceView().viewProjectionMatrix(courtReferenceAspect);
    auto position = unitPoint * courtUnit;
    auto clip = matrix * Vec4 {position.x, position.y, position.z, 1.f};
    return {0.5f + 0.5f * clip.x / clip.w, 0.5f - 0.5f * clip.y / clip.w};
}

// In picture heights, as the study states its errors.
float pictureDistance(const Vec2& a, const Vec2& b)
{
    return length(Vec2 {(a.x - b.x) * courtReferenceAspect, a.y - b.y});
}

bool isBuilt(const Vec3& unitPoint)
{
    for (const auto& vertex: courtLayout().mesh.vertices)
        if (distance(vertex.position, unitPoint * courtUnit) < 0.02f * courtUnit)
            return true;

    return false;
}

bool isInSight(const Vec3& unitPoint, float allowedUnits = 0.12f)
{
    auto eye = courtReferenceView().frame.position;
    auto toPoint = unitPoint * courtUnit - eye;
    auto far = length(toPoint);
    return distanceToMesh({eye, toPoint / far}) > far - allowedUnits * courtUnit;
}

struct Landmark
{
    std::string name;
    Vec3 point;
    Vec2 measured;
    float allowed;
};

// Corners of the building the study measured. The allowance is the study's largest
// error for that set, with 0.004 to spare.
Vector<Landmark> landmarks()
{
    auto result = Vector<Landmark> {
        // Built a quarter unit low, for thickness.
        {"left underside 0", {-10.f, 12.75f, 0.f}, {0.205f, 0.558f}, 0.0161f},
        {"left underside 10", {0.f, 2.75f, 0.f}, {0.370f, 0.856f}, 0.0161f},
        {"left top 0", {-10.f, 14.f, 0.f}, {0.210f, 0.535f}, 0.0084f},
        {"left top 7", {-3.f, 7.f, 0.f}, {0.326f, 0.747f}, 0.0084f},
        {"middle flight 0", {0.f, 6.f, 0.f}, {0.378f, 0.779f}, 0.0137f},
        {"right underside 6", {5.f, 13.f, 8.75f}, {0.604f, 0.600f}, 0.0101f},
        {"right underside 12", {5.f, 19.f, 14.75f}, {0.700f, 0.430f}, 0.0101f},
        {"right top 0", {5.f, 9.f, 2.75f}, {0.506f, 0.733f}, 0.0093f},

        // The study has this edge a step further on than the figures' feet allow.
        {"right top 12", {5.f, 21.f, 13.75f}, {0.692f, 0.391f}, 0.02f},
        {"top flight zigzag", {-1.25f, 29.5f, 4.f}, {0.443f, 0.287f}, 0.0060f},
        {"top flight peak", {-0.25f, 37.25f, 6.f}, {0.486f, 0.167f}, 0.0062f},
        {"tower corner", {5.f, 21.f, 24.f}, {0.886f, 0.284f}, 0.0079f},
        {"balcony floor", {3.f, 21.f, 25.5f}, {0.898f, 0.243f}, 0.0100f},
        {"balcony floor end", {3.f, 21.f, 29.25f}, {0.992f, 0.187f}, 0.0100f},
        {"box", {-6.5f, 27.f, -0.75f}, {0.297f, 0.325f}, 0.0076f},
        {"box corner", {-3.25f, 27.f, -0.75f}, {0.350f, 0.355f}, 0.0076f},
        {"tree arch foot", {5.f, 13.f, 0.f}, {0.473f, 0.660f}, 0.0112f},
        {"garden top", {15.5f, 17.1f, 18.6f}, {0.910f, 0.523f}, 0.0112f},
        {"garden foot", {15.5f, 3.25f, 18.4f}, {0.965f, 0.842f}, 0.0112f},
        {"attendant's door", {10.f, 5.85f, 10.f}, {0.708f, 0.790f}, 0.0112f},
        {"attendant's sill", {10.f, 3.f, 10.f}, {0.710f, 0.860f}, 0.0112f},
        {"window corner", {5.f, 27.75f, 0.5f}, {0.483f, 0.400f}, 0.0112f},
        {"mill door", {-0.5f, 2.25f, -6.75f}, {0.278f, 0.900f}, 0.0112f},
        {"lower arch sill", {-11.75f, 25.1f, -6.75f}, {0.138f, 0.365f}, 0.0112f},
        {"upper arch sill", {-10.7f, 35.75f, 5.2f}, {0.315f, 0.080f}, 0.0112f},
        {"ceiling edge", {0.75f, 35.75f, 11.87f}, {0.575f, 0.133f}, 0.0112f},
    };

    auto nearSteps = Vector<Vec2> {
        {0.624f, 0.902f}, {0.604f, 0.930f}, {0.585f, 0.957f}, {0.565f, 0.984f}};

    for (auto step = 0; step < nearSteps.size(); ++step)
    {
        auto level = -(float) step;
        result.add({"near step " + std::to_string(step),
                    {level, level, 13.5f},
                    nearSteps[step],
                    0.0173f});
    }

    return result;
}

using Corner = std::tuple<float, float, float>;

Corner cornerOf(const Vec3& position)
{
    return {position.x, position.y, position.z};
}

struct Edge
{
    Vec3 from;
    Vec3 to;
};

// What can meet another surface, with the up at that edge.
struct Walkable
{
    std::string id;
    CourtGravity gravity;
    Vector<Edge> edges;
};

Vector<Walkable> walkables()
{
    const auto& layout = courtLayout();
    auto result = Vector<Walkable> {};

    for (const auto& floor: layout.floors)
    {
        auto item = Walkable {floor.id, floor.gravity, {}};

        for (auto index = 0; index < floor.corners.size(); ++index)
            item.edges.add({floor.corners[index],
                            floor.corners[(index + 1) % floor.corners.size()]});

        result.add(item);
    }

    for (const auto& flight: layout.flights)
    {
        auto half = flight.width * 0.5f;
        auto far = flight.run * (float) flight.stepCount;
        auto high = flight.rise * (float) flight.stepCount;

        result.add({flight.id,
                    flight.gravity,
                    {{flight.foot.pointAlong(-half, 0.f, 0.f),
                      flight.foot.pointAlong(half, 0.f, 0.f)},
                     {flight.foot.pointAlong(-half, high, far),
                      flight.foot.pointAlong(half, high, far)}}});
    }

    return result;
}

// Metres the two edges run together; none unless they lie on one line.
float sharedLength(const Edge& a, const Edge& b)
{
    auto whole = length(a.to - a.from);
    auto along = (a.to - a.from) / whole;

    auto offLine = [&](const Vec3& point)
    {
        auto offset = point - a.from;
        return length(offset - along * dot(offset, along));
    };

    if (offLine(b.from) > 0.005f || offLine(b.to) > 0.005f)
        return 0.f;

    auto from = dot(b.from - a.from, along);
    auto to = dot(b.to - a.from, along);

    return std::min(whole, std::max(from, to)) - std::max(0.f, std::min(from, to));
}

bool meet(const Walkable& a, const Walkable& b)
{
    if (a.gravity != b.gravity)
        return false;

    for (const auto& first: a.edges)
        for (const auto& second: b.edges)
            if (sharedLength(first, second) > 0.4f)
                return true;

    return false;
}

std::set<std::string> reachableFrom(const std::string& start)
{
    auto items = walkables();
    auto reached = std::set<std::string> {start};
    auto grew = true;

    while (grew)
    {
        grew = false;

        for (const auto& from: items)
            for (const auto& to: items)
                if (reached.contains(from.id) && !reached.contains(to.id)
                    && meet(from, to))
                {
                    reached.insert(to.id);
                    grew = true;
                }
    }

    return reached;
}

// Points spread over every surface, just inside its edges.
struct Sample
{
    std::string id;
    Vec3 point;
    Vec3 up;
};

Vector<Sample> samples()
{
    const auto& layout = courtLayout();
    auto result = Vector<Sample> {};
    auto spots = {0.02f, 0.27f, 0.5f, 0.73f, 0.98f};

    for (const auto& floor: layout.floors)
        for (auto across: spots)
            for (auto along: spots)
                result.add({floor.id,
                            lerp(lerp(floor.corners[0], floor.corners[1], across),
                                 lerp(floor.corners[3], floor.corners[2], across),
                                 along),
                            courtUp(floor.gravity)});

    for (const auto& flight: layout.flights)
        for (auto step = 0; step < flight.stepCount; ++step)
            for (auto across: spots)
                for (auto along: {0.1f, 0.9f})
                    result.add({flight.id + " step " + std::to_string(step),
                                flight.pointOn(step,
                                               flight.width * (across - 0.5f),
                                               flight.run * along),
                                courtUp(flight.gravity)});

    for (const auto* cove: {&layout.cove, &layout.recessCove, &layout.gardenCove})
        for (auto amount: spots)
            for (auto across: spots)
            {
                auto frame = cove->frameAt(amount, cove->width * (across - 0.5f));
                result.add({cove->id, frame.position, frame.up});
            }

    return result;
}

bool isOnFloor(const CourtFloor& floor, const Vec3& point)
{
    auto up = courtUp(floor.gravity);

    if (std::abs(dot(point - floor.corners[0], up)) > 0.005f)
        return false;

    for (auto index = 0; index < floor.corners.size(); ++index)
    {
        const auto& from = floor.corners[index];
        const auto& to = floor.corners[(index + 1) % floor.corners.size()];

        if (dot(cross(to - from, point - from), up) < -0.001f)
            return false;
    }

    return true;
}

bool isOnFlight(const CourtFlight& flight, const Vec3& point)
{
    auto local = flight.foot.pointToLocal(point);

    if (std::abs(local.x) > flight.width * 0.5f)
        return false;

    for (auto step = 0; step < flight.stepCount; ++step)
    {
        auto along = -local.z - flight.run * (float) step;
        auto above = local.y - flight.rise * (float) (step + 1);

        if (along > -0.001f && along < flight.run + 0.001f
            && std::abs(above) < 0.005f)
            return true;
    }

    return false;
}
} // namespace CourtChecks

using namespace CourtChecks;

auto tCourtLandmarks = test("Court/landmarksAreBuiltWhereThePrintHasThem") = []
{
    for (const auto& landmark: landmarks())
    {
        auto error = pictureDistance(project(landmark.point), landmark.measured);
        auto built = isBuilt(landmark.point);

        if (error > landmark.allowed || !built)
            std::printf("  %s: error %.4f, built %d\n",
                        landmark.name.c_str(),
                        error,
                        (int) built);

        check(error <= landmark.allowed);
        check(built);
    }
};

auto tCourtSight = test("Court/landmarksAreInSight") = []
{
    for (const auto& landmark: landmarks())
    {
        auto seen = isInSight(landmark.point);

        if (!seen)
            std::printf("  %s is hidden\n", landmark.name.c_str());

        check(seen);
    }
};

auto tCourtWide = test("Court/widerPicturesKeepTopAndBottom") = []
{
    auto reference = courtReferenceView();

    check(courtReferenceView(16.f / 9.f).verticalFov == reference.verticalFov);
    check(courtReferenceView(0.6f).verticalFov > reference.verticalFov);
    check(std::abs(dot(reference.frame.up, reference.frame.forward)) < 1.e-5f);

    // Topmost rail post and the player's lower foot.
    auto post = project({3.3f, 36.1f, 23.f});
    auto foot =
        project(courtLayout().findAnchor("figure.A1")->frame.position / courtUnit);
    check(post.y > 0.f && post.y < 0.1f);
    check(foot.y > 0.9f && foot.y < 1.f);
};

auto tCourtSolids = test("Court/solidsAreClosedAndFaceOutward") = []
{
    const auto& layout = courtLayout();
    auto covered = 0;

    for (const auto& solid: layout.solids)
    {
        auto edges = std::map<std::pair<Corner, Corner>, int> {};
        auto volume = 0.0;
        auto faces = true;

        for (auto index = solid.firstIndex;
             index < solid.firstIndex + solid.indexCount;
             index += 3)
        {
            const MeshVertex* corners[3];

            for (auto corner = 0; corner < 3; ++corner)
                corners[corner] =
                    &layout.mesh.vertices[(int) layout.mesh.indices[index + corner]];

            auto normal =
                cross(corners[1]->position - corners[0]->position,
                      corners[2]->position - corners[0]->position);
            volume += dot(corners[0]->position,
                          cross(corners[1]->position, corners[2]->position));

            for (auto corner = 0; corner < 3; ++corner)
            {
                faces =
                    faces && dot(normal, corners[corner]->normal) >= -1.e-7f;
                ++edges[{cornerOf(corners[corner]->position),
                         cornerOf(corners[(corner + 1) % 3]->position)}];
            }
        }

        auto closed = true;

        for (const auto& [edge, count]: edges)
        {
            auto opposite = edges.find({edge.second, edge.first});
            closed = closed && opposite != edges.end() && opposite->second == count;
        }

        if (!closed || !faces || volume <= 0.0)
            std::printf("  %s: closed %d, faces %d, volume %f\n",
                        solid.element.c_str(),
                        (int) closed,
                        (int) faces,
                        volume);

        check(closed);
        check(faces);
        check(volume > 0.0);
        covered += solid.indexCount;
    }

    check(covered == layout.mesh.indices.size());
};

auto tCourtVertices = test("Court/verticesCarryTheirMarks") = []
{
    for (const auto& vertex: courtLayout().mesh.vertices)
    {
        check(std::abs(length(vertex.markDirection) - 1.f) < 1.e-3f);
        check(vertex.tone >= 0.f && vertex.tone <= 1.f);
        check(vertex.mediumId == (std::uint32_t) Medium::PlainStone);
        check(vertex.objectId != 0);
    }
};

auto tCourtHeadroom = test("Court/everySurfaceIsSolidWithRoomToStand") = []
{
    constexpr auto lift = 0.02f;

    for (const auto& sample: samples())
    {
        auto from = sample.point + sample.up * lift;
        auto floor = distanceToMesh({from, -sample.up});
        auto room = distanceToMesh({from, sample.up});

        auto isSolid = floor < 2.f * lift;
        auto hasRoom = room > personHeight - lift;

        if (!isSolid || !hasRoom)
        {
            auto point = sample.point / courtUnit;
            std::printf("  %s (%.2f %.2f %.2f): floor %.3f, room %.2f\n",
                        sample.id.c_str(),
                        point.x,
                        point.y,
                        point.z,
                        floor,
                        room);
        }

        check(isSolid);
        check(hasRoom);
    }
};

auto tCourtVault = test("Court/theTreeVaultIsRoundAndOpensOnTheGarden") = []
{
    constexpr auto radius = 5.8f;

    auto reach = [](float x, float z, const Vec3& direction)
    {
        return distanceToMesh({Vec3 {x, 12.08f, z} * courtUnit, direction})
               / courtUnit;
    };

    auto isRound = [&](float z, int lastDegrees)
    {
        for (auto degrees = 20; degrees <= lastDegrees; degrees += 10)
        {
            auto angle = radians((float) degrees);
            auto found = reach(-0.8f, z, {std::cos(angle), std::sin(angle), 0.f});
            check(std::abs(found - radius) < 0.05f);
        }
    };

    // Only behind the flight can the left haunch come down.
    isRound(-5.5f, 160);
    isRound(-2.35f, 90);

    // Out to the garden through the middle, and shut in beside it.
    check(reach(1.3f, -5.5f, {0.f, 0.f, -1.f}) > 3.f);
    check(reach(-4.5f, -5.5f, {0.f, 0.f, -1.f}) < 1.5f);
};

auto tCourtAnchors =test("Court/anchorsStandOnTheirOwnSurfaces") = []
{
    const auto& layout = courtLayout();
    auto figures = 0;

    for (const auto& anchor: layout.anchors)
    {
        const auto* floor = layout.findFloor(anchor.surface);
        const auto* flight = layout.findFlight(anchor.surface);
        auto point = anchor.frame.position;

        auto stands = floor != nullptr
                          ? floor->gravity == anchor.gravity
                                && isOnFloor(*floor, point)
                          : flight != nullptr && flight->gravity == anchor.gravity
                                && isOnFlight(*flight, point);

        if (!stands)
            std::printf("  %s is not on %s\n",
                        anchor.id.c_str(),
                        anchor.surface.c_str());

        check(stands);
        check(length(anchor.frame.up - courtUp(anchor.gravity)) < 1.e-5f);

        if (anchor.id.starts_with("figure."))
            ++figures;
    }

    check(figures == 16);
};

auto tCourtIds = test("Court/surfaceIdsAreUnique") = []
{
    auto ids = std::set<std::string> {courtLayout().cove.id,
                                      courtLayout().recessCove.id,
                                      courtLayout().gardenCove.id};
    check(ids.size() == 3);

    for (const auto& item: walkables())
        check(ids.insert(item.id).second);
};

auto tCourtRoutes = test("Court/thePlayerCanReachEveryWayOut") = []
{
    const auto& layout = courtLayout();
    auto reached = reachableFrom(layout.findAnchor("figure.A1")->surface);

    for (auto id:
         {"garden.opening", "mill.opening", "reader.balustrade", "cove.foot"})
    {
        auto isReached = reached.contains(layout.findAnchor(id)->surface);

        if (!isReached)
            std::printf("  %s cannot be reached\n", id);

        check(isReached);
    }

    // Each of the player's own surfaces belongs to the one walk.
    for (const auto& item: walkables())
        if (item.gravity == CourtGravity::A)
        {
            if (!reached.contains(item.id))
                std::printf("  %s is cut off\n", item.id.c_str());

            check(reached.contains(item.id));
        }
};

void checkJoinsFloorToWall(const CourtCove& cove)
{
    auto start = cove.frameAt(0.f, 0.f);
    auto end = cove.frameAt(1.f, 0.f);

    check(nearlyEqual(start, cove.start, 1.e-4f));
    check(length(end.up - courtUp(cove.to)) < 1.e-4f);

    auto lower = Edge {cove.frameAt(0.f, -cove.width * 0.5f).position,
                       cove.frameAt(0.f, cove.width * 0.5f).position};
    auto upper = Edge {cove.frameAt(1.f, -cove.width * 0.5f).position,
                       cove.frameAt(1.f, cove.width * 0.5f).position};
    auto meetsLower = false;
    auto meetsUpper = false;

    for (const auto& item: walkables())
        for (const auto& edge: item.edges)
        {
            meetsLower = meetsLower
                         || (item.gravity == cove.from
                             && sharedLength(edge, lower) > cove.width * 0.98f);
            meetsUpper = meetsUpper
                         || (item.gravity == cove.to
                             && sharedLength(edge, upper) > cove.width * 0.98f);
        }

    check(meetsLower);
    check(meetsUpper);
}

auto tCourtCove = test("Court/theCoveCarriesTheFloorIntoTheWall") = []
{
    const auto& cove = courtLayout().cove;
    check(cove.to == CourtGravity::B);
    check(cove.width > 2.f);
    checkJoinsFloorToWall(cove);
};

auto tCourtRecessCove = test("Court/theRecessCoveLeadsToTheThirdGravity") = []
{
    const auto& cove = courtLayout().recessCove;
    check(cove.to == CourtGravity::C);
    check(cove.width > 1.2f);
    checkJoinsFloorToWall(cove);
};

auto tCourtGardenCove = test("Court/theGardenCoveLeadsToTheDinersAndTheTerrace") = []
{
    const auto& cove = courtLayout().gardenCove;
    check(cove.to == CourtGravity::C);
    check(cove.width > 1.2f);
    checkJoinsFloorToWall(cove);

    check(reachableFrom("near.stair").contains("garden.walk"));

    auto reached = reachableFrom("garden.foot");

    for (auto id: {"garden.ground", "terrace"})
        check(reached.contains(id));
};

auto tCourtPlace = test("Court/thePlaceOpensOnTheReferenceView") = []
{
    auto place = makeCourtPlace();
    check(!place->meshes().staticMesh.isEmpty());
    check(nearlyEqual(place->cameraView(1.f).frame, courtReferenceView().frame));
};
