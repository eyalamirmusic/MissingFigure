#include <Play/PlayPlace.h>
#include <World/FixedTimestep.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace nano;
using namespace MissingFigure;

namespace PlayTests
{
constexpr auto stepSeconds = (float) FixedTimestep::secondsPerStep;
constexpr auto stepsPerSecond = 120;

void run(PlayablePlace& place, const PlayerInput& input, float seconds)
{
    auto steps = (int) std::lround(seconds * (float) stepsPerSecond);

    for (auto step = 0; step < steps; ++step)
        place.step(input, stepSeconds);
}

// Every step of a guided walk, until it is done and has come to rest.
template <typename Seen>
void walkAll(PlayablePlace& place, const Vector<RouteStop>& stops, Seen&& seen)
{
    constexpr auto longest = 240 * stepsPerSecond;

    auto walk = GuidedWalk {stops};

    for (auto step = 0; step < longest && !walk.isDone(); ++step)
    {
        place.step({walk.move(place)}, stepSeconds);
        seen();
    }

    check(walk.isDone());

    for (auto step = 0; step < 2 * stepsPerSecond; ++step)
    {
        place.step({}, stepSeconds);
        seen();
    }
}

float degreesBetween(const Frame& a, const Frame& b)
{
    auto turn = a.rotation().conjugate() * b.rotation();
    return 2.f * std::atan2(length(turn.xyz()), std::abs(turn.w)) * 180.f / pi;
}

float closestObstacle(const PlayablePlace& place, const Vec3& point)
{
    auto least = 1.e6f;

    for (const auto& obstacle: place.description().cameraObstacles)
        least = std::min(least, obstacle.distanceTo(point));

    return least;
}

float closestPair(const PlayablePlace& place)
{
    auto everyone = place.inhabitants().positions();
    everyone.add(place.walker().frame().position);
    auto least = 1.e6f;

    for (auto first = 0; first < everyone.size(); ++first)
        for (auto second = 0; second < first; ++second)
            least = std::min(least, distance(everyone[first], everyone[second]));

    return least;
}

PlayableSetup withoutPeople()
{
    auto setup = playStudySetup();
    setup.inhabitants.clear();
    return setup;
}

int countOf(const Vector<WorldSound>& sounds, Audio::SoundKind kind)
{
    return (int) std::count_if(sounds.begin(),
                               sounds.end(),
                               [&](const WorldSound& sound)
                               { return sound.kind == kind; });
}

bool isSame(const CameraView& a, const CameraView& b)
{
    return a.frame == b.frame && a.verticalFov == b.verticalFov;
}

// How evenly a camera moves, and whether it stays out of the walls.
struct CameraWatch
{
    explicit CameraWatch(const PlayablePlace& placeToWatch)
        : place(placeToWatch)
        , last(place.cameraView(1.f).frame)
    {
    }

    void see()
    {
        auto now = place.cameraView(1.f).frame;
        mostMoved = std::max(mostMoved, distance(now.position, last.position));
        mostTurned = std::max(mostTurned, degreesBetween(now, last));
        clearance = std::min(clearance, closestObstacle(place, now.position));
        last = now;
    }

    bool isSmooth() const
    {
        if (mostMoved >= 0.05f || mostTurned >= 2.f || clearance <= 0.f)
            std::printf("moved %.4f m, turned %.3f degrees, clear by %.3f m\n",
                        mostMoved,
                        mostTurned,
                        clearance);

        return mostMoved < 0.05f && mostTurned < 2.f && clearance > 0.f;
    }

    const PlayablePlace& place;
    Frame last;
    float mostMoved = 0.f;
    float mostTurned = 0.f;
    float clearance = 1.e6f;
};
} // namespace PlayTests

using namespace PlayTests;

auto tPlayOpening = test("Play/cameraKeepsTheOpeningUntilThePlayerActs") = []
{
    auto place = PlayStudyPlace {};
    auto composed = playStudySetup().openingCamera.toView();
    auto opening = place.cameraView(1.f);

    check(nearlyEqual(opening.frame, composed.frame, 1.e-4f));

    for (auto step = 0; step < 10 * stepsPerSecond; ++step)
    {
        place.step({}, stepSeconds);
        check(isSame(place.cameraView(0.3f), opening));
        check(isSame(place.cameraView(1.f), opening));
    }
};

auto tPlayComposed = test("Play/anOpeningSeenThroughAWallIsKeptToo") = []
{
    auto setup = withoutPeople();
    const auto& camera = setup.openingCamera;
    auto halfway = lerp(camera.target(), camera.toView().frame.position, 0.5f);
    setup.cameraObstacles.add({Frame::at(halfway), {1.f, 1.f, 1.f}});

    auto place = PlayablePlace {setup};
    auto opening = place.cameraView(1.f);

    check(nearlyEqual(opening.frame, camera.toView().frame, 1.e-4f));
    run(place, {}, 2.f);
    check(isSame(place.cameraView(1.f), opening));
};

auto tPlayFollow = test("Play/walkingBringsTheCameraInAtItsOwnPace") = []
{
    auto place = PlayablePlace {withoutPeople()};
    auto watch = CameraWatch {place};
    auto wide = place.description().openingCamera.distance();

    for (auto step = 0; step < 6 * stepsPerSecond; ++step)
    {
        place.step({{0.3f, 1.f}}, stepSeconds);
        watch.see();
    }

    check(watch.isSmooth());

    // The walk ends at a wall, with the camera no farther off than it follows.
    walkAll(place, {{"floor", {-2.f, 0.f}}}, [&] { watch.see(); });
    walkAll(place, {{"floor", {-2.f, 2.f}}}, [&] { watch.see(); });

    auto focus = place.walker().frame().pointAlong(0.f, 1.35f, 0.f);
    auto arm = distance(place.cameraView(1.f).frame.position, focus);

    check(watch.isSmooth());
    check(arm < place.description().followDistance + 0.01f);
    check(arm > 1.f);
    check(arm < wide * 0.5f);
};

auto tPlayWalk = test("Play/cameraNeverJumpsOnTheWholeWalk") = []
{
    auto place = PlayStudyPlace {};
    auto start = place.walker().frame().position;
    auto watch = CameraWatch {place};
    auto visited = Vector<std::string> {};

    walkAll(place,
            playStudyWalk(),
            [&]
            {
                watch.see();

                const auto& patch = place.walker().patchId();

                if (visited.empty() || visited.back() != patch)
                    visited.add(patch);
            });

    check(watch.isSmooth());
    check(visited
          == Vector<std::string> {"floor",
                                  "stair",
                                  "landing",
                                  "stair",
                                  "floor",
                                  "cove",
                                  "wall",
                                  "cove",
                                  "floor"});

    // The way back is the way there.
    check(distance(place.walker().frame().position, start) < 0.03f);
};

auto tPlayLooking = test("Play/lookingRoundNeverPutsTheCameraInAWall") = []
{
    auto place = PlayStudyPlace {};
    auto least = 1.e6f;

    walkAll(place,
            playStudyWalk(),
            [&]
            {
                place.look({0.021f, 0.004f});
                least = std::min(
                    least,
                    closestObstacle(place, place.cameraView(1.f).frame.position));

                place.look({0.f, -0.0043f});
                least = std::min(
                    least,
                    closestObstacle(place, place.cameraView(0.5f).frame.position));
            });

    check(least > 0.f);
};

auto tPlayReverse = test("Play/reversedInputLeadsBack") = []
{
    auto setup = withoutPeople();
    setup.start = {"floor", {1.f, 1.f}, {1.f, 0.f}};
    setup.openingCamera.setYawAndPitch(-halfPi, radians(-19.f));

    auto place = PlayablePlace {setup};
    auto start = place.walker().frame();

    // Straight ahead over the cove and up the wall, and back down.
    run(place, {{0.f, 1.f}}, 5.f);
    run(place, {}, 1.f);
    check(place.walker().patchId() == "wall");
    check(dot(place.walker().frame().up, Vec3 {-1.f, 0.f, 0.f}) > 0.999f);

    run(place, {{0.f, -1.f}}, 2.f);
    walkAll(place, {{"cove", {-1.f, 1.f}}, {"floor", {1.f, 1.f}}}, [] {});

    check(distance(place.walker().frame().position, start.position) < 0.02f);
    check(dot(place.walker().frame().up, start.up) > 0.9999f);
    check(dot(place.heading().up, start.up) > 0.9999f);

    // On one kind of ground the same time back is enough.
    run(place, {{0.f, 1.f}}, 1.5f);
    run(place, {}, 1.f);
    run(place, {{0.f, -1.f}}, 1.5f);
    run(place, {}, 1.f);
    check(distance(place.walker().frame().position, start.position) < 0.03f);
};

auto tPlayRates = test("Play/frameRateDoesNotChangeTheWalk") = []
{
    // Sticks held for whole sixths of a second, which every rate can keep.
    auto endAt = [](int framesPerSecond)
    {
        auto place = PlayStudyPlace {};
        auto timestep = FixedTimestep {};
        auto held = Vector<Vec2> {
            {0.f, 1.f}, {1.f, 0.4f}, {-0.6f, 1.f}, {1.f, 0.f}, {1.f, 0.f}};

        for (auto frame = 0; frame < framesPerSecond * 10; ++frame)
        {
            auto move = held[frame / (framesPerSecond * 2)];
            auto steps = timestep.advance(1.0 / (double) framesPerSecond);

            for (auto step = 0; step < steps; ++step)
                place.step({move}, stepSeconds);
        }

        for (auto step = 0; step < 2 * stepsPerSecond; ++step)
            place.step({}, stepSeconds);

        return Vector<Frame> {place.walker().frame(), place.cameraView(1.f).frame};
    };

    auto expected = endAt(60);

    for (auto rate: {30, 144})
    {
        auto end = endAt(rate);
        check(distance(end[0].position, expected[0].position) < 0.03f);
        check(distance(end[1].position, expected[1].position) < 0.06f);
        check(degreesBetween(end[1], expected[1]) < 1.f);
    }
};

auto tPlayGravity = test("Play/inhabitantsKeepTheirGravity") = []
{
    auto place = PlayStudyPlace {};
    auto ups = Vector<Vec3> {};

    for (auto index = 0; index < place.inhabitants().size(); ++index)
        ups.add(place.inhabitants().figure(index).frame().up);

    check(ups.size() == 4);
    check(dot(ups[2], Vec3 {-1.f, 0.f, 0.f}) > 0.9999f);

    auto isKept = true;

    walkAll(place,
            playStudyWalk(),
            [&]
            {
                for (auto index = 0; index < ups.size(); ++index)
                    isKept &=
                        dot(place.inhabitants().figure(index).frame().up, ups[index])
                        > 0.9999f;
            });

    check(isKept);
};

auto tPlayTimetable = test("Play/inhabitantsWalkOnUnseenAndAreAlwaysTheSame") = []
{
    auto first = PlayStudyPlace {};
    auto second = PlayStudyPlace {};
    auto before = first.inhabitants().positions();

    second.look({pi, 0.2f});
    run(first, {}, 30.f);
    run(second, {}, 30.f);

    for (auto index = 0; index < before.size(); ++index)
    {
        auto now = first.inhabitants().positions()[index];
        check(now == second.inhabitants().positions()[index]);
        check(index == 3 || distance(now, before[index]) > 0.2f);
    }
};

auto tPlayApart = test("Play/nobodyWalksThroughAnyone") = []
{
    auto place = PlayStudyPlace {};
    auto least = closestPair(place);
    auto see = [&] { least = std::min(least, closestPair(place)); };

    walkAll(place, playStudyWalk(), see);

    // Across the waiter's way, to stand on it, and along it against the traffic.
    auto alongTheRound = Vector<RouteStop> {{"floor", {0.6f, -1.f}},
                                            {"floor", {0.6f, 1.4f}},
                                            {"floor", {-3.f, 1.4f}},
                                            {"floor", {-3.f, -3.2f}},
                                            {"floor", {0.6f, -3.2f}},
                                            {"floor", {0.6f, 1.4f}}};
    walkAll(place, alongTheRound, see);

    for (auto step = 0; step < 40 * stepsPerSecond; ++step)
    {
        place.step({}, stepSeconds);
        see();
    }

    // Into whoever sits at the table.
    walkAll(place, {{"floor", {2.f, -1.4f}}}, see);
    run(place, {{0.f, -1.f}}, 2.f);
    see();

    if (least < 0.35f)
        std::printf("two people came within %.3f m\n", least);

    check(least >= 0.35f);
};

auto tPlayLate = test("Play/heldUpInhabitantsMakeUpTheirTime") = []
{
    auto disturbed = PlayStudyPlace {};
    auto alone = PlayStudyPlace {};

    auto mostApart = 0.f;

    auto waiterApart = [&]
    {
        return distance(disturbed.inhabitants().positions()[0],
                        alone.inhabitants().positions()[0]);
    };

    auto keepUp = [&]
    {
        alone.step({}, stepSeconds);
        mostApart = std::max(mostApart, waiterApart());
    };

    // Stands on the waiter's round until the waiter has gone by, then goes away.
    walkAll(disturbed, {{"floor", {0.6f, -1.f}}}, keepUp);

    for (auto step = 0; step < 15 * stepsPerSecond; ++step)
    {
        disturbed.step({}, stepSeconds);
        keepUp();
    }

    check(mostApart > 0.3f);
    walkAll(disturbed, {{"floor", {3.4f, 3.4f}}}, keepUp);

    for (auto step = 0; step < 60 * stepsPerSecond; ++step)
    {
        disturbed.step({}, stepSeconds);
        keepUp();
    }

    check(waiterApart() < 1.e-3f);
};

auto tPlayPair = test("Play/aPairWalksAsOneAndMakesRoom") = []
{
    auto setup = withoutPeople();
    auto route =
        Vector<RouteStop> {{"floor", {-0.6f, 3.4f}}, {"floor", {-0.6f, -3.4f}}};

    auto& leader = setup.inhabitants.create();
    leader.activity = Activity::ArmRoundCompanion;
    leader.route = route;

    auto& other = setup.inhabitants.create();
    other.activity = Activity::ArmRoundCompanion;
    other.walksBeside = 0;

    auto place = PlayablePlace {setup};
    auto least = 1.e6f;
    auto most = 0.f;
    auto traveled = 0.f;

    // The player stands in their way.
    for (auto step = 0; step < 30 * stepsPerSecond; ++step)
    {
        place.step({}, stepSeconds);

        const auto& pair = place.inhabitants().positions();
        least = std::min(least, closestPair(place));
        most = std::max(most, distance(pair[0], pair[1]));
        traveled = std::max(traveled, pair[0].z);
    }

    check(least >= 0.35f);
    check(most < 0.42f);
    check(traveled > 3.f);
};

auto tPlayStill = test("Play/aStillSceneSettlesExactly") = []
{
    auto place = PlayablePlace {withoutPeople()};
    run(place, {{0.4f, 1.f}}, 3.f);
    run(place, {.isStudying = true}, 2.f);
    run(place, {}, 6.f);
    place.bendMeshes(1.f);

    auto view = place.cameraView(1.f);
    auto instances = place.instances(1.f);

    for (auto step = 0; step < 2 * stepsPerSecond; ++step)
    {
        place.step({}, stepSeconds);
        auto blend = (float) (step % 7) / 7.f;

        check(place.bendMeshes(blend).empty());
        check(isSame(place.cameraView(blend), view));
        check(place.instances(blend)[0].transform == instances[0].transform);
    }
};

auto tPlayStudy = test("Play/studyWidensAndReleasesSmoothly") = []
{
    // With the view left as the opening has it, to come back to.
    auto place = PlayablePlace {withoutPeople()};
    place.setAutomaticFollow(false);
    walkAll(place, {{"floor", {1.f, -2.5f}}, {"floor", {-1.f, -1.f}}}, [] {});

    auto close = place.cameraView(1.f);
    auto opening = place.description().openingCamera.toView();

    run(place, {.isStudying = true}, 5.f);
    check(nearlyEqual(place.cameraView(1.f).frame, opening.frame, 0.01f));

    run(place, {}, 4.f);
    check(distance(place.cameraView(1.f).frame.position, close.frame.position)
          < 0.5f);

    // Far from home, on the landing, it only draws back.
    walkAll(
        place,
        {{"floor", {-1.5f, 3.f}}, {"stair", {0.f, 1.f}}, {"landing", {0.f, 0.f}}},
        [] {});
    auto focus = place.walker().frame().pointAlong(0.f, 1.35f, 0.f);
    auto usual = distance(place.cameraView(1.f).frame.position, focus);
    auto watch = CameraWatch {place};

    for (auto step = 0; step < 3 * stepsPerSecond; ++step)
    {
        place.step({.isStudying = true}, stepSeconds);
        watch.see();
    }

    auto wide = distance(place.cameraView(1.f).frame.position, focus);
    check(wide > usual * 1.5f);

    place.scaleDistance(0.5f);
    check(distance(place.cameraView(1.f).frame.position, focus) < wide * 0.7f);
    check(watch.mostMoved < 0.1f);
    check(watch.clearance > 0.f);
};

auto tPlayRecentre = test("Play/recentreLooksWhereThePlayerFaces") = []
{
    auto place = PlayablePlace {withoutPeople()};
    place.setAutomaticFollow(false);
    run(place, {{1.f, 0.f}}, 1.5f);
    run(place, {}, 1.f);

    auto facing = place.walker().frame().forward;
    check(dot(place.heading().forward, facing) < 0.1f);

    run(place, {.shouldRecentre = true}, 3.f);
    check(dot(place.heading().forward, facing) > 0.9999f);
};

auto tPlayRetreat = test("Play/retreatLeavesTheCove") = []
{
    auto place = PlayablePlace {withoutPeople()};
    walkAll(place, {{"floor", {3.f, 0.f}}, {"cove", {0.f, 0.9f}}}, [] {});
    check(place.walker().patchId() == "cove");

    run(place, {.shouldRetreat = true}, 0.5f);
    check(place.walker().patchId() == "floor");
    check(dot(place.heading().up, Vec3 {0.f, 1.f, 0.f}) > 0.9999f);
};

auto tPlaySounds = test("Play/soundsComeWithTheSteps") = []
{
    using Audio::SoundKind;

    auto place = PlayablePlace {withoutPeople()};
    run(place, {}, 3.f);
    check(place.takeSounds().empty());

    run(place, {{0.f, 1.f}}, 3.f);
    auto sounds = place.takeSounds();
    auto footsteps = countOf(sounds, SoundKind::FootstepStone);

    check(footsteps >= 4 && footsteps <= 8);
    check(place.takeSounds().empty());

    for (const auto& sound: sounds)
        check(std::abs(sound.position.y) < 0.02f);

    auto peopled = PlayStudyPlace {};
    run(peopled, {}, 22.f);
    sounds = peopled.takeSounds();

    check(countOf(sounds, SoundKind::FootstepStone) > 60);
    check(countOf(sounds, SoundKind::CrockeryClink) >= 5);
    check(countOf(sounds, SoundKind::Cutlery) >= 4);
};

auto tPlayGround = test("Play/groundChangesUnderPeopleWithoutMovingThem") = []
{
    auto place = PlayStudyPlace {};
    run(place, {{0.f, 1.f}}, 1.5f);

    // Another patch first, so that every index is one more.
    auto extended = [](const PlayableSetup& old)
    {
        auto annexe = FloorPatch {};
        annexe.id = "annexe";
        annexe.frame = Frame::at({-6.f, 0.f, 0.f});
        annexe.corners = FloorPatch::rectangle(4.f, 8.f);

        auto change = GroundChange {};
        change.network.add(annexe);
        change.cameraObstacles = old.cameraObstacles;
        return change;
    };

    // Without the ground they are on, nothing happens.
    auto stood = place.walker().frame();
    auto everyone = place.inhabitants().positions();
    check(!place.changeGround(extended(place.description())));
    check(place.walker().frame() == stood);
    check(place.walker().patchId() == "floor");
    run(place, {}, 0.5f);

    auto change = extended(place.description());
    auto floor = FloorPatch {};
    floor.id = "floor";
    floor.corners = FloorPatch::rectangle(8.f, 8.f);
    floor.blockers.add(Blocker::box({2.2f, -2.2f}, {1.5f, 1.1f}));

    // Someone else's floor is missing still.
    auto partial = extended(place.description());
    partial.network.add(floor);
    check(!place.changeGround(std::move(partial)));

    auto quiet = PlayablePlace {withoutPeople()};
    run(quiet, {{0.f, 1.f}}, 1.5f);
    auto before = quiet.walker().frame();
    change.network.add(floor);
    change.network.joinMatchingEdges();
    check(quiet.changeGround(std::move(change)));
    check(nearlyEqual(quiet.walker().frame(), before, 1.e-3f));
    check(quiet.walker().patchId() == "floor");

    auto walk = GuidedWalk {{{"annexe", {0.f, 0.f}}}};

    for (auto step = 0; step < 20 * stepsPerSecond && !walk.isDone(); ++step)
        quiet.step({walk.move(quiet)}, stepSeconds);

    check(walk.isDone());
    check(quiet.walker().patchId() == "annexe");
};

auto tPlayParts = test("Play/movingPartsTurnMoveAndChangeShape") = []
{
    auto box = MeshData {};
    addBox(box, {}, {1.f, 1.f, 1.f}, {});

    auto setup = withoutPeople();
    setup.movingParts.add({box, Frame::at({0.f, 5.f, 0.f}), 1.f});
    setup.movingParts.add({{}, Frame::at({3.f, 5.f, 0.f})});
    auto place = PlayablePlace {std::move(setup)};
    place.bendMeshes(1.f);

    auto count = place.instances(1.f).size();
    run(place, {}, 0.5f);
    auto turned = place.instances(1.f).back().transform;
    check(std::abs(degreesBetween(turned, {}) - 0.5f * 180.f / pi) < 0.1f);

    // An empty part is not drawn until it is given a shape.
    place.reshapePart(1, box);
    check(place.instances(1.f).size() == count + 1);
    auto changed = place.bendMeshes(1.f);
    check(changed.contains(place.instances(1.f).back().meshIndex));
    check(place.bendMeshes(1.f).empty());

    // It is on its way for one step.
    place.movePart(1, Frame::at({4.f, 5.f, 0.f}));
    place.step({}, stepSeconds);
    check(std::abs(place.instances(0.f).back().transform.position.x - 3.f) < 1.e-4f);
    check(std::abs(place.instances(0.5f).back().transform.position.x - 3.5f)
          < 1.e-4f);
    place.step({}, stepSeconds);
    check(std::abs(place.instances(0.f).back().transform.position.x - 4.f) < 1.e-4f);
};

auto tPlayListener =test("Play/soundsAreHeardFromThePlayer") = []
{
    auto place = PlayStudyPlace {};
    auto ear = place.listener(1.f);
    auto view = place.cameraView(1.f).frame;

    check(distance(ear.position, place.walker().frame().position) < 1.7f);
    check(distance(ear.position, view.position) > 5.f);
    check(dot(ear.right(), view.right()) > 0.9999f);
};

auto tPlayMapped = test("Play/aMappedJoinIsWalkedThroughUnnoticed") = []
{
    // Two floors far apart whose facing edges are one doorway.
    auto far =
        Frame::fromUpAndForward({40.f, 7.f, 3.f}, {0.f, 0.f, 1.f}, {1.f, 0.f, 0.f});

    auto setup = PlayableSetup {};
    auto near = FloorPatch {};
    near.id = "near";
    near.corners = FloorPatch::rectangle(4.f, 8.f);
    auto beyond = near;
    beyond.id = "far";
    beyond.frame = far;

    setup.network.add(near);
    setup.network.add(beyond);

    // The far floor's start edge is where the near one's end edge is.
    auto mapping = far * Frame::at({0.f, 0.f, 8.f});
    check(setup.network.join({"near", EndEdge}, {"far", StartEdge}, mapping));

    addBox(setup.staticMesh, {}, {1.f, 1.f, 1.f}, {});
    setup.start = {"near", {0.f, 2.f}, {0.f, 1.f}};
    setup.openingCamera.setTarget({0.f, 1.f, -2.f});

    auto place = PlayablePlace {setup};
    auto feet = Vector<Vec3> {};
    auto isEven = true;
    auto last = place.instances(1.f)[0].transform;
    auto lastPatch = place.walker().patchId();

    for (auto step = 0; step < 4 * stepsPerSecond; ++step)
    {
        place.step({{0.f, 1.f}}, stepSeconds);

        // Between two steps everything is on the one side.
        auto body = place.instances(0.f)[0].transform;
        auto drawn = place.instances(1.f)[0].transform;
        isEven &= distance(body.position, drawn.position) < 0.02f;
        isEven &= distance(place.cameraView(0.f).frame.position,
                           place.cameraView(1.f).frame.position)
                  < 0.05f;

        if (place.walker().patchId() != lastPatch)
            check(distance(last.position, drawn.position) > 10.f);

        last = drawn;
        lastPatch = place.walker().patchId();
    }

    check(isEven);
    check(place.walker().patchId() == "far");
    check(dot(place.heading().up, far.up) > 0.999f);

    // No step was lost or doubled on the way through.
    auto footsteps = place.takeSounds().size();
    check(footsteps >= 5 && footsteps <= 9);
};
