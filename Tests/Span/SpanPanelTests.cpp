#include <Span/SpanMechanism.h>

#include <Span/SheetTriangulation.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>

using namespace nano;
using namespace MissingFigure;

namespace SpanChecks
{
constexpr auto foldSteps = 50;

Frame bankFrame()
{
    return Frame::fromUpAndForward(
        {4.f, 1.2f, -7.f}, {0.f, 1.f, 0.f}, {0.5f, 0.f, -0.8f});
}

LandingEdge edgeAt(float forward, float height, float width = 2.3f)
{
    auto bank = bankFrame();
    return {bank.pointAlong(-width * 0.5f, height, forward),
            bank.pointAlong(width * 0.5f, height, forward)};
}

SpanPlan planTo(float reach, float climb)
{
    auto plan = SpanPlan::between(edgeAt(0.f, 0.f), edgeAt(reach, climb));
    return plan.value_or(SpanPlan {});
}

const SpanPanel& climbing()
{
    static const auto panel = SpanPanel {planTo(2.7f, 1.2f)};
    return panel;
}

const SpanPanel& descending()
{
    static const auto panel = SpanPanel {planTo(2.7f, -1.2f)};
    return panel;
}

Vector<const SpanPanel*> panels()
{
    return {&climbing(), &descending()};
}

bool areClose(float a, float b, float allowed = 1.e-3f)
{
    return std::abs(a - b) <= allowed;
}

float foldAt(int step)
{
    return (float) step / (float) foldSteps;
}

std::tuple<int, int, int> gridPoint(const Vec3& position)
{
    auto round = [](float value) { return (int) std::lround(value * 20000.f); };
    return {round(position.x), round(position.y), round(position.z)};
}

int openEdgeCount(const MeshData& mesh)
{
    using Corner = std::tuple<int, int, int>;
    auto balance = std::map<std::pair<Corner, Corner>, int> {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        for (auto side = 0; side < 3; ++side)
        {
            auto a = gridPoint(mesh.vertices[mesh.indices[index + side]].position);
            auto b = gridPoint(
                mesh.vertices[mesh.indices[index + (side + 1) % 3]].position);

            if (a < b)
                ++balance[{a, b}];
            else if (b < a)
                --balance[{b, a}];
        }
    }

    return (int) std::count_if(balance.begin(),
                               balance.end(),
                               [](const auto& edge) { return edge.second != 0; });
}

// How much of two silhouettes agrees, 0 to 1, laid over each other at their middles.
float overlap(const Vector<Vec2>& first, const Vector<Vec2>& second)
{
    auto both = 0;
    auto either = 0;

    for (auto x = -0.5f; x < 0.5f; x += 0.01f)
    {
        for (auto y = -0.5f; y < 0.5f; y += 0.01f)
        {
            auto inFirst = isInside(first, {x, y});
            auto inSecond = isInside(second, {x, y});
            both += inFirst && inSecond ? 1 : 0;
            either += inFirst || inSecond ? 1 : 0;
        }
    }

    return (float) both / (float) std::max(either, 1);
}

Vector<Vec2> turned(const Vector<Vec2>& outline, float angle, bool isMirrored)
{
    auto result = Vector<Vec2> {};
    auto cosine = std::cos(angle);
    auto sine = std::sin(angle);

    for (const auto& point: outline)
    {
        auto x = isMirrored ? -point.x : point.x;
        result.add({x * cosine - point.y * sine, x * sine + point.y * cosine});
    }

    return result;
}

float crossing(const Vec2& a, const Vec2& b, const Vec2& c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool doCross(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d)
{
    constexpr auto nothing = 1.e-9f;
    return crossing(a, b, c) * crossing(a, b, d) < -nothing * nothing
           && crossing(c, d, a) * crossing(c, d, b) < -nothing * nothing;
}

// The sheet cut across at one u, once around: up the back and down the front.
Vector<Vec2> crossSection(const SpanPanel& panel, float u, float fold)
{
    auto result = Vector<Vec2> {};
    auto length = panel.surface().pathLength();
    constexpr auto pieces = 420;

    for (auto piece = 0; piece <= pieces; ++piece)
    {
        auto path = length * (float) piece / (float) pieces;
        auto local = panel.frame().pointToLocal(
            panel.surface().frameAlong(u, path, fold).position);
        result.add({-local.z, local.y});
    }

    return result;
}

bool meetsItself(const Vector<Vec2>& line)
{
    for (auto first = 1; first < line.size(); ++first)
    {
        for (auto second = first + 2; second < line.size(); ++second)
        {
            const auto& a = line[first - 1];
            const auto& b = line[first];
            const auto& c = line[second - 1];
            const auto& d = line[second];

            if (std::max(a.x, b.x) < std::min(c.x, d.x)
                || std::max(c.x, d.x) < std::min(a.x, b.x))
                continue;

            if (doCross(a, b, c, d))
                return true;
        }
    }

    return false;
}

SpanMechanism pressed(const SpanPanel& panel)
{
    auto mechanism = SpanMechanism {};
    auto opening = panel.opening();
    mechanism.beginPress(
        panel.registration(SheetFace::Back, opening.position, opening.heading));
    return mechanism;
}

void runFor(SpanMechanism& mechanism, float seconds)
{
    for (auto time = 0.f; time < seconds; time += 1.f / 60.f)
        mechanism.update(1.f / 60.f);
}
} // namespace SpanChecks

auto tSpanPlan = test("Span/risesAreEvenAndWithinReach") = []
{
    for (auto climb: {0.4f, 0.75f, 1.2f, 1.6f, -0.9f, -1.5f})
    {
        auto treadCount = std::round(std::abs(climb) / 0.17f) + 1.f;
        auto plan =
            SpanPlan::between(SpanChecks::edgeAt(0.f, 0.f),
                              SpanChecks::edgeAt(0.27f + 0.31f * treadCount, climb));

        check(plan.has_value());

        if (!plan)
            continue;

        check(std::abs(plan->rise) >= SpanPlan::smallestRise);
        check(std::abs(plan->rise) <= SpanPlan::largestRise);
        check(SpanChecks::areClose(plan->rise * (float) (plan->treadCount - 1),
                                   climb));
    }

    check(!SpanPlan::between(SpanChecks::edgeAt(0.f, 0.f),
                             SpanChecks::edgeAt(3.f, 0.05f)));
};

auto tSpanFront = test("Span/frontNeverFitsAtAnyRotation") = []
{
    const auto& panel = SpanChecks::climbing();
    auto lizard = panel.pattern().lizardOutline();
    auto position = panel.opening().position;

    for (auto degrees = 0; degrees < 360; degrees += 5)
    {
        auto angle = radians((float) degrees);
        auto result = panel.registration(SheetFace::Front, position, angle);

        check(!result.fits);
        check(!result.handednessMatches);
        check(result.closeness <= SpanRegistration::closestMirrored);

        // The silhouettes themselves disagree, whatever the test above says.
        check(SpanChecks::overlap(lizard, SpanChecks::turned(lizard, angle, true))
              < 0.75f);
    }

    check(SpanChecks::overlap(lizard, SpanChecks::turned(lizard, 0.f, false))
          > 0.99f);
};

auto tSpanBack = test("Span/backFitsWithinTolerance") = []
{
    const auto& panel = SpanChecks::climbing();
    auto [position, heading] = panel.opening();
    auto tryAt = [&](const Vec2& offset, float turn)
    {
        return panel.registration(
            SheetFace::Back, position + offset, heading + turn);
    };

    check(tryAt({}, 0.f).fits);
    check(SpanChecks::areClose(tryAt({}, 0.f).closeness, 1.f));
    check(tryAt({0.04f, -0.03f}, radians(18.f)).fits);
    check(tryAt({}, twoPi).fits);
    check(!tryAt({0.1f, 0.f}, 0.f).fits);
    check(!tryAt({}, radians(40.f)).fits);
    check(!tryAt({}, pi).fits);
    check(tryAt({0.05f, 0.f}, 0.f).closeness > tryAt({0.1f, 0.f}, 0.f).closeness);
};

auto tSpanOpening = test("Span/lizardOutlineLandsOnTheOpeningOfTheBackOnly") = []
{
    const auto& panel = SpanChecks::climbing();
    auto opening = panel.opening();
    auto hole = panel.pattern().outline(panel.pattern().missingTile());
    auto lizard = panel.pattern().lizardOutline();

    auto worst = [&](SheetFace face)
    {
        auto contact =
            panel.frameAt(face, opening.position.x, opening.position.y, 0.f);
        contact = contact.turnedAbout(contact.up, opening.heading);
        auto result = 0.f;

        for (auto index = 0; index < lizard.size(); ++index)
        {
            auto foot = contact.pointAlong(lizard[index].x, 0.f, lizard[index].y);
            auto edge =
                panel.frameAt(face, hole[index].x, hole[index].y, 0.f).position;
            result = std::max(result, distance(foot, edge));
        }

        return result;
    };

    check(worst(SheetFace::Back) < 1.e-3f);
    check(worst(SheetFace::Front) > 0.1f);
};

auto tSpanRoll = test("Span/crossingTheRolledEdgeKeepsHandednessAndHeading") = []
{
    for (const auto* panel: SpanChecks::panels())
    {
        const auto& surface = panel->surface();
        auto across = panel->frame().right();
        auto start = panel->plan().sheetLength() - 0.1f;
        auto end = surface.pathLength() - start;

        for (auto fold: {0.f, 0.3f, 1.f})
        {
            for (auto path = start; path < end; path += 0.002f)
            {
                auto here = surface.frameAlong(0.7f, path, fold);
                auto next = surface.frameAlong(0.7f, path + 0.0005f, fold);

                check(nearlyEqual(here.right(), across, 1.e-3f));

                // Walking on is walking forward: the heading never turns.
                auto step = normalize(next.position - here.position);
                check(dot(step, here.forward) > 0.97f);
            }

            auto before = surface.frameAlong(0.7f, start, fold);
            auto after = surface.frameAlong(0.7f, end, fold);
            check(dot(before.up, after.up) < -0.99f);
        }
    }
};

auto tSpanFrames = test("Span/framesAreContinuousOverTheSheetAndTheFold") = []
{
    for (const auto* panel: SpanChecks::panels())
    {
        const auto& surface = panel->surface();
        auto length = surface.pathLength();

        for (auto fold: {0.f, 0.35f, 0.6f, 0.8f, 1.f})
        {
            for (auto u: {0.1f, 0.62f, 1.15f})
            {
                auto previous = surface.frameAlong(u, 0.f, fold);

                for (auto path = 0.001f; path < length; path += 0.001f)
                {
                    auto next = surface.frameAlong(u, path, fold);
                    check(distance(previous.position, next.position) < 0.012f);
                    check(distance(previous.up, next.up) < 0.09f);
                    previous = next;
                }
            }
        }

        for (auto path = 0.05f; path < length; path += 0.31f)
        {
            auto previous = surface.frameAlong(0.62f, path, 0.f);

            for (auto step = 1; step <= 1000; ++step)
            {
                auto next = surface.frameAlong(0.62f, path, (float) step / 1000.f);
                check(distance(previous.position, next.position) < 0.03f);
                check(distance(previous.up, next.up) < 0.03f);
                previous = next;
            }
        }
    }
};

auto tSpanTreads = test("Span/treadsAreLevelAndMeetBothLandings") = []
{
    for (const auto* panel: SpanChecks::panels())
    {
        const auto& plan = panel->plan();
        auto treads = panel->treads();
        auto frame = panel->frame();

        check(treads.size() == plan.treadCount);

        for (auto index = 0; index < treads.size(); ++index)
        {
            const auto& tread = treads[index];
            auto middle = frame.pointToLocal(tread.frame.position);
            check(nearlyEqual(tread.frame.up, Vec3 {0.f, 1.f, 0.f}, 1.e-4f));
            check(SpanChecks::areClose(middle.y, plan.rise * (float) index));
            check(tread.id == "span.tread." + std::to_string(index));

            if (index > 0)
            {
                auto before = frame.pointToLocal(treads[index - 1].frame.position);
                check(SpanChecks::areClose(before.z - middle.z,
                                           (tread.depth + treads[index - 1].depth)
                                               * 0.5f));
            }
        }

        auto first = treads.front();
        auto last = treads.back();
        auto nearEdge = frame.pointToLocal(
            first.frame.pointAlong(0.f, 0.f, -first.depth * 0.5f));
        auto farEdge =
            frame.pointToLocal(last.frame.pointAlong(0.f, 0.f, last.depth * 0.5f));

        check(nearlyEqual(nearEdge, Vec3 {}, 1.e-3f));
        check(nearlyEqual(farEdge, Vec3 {0.f, plan.climb, -plan.reach}, 1.e-3f));
    }
};

auto tSpanClear = test("Span/neverReachesIntoTheFarBank") = []
{
    for (const auto* panel: SpanChecks::panels())
        check(panel->surface().overreach() < 2.e-3f);
};

auto tSpanItself = test("Span/neverMeetsItselfWhileFolding") = []
{
    for (const auto* panel: SpanChecks::panels())
        for (auto step = 0; step <= SpanChecks::foldSteps; ++step)
            for (auto u: {0.1f, 0.6f, 0.95f})
                check(!SpanChecks::meetsItself(
                    SpanChecks::crossSection(*panel, u, SpanChecks::foldAt(step))));
};

auto tSpanThick = test("Span/isThickEverywhere") = []
{
    for (const auto* panel: SpanChecks::panels())
    {
        for (auto step = 0; step <= SpanChecks::foldSteps; step += 5)
        {
            auto fold = SpanChecks::foldAt(step);
            auto pose = panel->surface().poseAt(fold);

            for (auto v = 0.f; v < panel->plan().sheetLength(); v += 0.013f)
            {
                for (auto u = 0.05f; u < panel->plan().width; u += 0.19f)
                {
                    auto above = panel->surface().pointAbove({u, v}, pose);
                    auto next = panel->surface().pointAbove({u, v + 1.e-3f}, pose);
                    auto relief = panel->pattern().reliefAt({u, v});
                    auto below = panel->surface().pointBelow({u, v}, relief, pose);
                    auto out = cross(Vec3 {1.f, 0.f, 0.f}, normalize(next - above));
                    auto atCrease = length(next - above) < 0.999e-3f;

                    check(atCrease
                          || dot(above - below, out) > SpanPlan::thickness * 0.98f);
                }
            }
        }
    }
};

auto tSpanClosed = test("Span/sheetIsClosedWithAndWithoutItsHole") = []
{
    for (const auto* panel: SpanChecks::panels())
        for (auto fold: {0.f, 0.6f, 1.f})
            for (auto isImpressed: {false, true})
                check(SpanChecks::openEdgeCount(panel->sheetMesh(fold, isImpressed))
                      == 0);
};

auto tSpanNeighbours = test("Span/neighboursShareTheirEdges") = []
{
    const auto& panel = SpanChecks::climbing();
    auto mesh = panel.sheetMesh(0.f, true);
    using Corner = std::tuple<int, int, int>;
    auto owners = std::map<std::pair<Corner, Corner>, std::uint32_t> {};

    for (auto index = 0; index < mesh.indices.size(); index += 3)
    {
        for (auto side = 0; side < 3; ++side)
        {
            const auto& from = mesh.vertices[mesh.indices[index + side]];
            const auto& to = mesh.vertices[mesh.indices[index + (side + 1) % 3]];

            if (from.normal.z > 0.9f && to.normal.z > 0.9f)
                owners[{SpanChecks::gridPoint(from.position),
                        SpanChecks::gridPoint(to.position)}] = from.objectId;
        }
    }

    const auto& pattern = panel.pattern();
    auto pose = panel.surface().poseAt(0.f);
    auto shared = 0;
    auto total = 0;

    for (auto row = 0; row < pattern.rowCount(); ++row)
    {
        for (auto column = 0; column < pattern.columnCount(); ++column)
        {
            auto outline = pattern.outline({row, column});

            for (auto index = 0; index < outline.size(); ++index)
            {
                auto a = SpanChecks::gridPoint(
                    panel.surface().pointAbove(outline[index], pose));
                auto b = SpanChecks::gridPoint(panel.surface().pointAbove(
                    outline[(index + 1) % outline.size()], pose));
                auto inside = owners.find({a, b});
                auto outside = owners.find({b, a});
                ++total;

                if (inside != owners.end() && outside != owners.end()
                    && inside->second != outside->second)
                    ++shared;
            }
        }
    }

    check(total > 1000);
    check(shared == total);
};

auto tSpanOutline = test("Span/lizardsNeitherCrossThemselvesNorTouch") = []
{
    const auto& pattern = SpanChecks::climbing().pattern();
    auto line = pattern.outline({1, 0});
    check(!SpanChecks::meetsItself(line));

    for (auto tile:
         {SpanTile {1, 1}, SpanTile {2, 0}, SpanTile {2, 1}, SpanTile {0, 1}})
    {
        auto other = pattern.outline(tile);
        auto nearest = 1.f;

        for (const auto& a: line)
            for (const auto& b: other)
                nearest = std::min(nearest, distance(a, b));

        check(nearest > 0.02f);
    }
};

auto tSpanInverse = test("Span/foldingBackIsTheExactInverse") = []
{
    const auto& panel = SpanChecks::climbing();
    auto mechanism = SpanChecks::pressed(panel);
    SpanChecks::runFor(mechanism, 20.f);
    check(mechanism.state() == SpanState::Built);

    mechanism.reverse();
    SpanChecks::runFor(mechanism, 3.f);
    check(mechanism.state() == SpanState::Folding);
    SpanChecks::runFor(mechanism, 20.f);
    check(mechanism.save() == SpanSave {});

    auto before = panel.sheetMesh(0.f, false);
    auto after = panel.sheetMesh(mechanism.fold(), mechanism.isImpressed());
    check(before.vertices.size() == after.vertices.size());

    for (auto index = 0; index < before.vertices.size(); ++index)
        check(before.vertices[index].position == after.vertices[index].position);
};

auto tSpanReduced = test("Span/reducedMotionEndsTheSame") = []
{
    const auto& panel = SpanChecks::climbing();
    auto full = SpanChecks::pressed(panel);
    auto reduced = SpanChecks::pressed(panel);
    reduced.setReducedMotion(true);

    SpanChecks::runFor(full, 2.5f);
    SpanChecks::runFor(reduced, 2.5f);
    check(full.state() == SpanState::Folding);
    check(reduced.state() == SpanState::Built);

    SpanChecks::runFor(full, 10.f);
    check(full.save() == reduced.save());
    check(full.isImpressed() && reduced.isImpressed());
};

auto tSpanRecovery = test("Span/recoveryAlwaysGivesACompleteState") = []
{
    const auto& panel = SpanChecks::climbing();
    auto isComplete = [](const SpanMechanism& mechanism)
    {
        return mechanism.save() == SpanSave {}
               || mechanism.save() == SpanSave {SpanState::Built, 1.f};
    };

    for (auto isUnfolding: {false, true})
    {
        for (auto step = 0; step < 90; ++step)
        {
            auto mechanism = SpanChecks::pressed(panel);

            if (isUnfolding)
            {
                SpanChecks::runFor(mechanism, 10.f);
                mechanism.reverse();
            }

            SpanChecks::runFor(mechanism, (float) step * 0.1f);

            auto restored = SpanMechanism {};
            restored.restore(mechanism.save());
            check(isComplete(restored));

            mechanism.settle();
            check(isComplete(mechanism));
        }
    }

    auto odd = SpanMechanism {};
    odd.restore({SpanState::Built, 0.3f});
    check(isComplete(odd));
};

auto tSpanRetreat = test("Span/pressNeedsAFitAndAllowsARetreat") = []
{
    const auto& panel = SpanChecks::climbing();
    auto opening = panel.opening();
    auto mechanism = SpanMechanism {};

    check(!mechanism.beginPress(
        panel.registration(SheetFace::Front, opening.position, opening.heading)));
    check(mechanism.state() == SpanState::Untouched);

    mechanism = SpanChecks::pressed(panel);
    mechanism.update(SpanMechanism::pressSeconds * 0.5f);
    check(mechanism.press() > 0.4f);
    mechanism.retreat();
    check(mechanism.save() == SpanSave {});
};

auto tSpanIds = test("Span/walkSurfaceIdsAreStableAndDiffer") = []
{
    const auto& panel = SpanChecks::climbing();
    auto flat = panel.margins(0.f);
    auto built = panel.margins(1.f);
    auto ids = std::map<std::string, int> {};

    for (const auto& tread: panel.treads())
        ++ids[tread.id];

    ++ids[panel.undersideLanding().id];

    for (auto index = 0; index < flat.size(); ++index)
    {
        ++ids[flat[index].id];
        check(flat[index].id == built[index].id);
    }

    for (const auto& [id, count]: ids)
        check(count == 1);
};
