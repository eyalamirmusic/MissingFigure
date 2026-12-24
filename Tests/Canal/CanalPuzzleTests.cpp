#include <Canal/PlayableCanal.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>
#include <set>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace CanalPuzzleChecks
{
// What it takes to come round behind a person when asked to; a tenth of a metre a step
// at the higher rate, where a jump is much more.
constexpr auto mostEyeSpeed = 14.f;

// Of the middle of the body, and of any point of a lizard: its feet go fastest.
constexpr auto mostDrawnSpeed = 3.f;
constexpr auto mostPointSpeed = 9.f;

// Metres and radians a second, however long a step is.
struct Fastest
{
    void see(const PlayablePlace& place, float seconds)
    {
        auto bodyNow = place.playerFrame();
        auto eyeNow = place.cameraView(1.f).frame;

        if (hasSeen)
        {
            note(body, distance(bodyNow.position, bodyBefore.position), seconds);
            note(turn, angleBetween(bodyNow.up, bodyBefore.up), seconds);
            note(eye, distance(eyeNow.position, eyeBefore.position), seconds);
            note(look, angleBetween(eyeNow.forward, eyeBefore.forward), seconds);
        }

        bodyBefore = bodyNow;
        eyeBefore = eyeNow;
        hasSeen = true;
    }

    static float angleBetween(const Vec3& a, const Vec3& b)
    {
        return std::atan2(length(cross(a, b)), dot(a, b));
    }

    static void note(float& most, float change, float seconds)
    {
        most = std::max(most, change / seconds);
    }

    float body = 0.f;
    float turn = 0.f;
    float eye = 0.f;
    float look = 0.f;
    Frame bodyBefore;
    Frame eyeBefore;
    bool hasSeen = false;
};

// The player as drawn. The lizard is the same mesh before and after it lands, so its
// points can be followed all the way; the other forms only as a whole.
struct Skin
{
    void see(PlayablePlace& place, float seconds)
    {
        constexpr auto playerMeshes = 6;
        place.bendMeshes(1.f);
        auto now = Vector<Vec3> {};

        for (const auto& instance: place.instances(1.f))
            if (instance.meshIndex < playerMeshes)
                for (const auto& vertex:
                     place.meshes().dynamicMeshes[instance.meshIndex].vertices)
                    now.add(instance.transform.pointToWorld(vertex.position));

        auto middleNow = Vec3 {};

        for (const auto& point: now)
            middleNow += point / (float) now.size();

        // Another form is another mesh, whose points lie elsewhere on the same body.
        if (!now.empty() && now.size() == points.size())
        {
            auto gone = distance(middleNow, middleBefore);
            Fastest::note(middle, gone, seconds);

            if (gone > mostDrawnSpeed * seconds)
                std::cout << "the body is drawn " << gone << " away, from "
                          << middleBefore.x << " " << middleBefore.y << " "
                          << middleBefore.z << " to " << middleNow.x << " "
                          << middleNow.y << " " << middleNow.z << " on "
                          << place.walker().patchId() << "\n";

            auto furthest = 0.f;

            if (place.playerForm() >= 1.f)
                for (auto index = 0; index < now.size(); ++index)
                    furthest =
                        std::max(furthest, distance(now[index], points[index]));

            Fastest::note(lizard, furthest, seconds);

            if (furthest > mostPointSpeed * seconds)
                std::cout << "part of the lizard is drawn " << furthest
                          << " away, near " << middleNow.x << " " << middleNow.y
                          << " " << middleNow.z << " on "
                          << place.walker().patchId() << "\n";
        }

        points = now;
        middleBefore = middleNow;
    }

    float middle = 0.f;
    float lizard = 0.f;
    Vector<Vec3> points;
    Vec3 middleBefore;
};

struct Played
{
    std::set<std::string> patches;
    std::set<BridgePhase> phases;
    int presses = 0;
    float personOnPanel = 0.f;
    float mostClosedInFront = 0.f;
    float formAtHead = 1.f;
    bool wasBuiltFromFront = false;
    Fastest fastest;
    Skin skin;
};

Played play(PlayableCanal& canal, float ticksPerSecond)
{
    constexpr auto longest = 150.f;

    auto played = Played {};
    auto walk = CanalPuzzleWalk {};
    auto tick = 1.f / ticksPerSecond;
    auto wasPressed = false;

    for (auto time = 0.f; time < longest && !walk.isDone(); time += tick)
    {
        const auto& puzzle = *canal.missingSpan();
        auto isInFront = walk.isTryingFront();
        auto input = walk.next(canal, puzzle, tick);
        auto phase = puzzle.phase();
        played.presses += input.shouldInteract && !wasPressed ? 1 : 0;
        wasPressed = input.shouldInteract;
        auto eyeBefore = canal.cameraView(1.f).frame.position;
        canal.step(input, tick);
        auto eyeNow = canal.cameraView(1.f).frame.position;

        played.skin.see(canal, tick);

        if (time > 0.f && distance(eyeNow, eyeBefore) > mostEyeSpeed * tick)
            std::cout << "the eye jumps at " << time << " from " << eyeBefore.x
                      << " " << eyeBefore.y << " " << eyeBefore.z << " to "
                      << eyeNow.x << " " << eyeNow.y << " " << eyeNow.z << " on "
                      << canal.walker().patchId() << "\n";

        auto patch = canal.walker().patchId();
        played.fastest.see(canal, tick);
        played.patches.insert(patch);
        played.phases.insert(puzzle.phase());
        played.wasBuiltFromFront |=
            isInFront && puzzle.phase() > BridgePhase::Mismatched;

        if (patch.starts_with("panel."))
            played.personOnPanel =
                std::max(played.personOnPanel, 1.f - canal.playerForm());

        if (patch == "span.head")
            played.formAtHead = canal.playerForm();

        if (puzzle.phase() != phase)
            std::cout << "phase " << (int) puzzle.phase() << " at " << time << " on "
                      << patch << "\n";
    }

    if (!walk.isDone())
    {
        auto place = canal.playerFrame().position;
        std::cout << "stuck on " << canal.walker().patchId() << " at " << place.x
                  << " " << place.y << " " << place.z << "\n";
    }

    std::cout << "fastest body " << played.fastest.body << ", its up "
              << played.fastest.turn << ", eye " << played.fastest.eye << ", look "
              << played.fastest.look << "; drawn " << played.skin.middle
              << ", lizard's points " << played.skin.lizard << "; form at the head "
              << played.formAtHead << "\n";
    return played;
}

PlayerInput toward(const PlayablePlace& place, const Vec3& way)
{
    const auto& view = place.heading();
    return {.move = {dot(way, view.right()), dot(way, view.forward)}};
}

void walkTo(PlayableCanal& canal, const Vector<RouteStop>& stops)
{
    constexpr auto tick = 1.f / 60.f;
    auto walk = GuidedWalk {stops};

    for (auto step = 0; step < 60 * 60 && !walk.isDone(); ++step)
        canal.step({walk.move(canal)}, tick);

    check(walk.isDone());
}

enum class Reduced
{
    Never,
    FromTheStart,
    OnceFolding
};

// From the press until the view has come to rest over the finished stair.
struct Ride
{
    void see(const Frame& view, float tick)
    {
        auto turned = (before.inverse() * view).rotation();
        auto angle = 2.f * std::atan2(length(turned.xyz()), std::abs(turned.w));
        turn += angle;
        fastestTurn = std::max(fastestTurn, angle / tick);
        restless += angle / tick > radians(2.f) ? tick : 0.f;
        before = view;
    }

    float folding = 0.f;

    // Of the view: radians in all, radians a second, and seconds of turning.
    float turn = 0.f;
    float fastestTurn = 0.f;
    float restless = 0.f;

    Frame before;
    WalkerPose end;
    float form = 0.f;
    bool isBuilt = false;
};

Ride ride(Reduced reduced, float ticksPerSecond)
{
    constexpr auto longest = 60.f;
    constexpr auto resting = 5.f;

    auto canal = PlayableCanal {false};
    auto walk = CanalPuzzleWalk {};
    auto tick = 1.f / ticksPerSecond;
    const auto& puzzle = *canal.missingSpan();
    canal.setReducedRoll(reduced == Reduced::FromTheStart);

    for (auto time = 0.f; time < longest && puzzle.phase() != BridgePhase::Folding;
         time += tick)
        canal.step(walk.next(canal, puzzle, tick), tick);

    check(puzzle.phase() == BridgePhase::Folding);

    auto result = Ride {};
    result.before = canal.cameraView(1.f).frame;
    auto rested = 0.f;

    for (auto time = 0.f; time < longest && rested < resting; time += tick)
    {
        if (reduced == Reduced::OnceFolding && time > 1.f)
            canal.setReducedRoll(true);

        canal.step({}, tick);
        result.see(canal.cameraView(1.f).frame, tick);
        (puzzle.isBuilt() ? rested : result.folding) += tick;
    }

    result.end = canal.walker().pose();
    result.form = canal.playerForm();
    result.isBuilt = canal.isSpanBuilt() && puzzle.fold(1.f) == 1.f
                     && puzzle.save().isBuilt && !puzzle.isCarrying();

    std::cout << "at " << ticksPerSecond << " Hz, reduced " << (int) reduced
              << ": folds for " << result.folding << " s, the view turns "
              << result.turn << ", at most " << result.fastestTurn
              << " a second, for " << result.restless << " s\n";
    return result;
}
} // namespace CanalPuzzleChecks

using namespace CanalPuzzleChecks;

auto tCanalPuzzle = test("Canal/thePuzzleIsPlayedFromTowpathToFarBank") = []
{
    for (auto ticksPerSecond: {30.f, 144.f})
    {
        auto canal = PlayableCanal {false};
        auto played = play(canal, ticksPerSecond);

        check(canal.isSpanBuilt());
        check(canal.walker().patchId() == "terrace.walk");
        check(canal.playerForm() == 0.f);
        check(played.presses == 1);
        check(played.personOnPanel == 0.f);
        check(!played.wasBuiltFromFront);

        for (const auto* patch:
             {"spur", "panel.front.margin", "panel.top", "panel.back.margin"})
            check(played.patches.contains(patch));

        for (auto phase: {BridgePhase::Mismatched,
                          BridgePhase::Registering,
                          BridgePhase::Folding,
                          BridgePhase::Built})
            check(played.phases.contains(phase));

        // Nothing walks or folds faster than this, and a jump would.
        check(played.fastest.body < 2.f);
        check(played.fastest.eye < mostEyeSpeed);
        check(played.skin.middle > 0.f);
        check(played.skin.middle < mostDrawnSpeed);
        check(played.skin.lizard < mostPointSpeed);
    }
};

auto tCanalPuzzleReduced = test("Canal/reducedRollCalmsTheFoldToTheSameEnd") = []
{
    for (auto ticksPerSecond: {30.f, 144.f})
    {
        auto usual = ride(Reduced::Never, ticksPerSecond);
        check(std::abs(usual.folding - SpanMechanism::foldSeconds) < 0.1f);
        check(usual.isBuilt);

        for (auto reduced: {Reduced::FromTheStart, Reduced::OnceFolding})
        {
            auto calm = ride(reduced, ticksPerSecond);
            check(calm.folding < usual.folding * 0.5f);
            check(calm.turn < usual.turn);
            check(calm.restless < usual.restless);

            check(calm.isBuilt);
            check(calm.form == usual.form);
            check(calm.end == usual.end);
        }
    }
};

auto tCanalPuzzleLeft = test("Canal/leavingThePuzzleMakesAPersonAgain") = []
{
    auto canal = PlayableCanal {false};
    walkTo(canal,
           {canalStop("towpath.west", {-1.f, 0.f, 5.4f}),
            canalStop("service.ledge", {-1.f, 0.f, 1.2f}),
            canalStop("span.threshold", {-1.02f, 0.f, 0.3f})});
    check(canal.playerForm() == 1.f);

    // Up the panel for a while, and back down.
    for (auto step = 0; step < 180; ++step)
        canal.step(toward(canal, {0.f, 1.f, -1.f}), 1.f / 60.f);

    check(canal.walker().patchId() == "panel.back.margin");
    check(canal.walker().frame().position.y > 0.5f);

    for (auto step = 0;
         step < 900 && canal.walker().patchId() == "panel.back.margin";
         ++step)
        canal.step(toward(canal, {0.f, -1.f, 0.f}), 1.f / 60.f);

    walkTo(canal,
           {canalStop("span.threshold", {-0.8f, 0.f, 0.3f}),
            canalStop("service.ledge", {-0.8f, 0.f, 2.f}),
            canalStop("towpath.west", {-3.f, 0.f, 5.6f})});
    check(canal.playerForm() == 0.f);
    check(!canal.isSpanBuilt());
};

auto tCanalPuzzleElsewhere = test("Canal/onlyThePierMakesALizard") = []
{
    auto canal = PlayableCanal {false};
    auto walk = GuidedWalk {canalTour(false)};
    auto most = 0.f;

    for (auto step = 0; step < 60 * 200 && !walk.isDone(); ++step)
    {
        canal.step({walk.move(canal)}, 1.f / 60.f);
        most = std::max(most, canal.playerForm());
    }

    check(walk.isDone());
    check(most == 0.f);
};
