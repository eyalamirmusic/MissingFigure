#include <BridgePuzzle/BridgePuzzle.h>

#include <Canal/CanalLayout.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>

using namespace nano;
using namespace MissingFigure;

namespace BridgePuzzleChecks
{
constexpr auto speed = 0.6f;

const SpanPanel& panel()
{
    return canalSpanPanel();
}

const PanelGround& ground()
{
    static const auto result = PanelGround {panel()};
    return result;
}

const SurfaceNetwork& network()
{
    static const auto result = []
    {
        auto made = SurfaceNetwork {};
        check(ground().addTo(made));
        return made;
    }();

    return result;
}

// A lizard on the panel, driven the way a game should drive one.
struct Visit
{
    explicit Visit(float ticksPerSecond)
        : tick(1.f / ticksPerSecond)
    {
    }

    void place(const PanelContact& contact)
    {
        check(walker.place(ground().poseOf(contact)));
    }

    PanelContact contact() const { return *ground().contactOf(walker.pose()); }

    void step(const Vec3& wish, bool isActionPressed = false)
    {
        if (!puzzle.isCarrying())
            walker.advance(wish, speed, tick);

        puzzle.update({contact(), wish, isActionPressed}, tick);

        if (puzzle.isHolding() && !puzzle.isCarrying())
            place(puzzle.contact());
    }

    void run(float seconds, const Vec3& wish, bool isActionPressed = false)
    {
        for (auto time = 0.f; time < seconds; time += tick)
            step(wish, isActionPressed);
    }

    // On along the way round the sheet from here, whichever face this is.
    Vec3 onward() const
    {
        auto here = contact();
        here.heading = 0.f;
        return puzzle.frameOf(here).forward;
    }

    float path() const
    {
        auto here = contact();
        return panel().surface().toPath(here.face, here.position.y);
    }

    Frame frame() const
    {
        return puzzle.isCarrying() ? puzzle.carriedFrame() : walker.frame();
    }

    float tick;
    Walker walker {network()};
    BridgePuzzle puzzle {panel()};
};

Vec3 inward()
{
    return panel().frame().right();
}

// Turned to the left as seen on the back.
Vec3 inwardTurned(float angle)
{
    return inward() * std::cos(angle) + panel().frame().up * std::sin(angle);
}

PanelContact beside(SheetFace face, const Vec2& offset, float turn)
{
    auto opening = panel().opening();
    return {face, opening.position + offset, opening.heading + turn};
}

bool isFinished(const Visit& visit)
{
    return visit.puzzle.phase() == BridgePhase::Folding
           || visit.puzzle.phase() == BridgePhase::Built;
}

void walkRoundAndBack(float ticksPerSecond)
{
    auto visit = Visit {ticksPerSecond};
    auto end = panel().surface().pathLength() - 0.1f;
    visit.place({SheetFace::Back, {0.12f, 0.1f}, 0.f});

    for (auto way: {1.f, -1.f})
    {
        // Turn round on the spot first, so that only walking is measured.
        visit.run(0.5f, visit.onward() * way);
        auto previous = visit.frame();
        auto previousPath = visit.path();
        auto hasSeenTop = false;
        auto steps = 0;

        while (way > 0.f ? visit.path() < end : visit.path() > 0.1f)
        {
            visit.step(visit.onward() * way);
            auto next = visit.frame();
            auto here = visit.contact();
            auto moved = (visit.path() - previousPath) * way;

            check(std::abs(moved - speed * visit.tick) < 0.001f);
            check(distance(previous.position, next.position)
                  < speed * visit.tick + 1.e-4f);
            check(dot(previous.up, next.up)
                  > std::cos(speed * visit.tick / SpanPlan::rollRadius) - 1.e-3f);

            // Its left stays its left.
            check(dot(next.right(), inward()) * way > 0.999f);
            check(std::abs(here.position.x - 0.12f) < 0.002f);

            // Where the drawn panel says it is.
            check(distance(next.position, visit.puzzle.frameOf(here).position)
                  < 0.0015f);

            hasSeenTop = hasSeenTop || here.face == SheetFace::Roll;
            previous = next;
            previousPath = visit.path();

            if (++steps > 100000)
            {
                check(false);
                break;
            }
        }

        check(hasSeenTop || ticksPerSecond < 60.f);
        check(visit.contact().face
              == (way > 0.f ? SheetFace::Front : SheetFace::Back));
        check(visit.puzzle.phase() == BridgePhase::Idle);
    }
}
} // namespace BridgePuzzleChecks

auto tBridgeRound30 = test("BridgePuzzle/marginLeadsOverTheTopAndBackAt30") = []
{ BridgePuzzleChecks::walkRoundAndBack(30.f); };

auto tBridgeRound144 = test("BridgePuzzle/marginLeadsOverTheTopAndBackAt144") = []
{ BridgePuzzleChecks::walkRoundAndBack(144.f); };

auto tBridgeCanal = test("BridgePuzzle/groundJoinsTheCanalsThreshold") = []
{
    using namespace BridgePuzzleChecks;
    auto canal = canalNetwork(false);
    check(ground().addTo(canal));
    check(canal.join({"span.threshold", EndEdge},
                     ground().bottomEdge(SheetFace::Back)));

    auto walker = Walker {canal};
    auto start = panel().frame();
    start.position = start.pointAlong(-1.03f, 0.f, -0.2f);
    check(walker.placeNear(start, 0.1f));

    for (auto step = 0; step < 60; ++step)
    {
        auto up = walker.frame().up;
        auto isOnPanel = ground().contactOf(walker.pose()).has_value();
        check(isOnPanel == (std::abs(up.y) < 0.5f));
        walker.advance(isOnPanel ? panel().frame().up : panel().frame().forward,
                       speed,
                       1.f / 60);
    }

    auto contact = ground().contactOf(walker.pose());
    check(contact && contact->face == SheetFace::Back);
    check(contact && contact->position.y > 0.3f);
};

auto tBridgePoses = test("BridgePuzzle/contactsAndPosesAgree") = []
{
    using namespace BridgePuzzleChecks;

    for (auto face: {SheetFace::Back, SheetFace::Front})
    {
        for (auto v: {0.1f, 1.7f, 2.3f, 4.2f, 4.35f, 4.45f})
        {
            auto contact = PanelContact {face, {0.13f, v}, 0.7f};
            auto back = ground().contactOf(ground().poseOf(contact));
            check(back.has_value());
            check(back && back->face == face);
            check(back && distance(back->position, contact.position) < 1.e-4f);
            check(back && std::abs(back->heading - contact.heading) < 1.e-4f);
        }
    }

    check(!ground().contactOf({"span.threshold", {}}));
};

auto tBridgeFront = test("BridgePuzzle/frontNeverCompletesAndAlwaysLetsGo") = []
{
    using namespace BridgePuzzleChecks;

    for (auto ticks: {30.f, 144.f})
    {
        for (auto offset: {-0.18f, -0.05f, 0.f, 0.1f})
        {
            for (auto angle: {-0.8f, -0.3f, 0.f, 0.5f})
            {
                auto visit = Visit {ticks};
                visit.place(beside(SheetFace::Front, {-0.42f, offset}, 0.f));
                auto hasRested = false;

                auto checkStep = [&](const Vec3& wish, bool action)
                {
                    visit.step(wish, action);
                    hasRested =
                        hasRested || visit.puzzle.phase() == BridgePhase::Mismatched;
                    check(!isFinished(visit));
                    check(visit.puzzle.phase() != BridgePhase::Pressing);
                    check(visit.puzzle.fold() == 0.f);
                    check(visit.puzzle.notchClosed()
                          <= SpanRegistration::closestMirrored + 1.e-4f);
                };

                for (auto step = 0; step < (int) (6.f * ticks); ++step)
                    checkStep(inwardTurned(angle), step % 5 == 0);

                check(hasRested);

                // Turning on the spot helps no more.
                for (auto step = 0; step < (int) (6.f * ticks); ++step)
                    checkStep(inwardTurned((float) step * 0.05f), step % 3 == 0);

                visit.run(1.5f, -inward());
                check(!visit.puzzle.isHolding());
                check(visit.contact().face == SheetFace::Front);
                check(visit.contact().position.x < SpanPattern::margin);

                // The lizard may stay where it backed away to.
                visit.run(1.f, {});
                check(visit.puzzle.phase() == BridgePhase::Idle);
            }
        }
    }
};

auto tBridgeBack = test("BridgePuzzle/backCompletesFromManyOffsetsAndHeadings") = []
{
    using namespace BridgePuzzleChecks;

    for (auto ticks: {30.f, 144.f})
    {
        for (auto offset: {-0.19f, -0.1f, 0.f, 0.08f, 0.19f})
        {
            for (auto turn: {-3.f, -1.2f, 0.f, 0.6f, 2.f})
            {
                for (auto angle: {-0.4f, 0.f, 0.4f})
                {
                    auto visit = Visit {ticks};
                    visit.place(beside(SheetFace::Back, {-0.42f, offset}, turn));
                    visit.run(3.f, inwardTurned(angle));
                    check(visit.puzzle.phase() == BridgePhase::Folding);
                    check(visit.puzzle.isCarrying());
                }
            }
        }

        // Or the action alone, once near.
        for (auto offset:
             {Vec2 {-0.15f, 0.1f}, Vec2 {-0.05f, -0.15f}, Vec2 {0.f, 0.f}})
        {
            for (auto turn: {-0.9f, 0.f, 0.9f})
            {
                auto visit = Visit {ticks};
                visit.place(beside(SheetFace::Back, offset, turn));
                visit.step({}, true);
                visit.run(2.f, {});
                check(visit.puzzle.phase() == BridgePhase::Folding);
            }
        }
    }
};

auto tBridgeRetreat = test("BridgePuzzle/retreatWorksUntilThePress") = []
{
    using namespace BridgePuzzleChecks;

    for (auto ticks: {30.f, 144.f})
    {
        auto visit = Visit {ticks};
        visit.place(beside(SheetFace::Back, {-0.15f, 0.08f}, 0.3f));

        // Left alone it settles, and waits with a little daylight still showing.
        visit.run(5.f, {});
        check(visit.puzzle.phase() == BridgePhase::Registering);
        check(std::abs(visit.puzzle.notchClosed() - BridgePuzzle::restingClosed)
              < 1.e-3f);

        visit.step(-inward());
        check(!visit.puzzle.isHolding());
        visit.run(0.1f, -inward());
        auto place = visit.contact();
        visit.run(1.f, {});
        check(visit.contact() == place);
        check(!visit.puzzle.isHolding());

        // In again, and out in the middle of the press.
        for (auto step = 0;
             step < 1000 && visit.puzzle.phase() != BridgePhase::Pressing;
             ++step)
            visit.step(inward());

        check(visit.puzzle.phase() == BridgePhase::Pressing);
        visit.run(SpanMechanism::pressSeconds * 0.7f, inward());
        check(visit.puzzle.phase() == BridgePhase::Pressing);

        auto before = visit.puzzle.notchClosed();
        check(before > BridgePuzzle::restingClosed);
        visit.step(-inward());
        check(visit.puzzle.phase() == BridgePhase::Idle);
        check(before - visit.puzzle.notchClosed() < 0.15f);

        visit.run(1.5f, -inward());
        check(visit.contact().position.x < SpanPattern::margin);
        check(visit.puzzle.fold() == 0.f);
        check(!visit.puzzle.save().isBuilt);

        // Nothing is spoiled by it, and after the press there is no way out.
        visit.run(3.f, inward());
        check(visit.puzzle.phase() == BridgePhase::Folding);
        visit.run(0.5f, -inward());
        check(visit.puzzle.phase() == BridgePhase::Folding);
        check(visit.puzzle.isCarrying());
    }
};

auto tBridgeCarried = test("BridgePuzzle/carriedFrameIsContinuousToTheTread") = []
{
    using namespace BridgePuzzleChecks;

    for (auto ticks: {30.f, 144.f})
    {
        for (auto isReduced: {false, true})
        {
            auto visit = Visit {ticks};
            visit.puzzle.setReducedMotion(isReduced);
            visit.place(beside(SheetFace::Back, {-0.42f, 0.05f}, 0.f));

            auto length = isReduced ? SpanMechanism::reducedFoldSeconds
                                    : SpanMechanism::foldSeconds;
            auto previous = visit.frame();
            auto previousFold = 0.f;
            auto pressCount = 0;
            auto foldTime = 0.f;

            for (auto step = 0;
                 step < (int) (15.f * ticks) && !visit.puzzle.isReadyToPeel();
                 ++step)
            {
                visit.step(inward());
                auto next = visit.frame();
                auto change = visit.puzzle.fold() - previousFold;

                // The span's own frames move less than 30 of either per whole fold.
                auto most = 30.f * change + speed * visit.tick + 0.001f;
                check(distance(previous.position, next.position) < most);

                if (visit.puzzle.isCarrying() && change > 0.f)
                {
                    check(distance(previous.up, next.up) < most);
                    check(distance(previous.forward, next.forward) < most);
                }

                pressCount += visit.puzzle.wasJustPressed() ? 1 : 0;
                foldTime +=
                    visit.puzzle.phase() == BridgePhase::Folding ? visit.tick : 0.f;
                previous = next;
                previousFold = visit.puzzle.fold();
            }

            check(pressCount == 1);
            check(visit.puzzle.isReadyToPeel());
            check(std::abs(foldTime - length) < 0.1f);

            // On top of its tread, upright, still headed the same way.
            const auto& plan = panel().plan();
            auto row = panel().pattern().missingTile().row;
            auto standing = visit.puzzle.carriedFrame();
            check(dot(standing.up, plan.frame.up) > 0.9999f);
            check(dot(standing.forward, inward()) > 0.9999f);
            check(std::abs(plan.frame.pointToLocal(standing.position).y
                           - plan.rise * (float) row)
                  < 0.001f);

            auto built = canalNetwork(true);
            auto person = Walker {built};
            check(person.placeNear(standing));
            check(person.patchId() == "span.stair");

            visit.run(1.f, inward());
            check(visit.puzzle.isReadyToPeel());
            visit.puzzle.finishPeeling();
            check(!visit.puzzle.isHolding());
            check(!visit.puzzle.isCarrying());
            check(visit.puzzle.phase() == BridgePhase::Built);
            check(visit.puzzle.fold() == 1.f);
        }
    }
};

auto tBridgeSave = test("BridgePuzzle/saveIsBuiltFromThePressOn") = []
{
    using namespace BridgePuzzleChecks;
    auto visit = Visit {60.f};
    visit.place(beside(SheetFace::Back, {}, 0.f));
    // Taken hold of in one tick, pressed in the next.
    visit.step({}, true);
    check(visit.puzzle.phase() == BridgePhase::Registering);
    visit.step({});
    check(visit.puzzle.phase() == BridgePhase::Pressing);
    check(visit.puzzle.save() == BridgeSave {});

    visit.run(2.f, {});
    check(visit.puzzle.phase() == BridgePhase::Folding);
    check(visit.puzzle.save().isBuilt);

    auto again = BridgePuzzle {panel()};
    again.restore(visit.puzzle.save());
    check(again.phase() == BridgePhase::Built);
    check(again.fold() == 1.f);
    check(again.isImpressed());
    check(again.notchClosed() == 1.f);
    check(!again.isHolding());
    check(!again.isReadyToPeel());

    // Nobody on the panel changes nothing, built or not.
    again.update({}, 0.1f);
    check(again.phase() == BridgePhase::Built);

    again.restore({});
    again.update({}, 0.1f);
    check(again.phase() == BridgePhase::Idle);
    check(again.fold() == 0.f);
    check(again.notchClosed() == 0.f);
};
