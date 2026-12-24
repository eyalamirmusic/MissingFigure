#include "DrawnGround.h"

#include <Fields/PlayableFields.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <iostream>

using namespace nano;
using namespace MissingFigure;

namespace FieldsCrossingChecks
{
using FieldsWalkChecks::DrawnGround;
using Stage = FieldsCrossing::Stage;

constexpr auto playerObject = 900u;

float crossed(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

bool isCrossing(const Vec2& a, const Vec2& b, const Vec2& c, const Vec2& d)
{
    // Lines on from one another along a straight flight are apart all the same.
    auto isApart = [](float from, float to, float start, float end)
    {
        return std::max(from, to) < std::min(start, end)
               || std::max(start, end) < std::min(from, to);
    };

    if (isApart(a.x, b.x, c.x, d.x) || isApart(a.y, b.y, c.y, d.y))
        return false;

    return crossed(b - a, c - a) * crossed(b - a, d - a) <= 0.f
           && crossed(d - c, a - c) * crossed(d - c, b - c) <= 0.f;
}

bool isSimple(const GroundOutline& outline)
{
    auto count = outline.size();

    for (auto a = 0; a < count; ++a)
        for (auto b = a + 2; b < count; ++b)
            if ((b + 1) % count != a
                && isCrossing(outline[a],
                              outline[a + 1],
                              outline[b],
                              outline[(b + 1) % count]))
            {
                std::cout << "of " << count << " corners, " << a << " and " << b
                          << " touch at " << outline[a].x << " " << outline[a].y
                          << " and " << outline[b].x << " " << outline[b].y << "\n";
                return false;
            }

    return count >= 3;
}

bool isInside(const Vector<Vec2>& outline, const Vec2& place)
{
    auto inside = false;

    for (auto index = 0; index < outline.size(); ++index)
    {
        const auto& a = outline[index];
        const auto& b = outline[(index + 1) % outline.size()];

        if ((a.y > place.y) != (b.y > place.y)
            && place.x < a.x + (b.x - a.x) * (place.y - a.y) / (b.y - a.y))
            inside = !inside;
    }

    return inside;
}

struct DrawnBird
{
    Vector<Vec3> places;
    Vector<float> tones;
};

DrawnBird drawnPlayer(const PlayablePlace& place)
{
    for (const auto& instance: place.instances(1.f))
    {
        const auto& mesh = place.meshes().dynamicMeshes[instance.meshIndex];

        if (mesh.vertices.empty() || mesh.vertices[0].objectId != playerObject)
            continue;

        auto result = DrawnBird {};

        for (const auto& vertex: mesh.vertices)
        {
            result.places.add(instance.transform.pointToWorld(vertex.position));
            result.tones.add(vertex.tone);
        }

        return result;
    }

    return {};
}

float angleBetween(const Vec3& a, const Vec3& b)
{
    return std::atan2(length(cross(a, b)), dot(a, b));
}

// Flies as told and watches all that must hold throughout.
class Flown
{
public:
    explicit Flown(int rateToUse, bool isCalm = false)
        : rate(rateToUse)
        , calm(isCalm)
        , place(fieldsPlayableSetup(start()))
    {
        place.setReducedRoll(isCalm);
        lastEye = place.cameraView(1.f).frame;
        lastBody = place.playerFrame();
    }

    static Frame start()
    {
        auto top = fieldsTakeOff();
        return top.movedTo(top.position - top.forward * 5.f);
    }

    void step(const PlayerInput& input)
    {
        auto seconds = 1.f / (float) rate;
        auto wasInAir = place.isInAir();
        place.step(input, seconds);

        auto eye = place.cameraView(1.f).frame;
        auto body = place.playerFrame();

        if (wasInAir || place.isInAir())
        {
            fastestEye = std::max(
                fastestEye, distance(eye.position, lastEye.position) / seconds);
            fastestTurn = std::max(
                fastestTurn, angleBetween(eye.forward, lastEye.forward) / seconds);
            fastestBody = std::max(
                fastestBody, distance(body.position, lastBody.position) / seconds);
            mostRoll = std::max(mostRoll, std::abs(eye.right().y));
        }

        if (place.crossing().stage() == Stage::Crossing)
        {
            fastestCrossingTurn =
                std::max(fastestCrossingTurn,
                         angleBetween(eye.forward, lastEye.forward) / seconds);
            crossingSeconds += seconds;
            lowest = std::min(lowest, body.position.y);

            if (eye.position.y < 0.f)
                eyeUnderground += seconds;
        }

        lastEye = eye;
        lastBody = body;
        checkInks();

        if (auto sky = place.takeEnclosedSky())
        {
            ++reports;
            check(isSimple(sky->outline));
            check(outlineArea(sky->outline) < 0.f);
            enclosed = *sky;
        }
    }

    // What of the bird has light feathers is under the land, or all of it has since it
    // came through there.
    void checkInks()
    {
        auto stage = place.crossing().stage();
        auto isPassing = stage == Stage::Crossing;

        if (!place.isInAir() || (!isPassing && ++sinceChecked < rate / 4))
            return;

        sinceChecked = 0;
        place.bendMeshes(1.f);
        auto bird = drawnPlayer(place);

        if (bird.tones.size() != lastBird.tones.size())
            lastBird = {};

        auto isAllLight = stage == Stage::Light || stage == Stage::Enclosed;

        for (auto index = 0; index < bird.tones.size(); ++index)
        {
            auto& from = lastBird.tones;

            if (from.empty() || std::abs(from[index] - bird.tones[index]) < 0.01f)
                continue;

            // Growing out of the person changes them too.
            if (place.flyingPlayer()->form() < 1.f || !wasGrown)
                continue;

            ++inksChanged;
            inksChangedInSight +=
                !isPassing || bird.places[index].y > FieldsGap::surface + 0.01f
                || !isInside(fieldsGap().hole, levelOf(bird.places[index]));
        }

        if (isAllLight && wasGrown && place.flyingPlayer()->form() >= 1.f)
        {
            auto feathers = 0;

            for (auto tone: bird.tones)
                feathers += tone > 0.9f;

            check(feathers > bird.tones.size() / 2);
        }

        wasGrown = place.flyingPlayer()->form() >= 1.f;
        lastBird = std::move(bird);
    }

    // Until it has landed as often, or the seconds are over.
    bool fly(const Vector<Vector<Vec3>>& flights, float atMost = 240.f)
    {
        auto pilot = FieldsPilot {flights};

        for (auto count = 0; count < (int) (atMost * (float) rate); ++count)
        {
            if (pilot.isDone())
                return true;

            step(pilot.input(place));
        }

        return pilot.isDone();
    }

    void wait(float seconds)
    {
        for (auto count = 0; count < (int) (seconds * (float) rate); ++count)
            step({});
    }

    void report(const char* name) const
    {
        std::cout << name << " at " << rate << (calm ? " Hz, calm: " : " Hz: ")
                  << crossingSeconds << " s across, down to " << lowest
                  << ", camera under for " << eyeUnderground << " s; at most "
                  << fastestBody << " m/s, camera " << fastestEye << " m/s and "
                  << fastestTurn << " rad/s, " << fastestCrossingTurn
                  << " across; rolled " << mostRoll << "; " << inksChanged
                  << " inks changed, " << inksChangedInSight << " in sight; "
                  << reports << " skies, the last of "
                  << -outlineArea(enclosed.outline) << " m2 and "
                  << enclosed.outline.size() << " corners\n";
    }

    int rate;
    bool calm;
    PlayableFields place;
    EnclosedSky enclosed;
    int reports = 0;
    float crossingSeconds = 0.f;
    float lowest = 0.f;
    float eyeUnderground = 0.f;
    float fastestEye = 0.f;
    float fastestTurn = 0.f;
    float fastestCrossingTurn = 0.f;
    float fastestBody = 0.f;
    float mostRoll = 0.f;
    int inksChanged = 0;
    int inksChangedInSight = 0;

private:
    Frame lastEye;
    Frame lastBody;
    DrawnBird lastBird;
    bool wasGrown = false;
    int sinceChecked = 0;
};

void checkContinuous(const Flown& flown)
{
    check(flown.fastestBody < 30.f);
    check(flown.fastestEye < 45.f);
    check(flown.fastestTurn < 2.f);
    check(flown.inksChangedInSight == 0);
}

void checkWhole(int rate, bool isCalm)
{
    auto flown = Flown {rate, isCalm};
    check(flown.fly({fieldsCrossingFlight()}));
    flown.report("whole");
    check(flown.reports == 1);
    check(flown.inksChanged > 1000);
    check(flown.lowest < -4.f);
    check(flown.enclosed.outline.size() > 20);
    check(-outlineArea(flown.enclosed.outline) > 10000.f);
    checkContinuous(flown);

    if (isCalm)
    {
        check(flown.fastestCrossingTurn < FollowCamera::calmTurn);
        check(flown.mostRoll < 0.01f);
    }

    // A person again, who may do it all once more.
    flown.wait(4.f);
    check(flown.place.crossing().stage() == Stage::Dark);
    check(flown.reports == 1);
    check(flown.fly({fieldsCrossingFlight()}));
    check(flown.reports == 2);
    checkContinuous(flown);
}

void checkAbandoned(int rate)
{
    auto whole = fieldsCrossingFlight();
    auto beforeGap = Vector<Vec3> {whole[0], whole[1]};
    auto afterGap = Vector<Vec3> {whole[0], whole[1], whole[2], whole[3], whole[4]};
    auto flown = Flown {rate};

    check(flown.fly({beforeGap}));
    check(flown.crossingSeconds == 0.f);
    flown.wait(4.f);
    check(flown.fly({afterGap}));
    check(flown.crossingSeconds > 5.f);
    check(flown.reports == 0);
    flown.wait(4.f);
    check(flown.place.crossing().stage() == Stage::Dark);
    check(flown.fly({whole}));
    flown.report("abandoned twice");
    check(flown.reports == 1);
    checkContinuous(flown);
}
} // namespace FieldsCrossingChecks

using namespace FieldsCrossingChecks;

auto tCrossingWholeSlow = test("Fields/theJoinedFlightsEncloseASkyAtThirty") = []
{ checkWhole(30, false); };

auto tCrossingWholeFast =
    test("Fields/theJoinedFlightsEncloseASkyAtOneHundredAndFortyFour") = []
{ checkWhole(144, false); };

auto tCrossingCalm = test("Fields/theCrossingIsCalmWithReducedRoll") = []
{ checkWhole(60, true); };

auto tCrossingAbandonedSlow =
    test("Fields/anAbandonedCrossingIsFlownAgainAtThirty") = []
{ checkAbandoned(30); };

auto tCrossingAbandonedFast =
    test("Fields/anAbandonedCrossingIsFlownAgainAtOneHundredAndFortyFour") = []
{ checkAbandoned(144); };

auto tCrossingRetreat = test("Fields/aRetreatUnderTheLandIsBackAtTheRidge") = []
{
    auto flown = Flown {60};
    auto pilot = FieldsPilot {{fieldsCrossingFlight()}};

    for (auto count = 0; count < 120 * 60 && flown.lowest > -3.f; ++count)
        flown.step(pilot.input(flown.place));

    check(flown.lowest <= -3.f);
    flown.place.step({.shouldRetreat = true}, 1.f / 60.f);
    check(!flown.place.isInAir());
    flown.wait(1.f);
    check(flown.place.crossing().stage() == Stage::Dark);
    check(flown.place.flyingPlayer()->inkDivide() == InkDivide {});
};

// Whoever has come through finds only fields there.
auto tCrossingClosed = test("Fields/theGapIsClosedToTheLightBird") = []
{
    auto flown = Flown {60};
    auto whole = fieldsCrossingFlight();
    auto down = fieldsGap().dark.frame.position;
    auto again = Vector<Vec3> {whole[0],
                               whole[1],
                               whole[2],
                               whole[3],
                               {100.f, 38.f, 40.f},
                               {30.f, 38.f, 110.f},
                               {-70.f, 38.f, 70.f},
                               {down.x, 5.f, down.z},
                               {60.f, 45.f, -50.f}};
    auto pilot = FieldsPilot {{again}};
    auto lowestAfter = 1000.f;

    for (auto count = 0; count < 200 * 60 && !pilot.isDone(); ++count)
    {
        flown.step(pilot.input(flown.place));
        auto here = flown.place.playerFrame().position;

        if (flown.place.crossing().stage() == Stage::Light && here.z > -60.f)
            lowestAfter = std::min(lowestAfter, here.y);
    }

    check(pilot.isDone());
    check(flown.place.crossing().openness() == 0.f);
    check(lowestAfter > 20.f);
    check(flown.reports == 0);
};

auto tGapFields = test("Fields/theFieldsRoundTheGapCloseTheLand") = []
{
    const auto& gap = fieldsGap();
    check(gap.around.size() >= 6);

    auto isCovered = [&](const Vec2& place)
    {
        return isInside(gap.dark.outline, place)
               || isInside(gap.light.outline, place)
               || std::any_of(gap.around.begin(),
                              gap.around.end(),
                              [&](const FieldsGap::Opening& field)
                              { return isInside(field.outline, place); });
    };

    auto open = 0;
    auto centre = Vec2 {};

    for (const auto& corner: gap.hole)
        centre += corner * (1.f / (float) gap.hole.size());

    for (auto edge = 0; edge < gap.hole.size(); ++edge)
        for (auto share = 0.f; share < 1.f; share += 0.02f)
        {
            auto next = gap.hole[(edge + 1) % gap.hole.size()];
            auto place = gap.hole[edge] + (next - gap.hole[edge]) * share;
            open += !isCovered(place + (place - centre) * 0.003f);
        }

    std::cout << gap.around.size() << " fields round the gap, " << gap.hole.size()
              << " corners to the hole, " << open << " places open\n";
    check(open == 0);

    // Straight down through either opening there is nothing down to the black.
    auto setup = fieldsPlayableSetup(fieldsArrival());
    auto ground = DrawnGround {setup.staticMesh};

    for (const auto& frame: {gap.dark.frame, gap.light.frame})
    {
        auto under = ground.below(frame.position, 5.f);
        std::cout << "under an opening: " << under << "\n";
        check(under < -10.f);
    }
};

auto tSkyBetween = test("Fields/theSkyBetweenTwoPathsNeverTouchesItself") = []
{
    auto pathOf = [](const Vector<Vec2>& places)
    {
        auto path = SkyPath {};

        for (const auto& place: places)
            path.add(place);

        return path;
    };

    auto out = pathOf({{0.f, 0.f}, {-50.f, 20.f}, {-60.f, 90.f}, {0.f, 120.f}});
    auto plain = skyBetween(out, pathOf({{0.f, 120.f}, {60.f, 80.f}, {40.f, 5.f}}));
    check(isSimple(plain));
    check(plain.size() == 6);
    check(outlineArea(plain) < 0.f);

    // Round a circle on the way out, which is left out.
    auto looped = pathOf({{0.f, 0.f},
                          {-50.f, 20.f},
                          {-80.f, 40.f},
                          {-60.f, 60.f},
                          {-40.f, 0.f},
                          {-60.f, 90.f},
                          {0.f, 120.f}});
    check(isSimple(
        skyBetween(looped, pathOf({{0.f, 120.f}, {60.f, 80.f}, {40.f, 5.f}}))));

    // Back over the way out before the ridge.
    auto early = skyBetween(
        out, pathOf({{0.f, 120.f}, {40.f, 60.f}, {-90.f, 50.f}, {-20.f, -30.f}}));
    check(isSimple(early));
    check(-outlineArea(early) < 6000.f);

    check(skyBetween({}, {}).empty());
};
