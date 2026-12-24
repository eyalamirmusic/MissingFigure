#include <BookPassage/BookPassage.h>
#include <BookPassage/BookPassagePlace.h>
#include <Court/CourtGravity.h>
#include <Desk/DeskLayout.h>
#include <Desk/DeskObjects.h>
#include <Play/PlayablePlace.h>
#include <Traversal/Walker.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <tuple>
#include <utility>

using namespace nano;
using namespace MissingFigure;

namespace BookPassageChecks
{
using Corner = std::tuple<float, float, float>;

Corner cornerOf(const Vec3& point)
{
    return {point.x, point.y, point.z};
}

struct Tally
{
    int unmatched = 0;
    int thin = 0;
    int inward = 0;
    double volume = 0.0;
};

Tally tallyOf(const MeshData& mesh, const PassageSolid& solid)
{
    auto edges = std::map<std::pair<Corner, Corner>, int> {};
    auto tally = Tally {};

    for (auto index = solid.firstIndex; index < solid.firstIndex + solid.indexCount;
         index += 3)
    {
        const MeshVertex* corners[3];

        for (auto corner = 0; corner < 3; ++corner)
            corners[corner] = &mesh.vertices[(int) mesh.indices[index + corner]];

        auto normal = cross(corners[1]->position - corners[0]->position,
                            corners[2]->position - corners[0]->position);

        // Twice the area, in square metres.
        if (length(normal) < 1.e-7f)
            ++tally.thin;

        tally.volume += (double) dot(
            corners[0]->position, cross(corners[1]->position, corners[2]->position));

        for (auto corner = 0; corner < 3; ++corner)
        {
            if (dot(normal, corners[corner]->normal) < 0.f)
                ++tally.inward;

            ++edges[{cornerOf(corners[corner]->position),
                     cornerOf(corners[(corner + 1) % 3]->position)}];
        }
    }

    for (const auto& [edge, count]: edges)
    {
        auto opposite = edges.find({edge.second, edge.first});

        if (opposite == edges.end() || opposite->second != count)
            ++tally.unmatched;
    }

    return tally;
}

// The nearest corner of a mesh to a point.
float nearestVertex(const MeshData& mesh, const Vec3& point)
{
    auto least = 1.e6f;

    for (const auto& vertex: mesh.vertices)
        least = std::min(least, length(vertex.position - point));

    return least;
}

struct Journey
{
    bool hasArrived = false;
    float largestStep = 0.f;
    float largestTilt = 0.f;
    float largestChange = 0.f;
    float length = 0.f;
    bool hasTurnedBack = false;
};

constexpr auto speed = 1.35f;

Journey journey(bool isToDesk, int rate, float offMiddle)
{
    const auto& passage = bookPassage();
    const auto& from = *passage.findEnd(isToDesk ? "passage.court" : "passage.desk");
    const auto& to = *passage.findEnd(isToDesk ? "passage.desk" : "passage.court");
    auto fields = passageBodyFields();
    auto walker = Walker {passage.network};
    auto result = Journey {};

    if (!walker.placeNear(from.frame.movedTo(from.frame.pointAlong(
            offMiddle * from.size.x * 0.5f, 0.f, from.size.z * 0.5f))))
        return result;

    auto last = walker.frame();
    auto lastAlong = passageAlong(last.position);
    auto lastChange = fields.changeAt(walker.surfacePoint());

    for (auto step = 0; step < rate * 20; ++step)
    {
        auto wish = passageSection(lastAlong).forward * (isToDesk ? 1.f : -1.f);
        auto travel = walker.advance(wish, speed, 1.f / (float) rate);
        auto now = walker.frame();
        auto along = passageAlong(now.position);
        auto change = fields.changeAt(walker.surfacePoint());

        result.largestStep =
            std::max(result.largestStep, length(now.position - last.position));
        result.largestTilt = std::max(result.largestTilt, length(now.up - last.up));
        result.largestChange =
            std::max(result.largestChange, std::abs(change - lastChange));
        result.length += travel.distance;

        if ((along - lastAlong) * (isToDesk ? 1.f : -1.f) < -1.e-3f)
            result.hasTurnedBack = true;

        last = now;
        lastAlong = along;
        lastChange = change;

        if (to.contains(now.position))
        {
            result.hasArrived = true;
            break;
        }
    }

    return result;
}

void checkJourneys(int rate)
{
    for (auto isToDesk: {true, false})
        for (auto offMiddle: {-0.9f, 0.f, 0.9f})
        {
            auto trip = journey(isToDesk, rate, offMiddle);
            auto stride = speed / (float) rate;

            check(trip.hasArrived);
            check(!trip.hasTurnedBack);
            check(trip.largestStep <= stride + 1.e-4f);
            check(trip.largestTilt < 1.e-5f);
            check(trip.largestChange < stride * 0.3f);
        }
}
} // namespace BookPassageChecks

using namespace BookPassageChecks;

auto tPassageSolids = test("BookPassage/solidsAreClosedWithoutThinTriangles") = []
{
    const auto& passage = bookPassage();
    auto covered = 0;

    for (const auto& solid: passage.solids)
    {
        auto tally = tallyOf(passage.mesh, solid);
        auto isSound = tally.unmatched == 0 && tally.thin == 0 && tally.inward == 0
                       && tally.volume > 0.0;

        if (!isSound)
            std::printf("  %s: unmatched %d, thin %d, inward %d, volume %f\n",
                        solid.name.c_str(),
                        tally.unmatched,
                        tally.thin,
                        tally.inward,
                        tally.volume);

        check(isSound);
        covered += solid.indexCount;
    }

    check(covered == passage.mesh.indices.size());
};

auto tPassageVertices = test("BookPassage/verticesCarryTheirMarks") = []
{
    for (const auto& vertex: bookPassage().mesh.vertices)
    {
        check(std::abs(length(vertex.normal) - 1.f) < 1.e-3f);
        check(std::abs(length(vertex.markDirection) - 1.f) < 1.e-3f);
        check(vertex.tone >= 0.f && vertex.tone <= 1.f);
    }
};

auto tPassageEnds = test("BookPassage/endsMeetTheirLandings") = []
{
    const auto& passage = bookPassage();

    check(passage.ends.size() == 2);

    for (const auto& end: passage.ends)
    {
        auto isDesk = end.name == "passage.desk";
        auto along = isDesk ? passageLength : -passageLandingLength;
        auto section = passageSection(along);
        auto joint = end.joint();

        // Level ground, facing out, across the edge the network leaves open there.
        check(nearlyEqual(end.frame.up, Vec3 {0.f, 1.f, 0.f}, 1.e-5f));
        check(dot(joint.forward, section.forward) * (isDesk ? 1.f : -1.f)
              > 1.f - 1.e-5f);
        check(std::abs(dot(joint.position - section.position, section.forward))
              < 1.e-4f);
        check(end.contains(end.frame.position));

        const auto& patch = passage.network.patch(
            passage.network.find(isDesk ? "passage.way.9" : "passage.landing"));
        const auto& edge = patch.edges[(int) (isDesk ? EndEdge : StartEdge)];
        auto middle = patch.axesAt(edge.pointAt(edge.length * 0.5f)).position;

        check(std::abs(edge.length - end.size.x) < 1.e-3f);
        check(edge.portals.empty());
        check(length(middle - joint.position) < 1.e-3f);
    }
};

auto tPassageCourt = test("BookPassage/beginsAsACourtStair") = []
{
    // The lowest layer of a step has its riser, the highest its tread.
    for (auto piece = 0; piece < upperBoardPiece; ++piece)
    {
        auto step = (float) (piece / layersPerStep);
        auto least = 100.f;
        auto top = 0.f;

        for (const auto& corner: pieceOutline(piece, 0.f))
        {
            least = std::min(least, corner.x);
            top = std::max(top, corner.y);
        }

        check(std::abs(least - step * courtUnit) < 1.e-3f);

        if (piece % layersPerStep == layersPerStep - 1)
            check(std::abs(top - (step + 1.f) * courtUnit) < 1.e-3f);
    }

    check(passageScale(0.f) == 1.f);
};

auto tPassageDesk = test("BookPassage/endsAsTheDrawnBook") = []
{
    auto drawn = MeshData {};
    addBigBook(drawn);

    auto desk = passageDesk();
    auto big = MeshData {};

    for (auto vertex: drawn.vertices)
    {
        vertex.position = desk.pointToWorld(vertex.position * passageDeskScale);
        big.addVertex(vertex);
    }

    // The leaves run on to where the drawn ones begin; the binding meets edge to
    // edge.
    for (auto piece = 1; piece < passagePieceCount; ++piece)
    {
        if (piece == upperBoardPiece)
            continue;

        auto section = passageSection(passageLength + pieceOverrun(piece));
        auto isPages = pieceKind(piece) == PieceKind::Pages;
        auto outline = pieceOutline(piece, passageLength);
        auto worst = 0.f;

        for (auto corner = 0; corner < outline.size(); ++corner)
        {
            // Of a leaf, the four corners that the drawn one has too.
            if (isPages && (corner == 3 || corner > 4))
                continue;

            auto point =
                section.pointAlong(outline[corner].x, outline[corner].y, 0.f);
            worst = std::max(worst, nearestVertex(big, point));
        }

        if (worst > 2.e-3f)
            std::printf("  piece %d is %f away\n", piece, worst);

        check(worst < 2.e-3f);
    }

    check(passageBodyFields().change != nullptr);
    check(passageScale(passageLength) == passageDeskScale);
};

auto tPassageAt30 = test("BookPassage/walksBothWaysAt30") = []
{ checkJourneys(30); };

auto tPassageAt144 = test("BookPassage/walksBothWaysAt144") = []
{ checkJourneys(144); };

auto tPassageSlowFast = test("BookPassage/isAsLongAtAnyRate") = []
{
    for (auto isToDesk: {true, false})
    {
        auto slow = journey(isToDesk, 30, 0.f);
        auto fast = journey(isToDesk, 144, 0.f);
        check(std::abs(slow.length - fast.length) < speed / 30.f + 1.e-2f);
    }
};

auto tPassageAlong = test("BookPassage/alongFindsItsWayBack") = []
{
    for (auto along = -2.f; along <= passageLength + 4.f; along += 0.37f)
        for (auto out: {0.3f, 1.f, 3.f})
            check(std::abs(passageAlong(passageGroundPoint(along, out)) - along)
                  < 2.e-3f);
};

auto tPassageChange = test("BookPassage/changeRisesOnlyNearTheDesk") = []
{
    check(passageChange(0.f) == 0.f);
    check(passageChange(passageChangeStart) == 0.f);
    check(passageChange(passageLength) > 0.f);
    check(passageChange(passageLength) < 0.3f);
    check(passageChange(passageChangeEnd) > 1.f - 1.e-5f);
};

auto tPassageClear = test("BookPassage/theWayIsClearOfTheFlight") = []
{
    const auto& passage = bookPassage();

    for (const auto& patch: passage.network.patches())
        for (const auto& edge: patch.edges)
            for (auto share: {0.f, 0.5f})
            {
                auto feet = patch.axesAt(edge.pointAt(edge.length * share)).position;
                auto along = passageAlong(feet);
                auto section = passageSection(along);
                auto into = section.pointToLocal(feet).x;
                auto front = 100.f;

                for (auto piece = 0; piece < passagePieceCount; ++piece)
                    for (const auto& corner: pieceOutline(piece, along))
                        front = std::min(front, corner.x);

                check(into < front - 0.2f);

                // The camera's eye level, over the same feet, is in the open.
                for (const auto& obstacle: passage.cameraObstacles)
                    check(obstacle.distanceTo(feet + Vec3 {0.f, 1.5f, 0.f}) > 0.f);
            }
};

auto tPassageView = test("BookPassage/viewsOpenAndWalkThrough") = []
{
    for (const auto& view: bookpassageNamedViews())
        check(!view.open()->meshes().staticMesh.isEmpty());

    const auto& views = bookpassageNamedViews();
    auto place = views[1].open();

    for (auto step = 0; step < 120 * 25; ++step)
        place->step({}, 1.f / 120.f);

    const auto& walked = static_cast<const PlayablePlace&>(*place);
    check(walked.walker().patchId() == "passage.way.9");
};
