#include <DeskPlace/DeskPlacePlace.h>
#include <DeskPlace/DeskSite.h>
#include <DeskPlace/PaperStrip.h>

#include <Desk/DeskPlace.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

using namespace nano;
using namespace MissingFigure;

namespace DeskPlaceChecks
{
// By the second, at any rate.
constexpr auto fastestBody = 2.2f;
constexpr auto fastestCamera = 7.f;
constexpr auto fastestTurn = 240.f;
constexpr auto fastestTilt = 200.f;

float degreesBetween(const Frame& a, const Frame& b)
{
    auto turn = a.rotation().conjugate() * b.rotation();
    return 2.f * std::atan2(length(turn.xyz()), std::abs(turn.w)) * 180.f / pi;
}

struct Watch
{
    Watch(DeskVisit& visitToWatch, int rate)
        : visit(visitToWatch)
        , seconds(1.f / (float) rate)
        , body(visit.visitor().walker().frame())
        , camera(visit.cameraView(1.f).frame)
        , form(visit.visitor().playerForm())
    {
    }

    void step(const PlayerInput& input = {})
    {
        visit.step(input, seconds);
        time += seconds;

        auto bodyNow = visit.visitor().walker().frame();
        auto cameraNow = visit.cameraView(1.f).frame;
        auto formNow = visit.visitor().playerForm();

        auto keep = [&](float& most, float& at, float value)
        {
            if (value > most)
            {
                most = value;
                at = time;
            }
        };

        keep(mostWalked,
             walkedAt,
             distance(bodyNow.position, body.position) / seconds);
        keep(mostTilted,
             tiltedAt,
             length(bodyNow.up - body.up) * 180.f / pi / seconds);
        keep(mostMoved,
             movedAt,
             distance(cameraNow.position, camera.position) / seconds);
        keep(mostTurned, turnedAt, degreesBetween(cameraNow, camera) / seconds);
        mostChanged = std::max(mostChanged, std::abs(formNow - form));

        if (auto room = visit.inhabitants().roomLeft(bodyNow, formNow);
            room < leastRoom)
        {
            leastRoom = room;
            roomAt = time;
        }

        body = bodyNow;
        camera = cameraNow;
        form = formNow;
    }

    void check() const
    {
        nano::check(mostWalked < fastestBody);
        nano::check(mostTilted < fastestTilt);
        nano::check(mostMoved < fastestCamera);
        nano::check(mostTurned < fastestTurn);
        nano::check(mostChanged < 2.f * seconds);
        nano::check(leastRoom > 0.f);
    }

    void print(const char* name) const
    {
        std::printf("  %s %.1f s: body %.2f m/s at %.1f, tilt %.0f deg/s at %.1f, "
                    "camera %.2f m/s at %.1f, %.0f deg/s at %.1f, room %.2f at %.1f, on %s\n",
                    name,
                    time,
                    mostWalked,
                    walkedAt,
                    mostTilted,
                    tiltedAt,
                    mostMoved,
                    movedAt,
                    mostTurned,
                    turnedAt,
                    leastRoom,
                    roomAt,
                    std::string {visit.visitor().walker().patchId()}.c_str());
    }

    DeskVisit& visit;
    float seconds;
    Frame body;
    Frame camera;
    float form = 0.f;

    float time = 0.f;
    float mostWalked = 0.f;
    float walkedAt = 0.f;
    float mostTilted = 0.f;
    float tiltedAt = 0.f;
    float mostMoved = 0.f;
    float movedAt = 0.f;
    float mostTurned = 0.f;
    float turnedAt = 0.f;
    float mostChanged = 0.f;
    float leastRoom = 1.e6f;
    float roomAt = 0.f;
};

bool isAt(const DeskVisit& visit, const DeskSite::Door& door)
{
    const auto& walker = visit.visitor().walker();
    return walker.patchId() == door.patch
           && distance(walker.frame().position, door.frame.position) < 2.f;
}

void walkOutAt(int rate)
{
    // Four and a half minutes, letting others pass.
    constexpr auto longest = 330.f;

    auto visit = DeskVisit {deskPlaceSetup(), deskSite().walkOut};
    auto watch = Watch {visit, rate};
    auto personUntil = 0.f;
    auto lizardFrom = -1.f;
    auto wentBack = false;

    check(watch.form == 0.f);

    while (!visit.isWalkDone() && watch.time < longest)
    {
        watch.step();

        if (watch.form == 0.f)
            personUntil = watch.time;

        if (watch.form == 1.f && lizardFrom < 0.f)
            lizardFrom = watch.time;

        wentBack = wentBack || (lizardFrom >= 0.f && watch.form < 1.f);
    }

    watch.print(("out at " + std::to_string(rate) + " Hz").c_str());
    auto place = siteToDesk(watch.body).position;
    std::printf("  ends at %.2f %.2f %.2f on the desk\n", place.x, place.y, place.z);
    std::printf("  a person for %.1f s, a lizard from %.1f s\n",
                personUntil,
                lizardFrom);

    check(visit.isWalkDone());
    check(personUntil > 3.f);
    check(lizardFrom > personUntil);
    check(!wentBack);
    check(isAt(visit, deskSite().marginDoor));
    watch.check();
}

void walkBackAt(int rate)
{
    const auto& site = deskSite();
    auto setup = deskPlaceSetup();
    const auto& from = site.walkBack[0];
    const auto& patch = site.network.patch(site.network.find(from.patch));
    auto inwards = site.marginDoor.frame.position
                   - site.marginDoor.frame.forward * 5.f;
    auto heading = normalize(patch.closestTo(inwards) - from.position);
    setup.start = {from.patch, from.position, heading};

    auto visit = DeskVisit {setup, site.walkBack};
    auto watch = Watch {visit, rate};
    check(watch.form == 1.f);

    while (!visit.isWalkDone() && watch.time < 90.f)
        watch.step();

    watch.print(("back at " + std::to_string(rate) + " Hz").c_str());
    check(visit.isWalkDone());
    check(watch.form == 0.f);
    check(isAt(visit, site.courtDoor));
    watch.check();
}

// A straight edge of the outline, square to the door and reaching past both sides.
bool hasDoorEdge(const DeskSite::Door& door)
{
    constexpr auto reach = 0.27f;

    const auto& network = deskSite().network;
    const auto& patch = network.patch(network.find(door.patch));

    for (const auto& edge: patch.edges)
    {
        auto axes = patch.axesAt(edge.pointAt(0.f));
        auto last = patch.axesAt(edge.pointAt(edge.length));
        auto from = door.frame.pointToLocal(axes.position);
        auto to = door.frame.pointToLocal(last.position);
        auto outward = axes.right() * edge.outward.x + axes.forward * edge.outward.y;

        if (std::min(from.x, to.x) < -reach && std::max(from.x, to.x) > reach
            && std::abs(from.z) < 1.e-3f && std::abs(to.z) < 1.e-3f
            && dot(outward, door.frame.forward) > 0.9999f && edge.portals.empty())
            return true;
    }

    return false;
}
// Of the animals out of the page, the one nearest to the visitor, or -1.
int nearestAnimal(const DeskVisit& visit)
{
    const auto& company = visit.inhabitants().company();
    auto here = siteToDesk(visit.visitor().walker().frame()).position;
    auto least = 1.e6f;
    auto result = -1;

    for (auto index = 0; index < company.animals().size(); ++index)
    {
        if (company.animals()[index].isFlat())
            continue;

        for (const auto& middle: company.beadsOf(index).middles)
            if (auto away = distance(middle, here); away < least)
            {
                least = away;
                result = index;
            }
    }

    return result;
}

// How far someone who goes against the round has been led back along it.
struct Retreat
{
    // Whoever goes where they wish is not led, though the round may bend away.
    void follow(const Frame& visitor, const Vec3& wish)
    {
        auto step = visitor.position - last;
        auto isLed = dot(step, wish) < 0.7f * length(step);
        last = visitor.position;

        const auto& route = deskCircuit();
        auto now = route.nearestDistance(siteToDesk(visitor).position);
        auto back = std::remainder(now - along, route.length());

        // More than a step is another part of the round, come nearer.
        if (hasBegun && std::abs(back) < 0.2 && (isLed || back < 0.0))
        {
            lost = std::max(lost + back, 0.0);
            most = std::max(most, (float) lost);
        }

        along = now;
        hasBegun = true;
    }

    Vec3 last;
    double along = 0.0;
    double lost = 0.0;
    float most = 0.f;
    bool hasBegun = false;
};

// Between the middles of any two on the round, in desk units.
float leastSpacing(const ReptileCompany& company)
{
    const auto& route = company.route();
    auto least = (float) route.length();

    for (const auto& one: company.animals())
        for (const auto& other: company.animals())
            if (&one != &other && !one.isFlat() && !other.isFlat())
                least = std::min(
                    least, (float) route.onwards(one.distance, other.distance));

    return least;
}

struct Meeting
{
    // Seconds; negative for what never happened.
    float metAt = -1.f;
    float pastAt = -1.f;
    float leastRoom = 1.e6f;

    // In desk units.
    float retreat = 0.f;
    float spacing = 1.e6f;
    bool goesOn = true;
    std::string patch;
};

// Sets out against the round from this far along it, and never lets go of forward.
Meeting meetHeadOn(double along, int rate)
{
    constexpr auto near = 0.8f;
    constexpr auto longest = 60.f;

    // In desk units, from an animal's middle to behind its tail.
    constexpr auto toBehind = 1.9f;

    auto setup = deskPlaceSetup();
    auto round = Walker {setup.network};
    const auto& route = deskCircuit();
    auto from = deskToSite(route.bodyAt(along));
    from.forward = -from.forward;
    auto result = Meeting {};

    if (!round.placeNear(from, 1.5f))
        return result;

    setup.start = round.pose();
    auto visit = DeskVisit {setup};

    if (visit.inhabitants().roomLeft(round.frame(), 1.f) < near)
        return result;

    auto watch = Watch {visit, rate};
    auto retreat = Retreat {};
    auto met = -1;

    while (watch.time < longest && result.pastAt < 0.f)
    {
        watch.step({.move = {0.f, 1.f}});
        auto here = siteToDesk(watch.body);
        const auto& company = visit.inhabitants().company();
        result.spacing = std::min(result.spacing, leastSpacing(company));

        if (met >= 0)
            retreat.follow(watch.body, visit.visitor().heading().forward);

        // Before it goes back, which it does while there is still some way between.
        constexpr auto noticed = 2.6f;

        if (met < 0
            && visit.inhabitants().roomLeft(watch.body, watch.form) < noticed)
        {
            met = nearestAnimal(visit);
            auto animal = route.bodyAt(company.animals()[met].distance);

            if (dot(animal.forward, here.forward) > -0.8f)
                return result;

            result.metAt = watch.time;
            result.patch = visit.visitor().walker().patchId();
        }

        if (met >= 0)
        {
            auto animal = route.bodyAt(company.animals()[met].distance);

            // The camera may have come round, and forward with it.
            auto isClear =
                visit.inhabitants().roomLeft(watch.body, watch.form) > 3.f;

            if (isClear
                || dot(here.position - animal.position, animal.forward) < -toBehind)
                result.pastAt = watch.time;
        }
    }

    result.leastRoom = watch.leastRoom;
    result.retreat = retreat.most;
    return result;
}

// The same without a camera, for one who is put before an animal after the others have
// gone about for this long, and who holds on to the direction they set out in.
Meeting meetOnFoot(DeskAnimals& animals, int met, int rate)
{
    constexpr auto longest = 60.f;
    constexpr auto toBehind = 1.9f;
    constexpr auto speed = 1.4f;
    constexpr auto before = 2.1;

    const auto& route = deskCircuit();
    const auto& reptile = animals.company().animals()[met];
    auto seconds = 1.f / (float) rate;
    auto result = Meeting {};

    auto walker = Walker {deskSite().network};
    auto from = deskToSite(route.bodyAt(reptile.distance + before));
    from.forward = -from.forward;

    if (!walker.placeNear(from, 1.5f)
        || animals.roomLeft(walker.frame(), 1.f) < 0.3f)
        return result;

    auto forward = walker.frame().forward;
    auto retreat = Retreat {};
    result.metAt = 0.f;
    result.patch = walker.patchId();

    for (auto time = 0.f; time < longest && result.pastAt < 0.f; time += seconds)
    {
        auto wish = animals.wayPast(walker.frame(), 1.f, forward);
        auto travel = walker.advance(wish, speed, seconds);
        forward = travel.carried.directionToWorld(forward);
        animals.step(walker.frame(), 1.f, seconds);

        result.leastRoom =
            std::min(result.leastRoom, animals.roomLeft(walker.frame(), 1.f));
        result.spacing = std::min(result.spacing, leastSpacing(animals.company()));
        retreat.follow(walker.frame(), forward);
        result.retreat = retreat.most;

        if (reptile.isFlat())
            return {};

        auto animal = route.bodyAt(reptile.distance);
        auto here = siteToDesk(walker.frame()).position;

        if (dot(here - animal.position, animal.forward) < -toBehind)
            result.pastAt = time;
    }

    // And the animal goes on its way.
    auto left = reptile.distance;
    animals.step(walker.frame(), 1.f, 12.f);
    result.goesOn = reptile.isFlat() || reptile.distance != left;
    return result;
}

void printMeeting(const char* name, double along, const Meeting& meeting)
{
    std::printf("  %s %.1f: met at %.1f s on %s, past at %.1f, room %.2f, "
                "led back %.2f, spacing %.2f%s\n",
                name,
                along,
                meeting.metAt,
                meeting.patch.c_str(),
                meeting.pastAt,
                meeting.leastRoom,
                meeting.retreat,
                meeting.spacing,
                meeting.goesOn ? "" : ", stays");
}

void meetAt(int rate)
{
    const auto animals = DeskAnimals {};
    auto count = 0;
    auto quick = 0;
    auto unresolved = 0;
    auto longest = 0.f;

    auto judge = [&](const Meeting& meeting)
    {
        ++count;
        quick += meeting.pastAt >= 0.f && meeting.pastAt - meeting.metAt < 10.f;
        unresolved += meeting.pastAt < 0.f || !meeting.goesOn;
        check(meeting.leastRoom > 0.1f);

        // The player's own length as a lizard, in desk units.
        constexpr auto bodyLength = 0.38f;
        check(meeting.retreat < bodyLength);

        // As the print sets out, two of them are nearer than they ever are later.
        check(meeting.spacing > 2.85f);
        longest = std::max(longest, meeting.pastAt - meeting.metAt);
    };

    for (const auto& reptile: animals.company().animals())
        for (auto before: {2.1, 2.6, 3.2})
            if (!reptile.isFlat())
                if (auto meeting = meetHeadOn(reptile.distance + before, rate);
                    meeting.metAt >= 0.f)
                {
                    printMeeting("visit", reptile.distance, meeting);
                    judge(meeting);
                }

    for (auto after = 0; after < 120; after += 12)
        for (auto index = 0; index < animals.company().animals().size(); ++index)
        {
            auto others = DeskAnimals {};
            others.step((float) after);
            const auto& reptile = others.company().animals()[index];

            if (reptile.isFlat())
                continue;

            auto along = reptile.distance;

            if (auto meeting = meetOnFoot(others, index, rate); meeting.metAt >= 0.f)
            {
                printMeeting("foot", along, meeting);
                judge(meeting);
            }
        }

    // Where the ground is too narrow the animal goes back until it is not.
    std::printf("  %d meetings, %d quick, %d unresolved, at most %.1f s\n",
                count,
                quick,
                unresolved,
                longest);
    check(quick >= 8);
    check(unresolved == 0);
    check(longest < 16.5f);
}

// How far the front of the book's cover, over the door set out from, is above the top
// of the picture at the least, in halves of its height.
float coverAbove(const CameraView& view, float aspect)
{
    constexpr auto underside = 2.5f;
    constexpr auto front = -0.12f;

    const auto& door = deskSite().courtDoor.frame;
    auto halfHeight = std::tan(view.verticalFov * 0.5f);
    auto least = 1.e6f;

    for (auto side = -5.35f; side < 1.15f; side += 0.05f)
    {
        auto toEdge = door.pointAlong(side, underside, front) - view.frame.position;
        auto ahead = dot(toEdge, view.frame.forward);
        auto across = dot(toEdge, view.frame.right());

        if (ahead > 0.f && std::abs(across) < halfHeight * aspect * ahead)
        {
            auto rise = dot(toEdge, view.frame.up) / ahead;
            least = std::min(least, rise / halfHeight - 1.f);
        }
    }

    return least;
}

void setOutAt(int rate)
{
    auto place = deskplaceNamedViews()[0].open();
    auto seconds = 1.f / (float) rate;
    auto before = place->cameraView(1.f);
    auto mostMoved = 0.f;
    auto mostTurned = 0.f;

    for (auto step = 0; step < 6 * rate; ++step)
    {
        auto input = PlayerInput {};
        input.move.y = step < rate ? 0.f : 1.f;
        place->step(input, seconds);

        auto now = place->cameraView(1.f);
        mostMoved = std::max(
            mostMoved, distance(now.frame.position, before.frame.position) / seconds);
        mostTurned =
            std::max(mostTurned, degreesBetween(now.frame, before.frame) / seconds);
        before = now;
    }

    std::printf("  setting out at %d Hz: %.2f m/s, %.0f deg/s\n",
                rate,
                mostMoved,
                mostTurned);

    check(mostMoved < fastestCamera);
    check(mostTurned < fastestTurn);
}
} // namespace DeskPlaceChecks

using namespace DeskPlaceChecks;

auto tDeskPlaceOpening = test("DeskPlace/opensClearOfTheCover") = []
{
    auto place = deskplaceNamedViews()[0].open();

    for (auto aspect: {4.f / 3.f, 16.f / 9.f, 64.f / 27.f})
    {
        auto above = coverAbove(place->cameraView(1.f), aspect);
        std::printf("  cover %.3f above at %.2f\n", above, aspect);
        check(above > 0.f);
    }
};

auto tDeskPlaceSetOut30 = test("DeskPlace/setsOutAt30") = [] { setOutAt(30); };
auto tDeskPlaceSetOut144 = test("DeskPlace/setsOutAt144") = [] { setOutAt(144); };

auto tDeskPlaceJoined = test("DeskPlace/theGroundIsOne") = []
{
    const auto& network = deskSite().network;

    for (const auto* walk: {&deskSite().walkOut, &deskSite().walkBack})
        for (auto index = 0; index < walk->size(); ++index)
        {
            const auto& stop = (*walk)[index];
            auto patch = network.find(stop.patch);
            check(patch >= 0);
            check(network.patch(patch).isInside(stop.position, 0.02f));

            if (index == 0 || (*walk)[index - 1].patch == stop.patch)
                continue;

            const auto& before = (*walk)[index - 1];
            auto isJoined = network
                                .cross({network.find(before.patch), before.position},
                                       {patch, stop.position})
                                .has_value();

            if (!isJoined)
                std::printf("  %s does not lead to %s\n",
                            before.patch.c_str(),
                            stop.patch.c_str());

            check(isJoined);
        }
};

auto tDeskPlaceDoors = test("DeskPlace/otherPlacesCanJoinOn") = []
{
    check(hasDoorEdge(deskSite().courtDoor));
    check(hasDoorEdge(deskSite().marginDoor));
};

auto tDeskPlaceForm = test("DeskPlace/isALizardAllOverTheDesk") = []
{
    const auto& site = deskSite();
    check(deskForm(site.courtDoor.frame.position) == 0.f);
    check(deskForm(site.marginDoor.frame.position) == 1.f);

    for (const auto& stop: site.walkOut)
        if (!stop.patch.starts_with("passage."))
        {
            auto place = site.network.axesAt(
                {site.network.find(stop.patch), stop.position});
            check(deskForm(place.position) > 0.999f);
        }
};

auto tDeskPlaceOut30 = test("DeskPlace/walksOutAt30") = [] { walkOutAt(30); };
auto tDeskPlaceOut144 = test("DeskPlace/walksOutAt144") = [] { walkOutAt(144); };
auto tDeskPlaceBack30 = test("DeskPlace/walksBackAt30") = [] { walkBackAt(30); };
auto tDeskPlaceBack144 = test("DeskPlace/walksBackAt144") = [] { walkBackAt(144); };

auto tDeskPlaceStrip = test("DeskPlace/paperLiesUnderTheBridges") = []
{
    const auto& network = deskSite().network;
    auto strip = MeshData {};
    addPaperStrip(strip, network, deskSite().walkOut);

    std::printf("  over air:");

    for (const auto& patch: network.patches())
        if (isOverAir(patch))
            std::printf(" %s", patch.id.c_str());

    std::printf("\n");

    // The widest gaps; and none where there is something to stand on.
    for (auto id: {"bridge", "vessel"})
        check(isOverAir(network.patch(network.find(id))));

    for (auto id: {"page", "cover", "set-square", "polyhedron"})
        check(!isOverAir(network.patch(network.find(id))));

    check(!strip.isEmpty());

    for (auto index = 0; index < strip.indices.size(); index += 3)
    {
        const auto& a = strip.vertices[(int) strip.indices[index]];
        const auto& b = strip.vertices[(int) strip.indices[index + 1]];
        const auto& c = strip.vertices[(int) strip.indices[index + 2]];
        auto normal = cross(b.position - a.position, c.position - a.position);
        check(dot(normal, a.normal) > 0.f);
    }
};

auto tDeskPlaceBook =test("DeskPlace/onlyTheSmallBookIsElsewhere") = []
{
    auto moved = Vec3 {1.f, 0.f, -2.f};
    auto printed = buildDeskMesh();
    auto changed = buildDeskMesh({}, moved);
    check(printed.vertices.size() == changed.vertices.size());

    auto others = 0;

    for (auto index = 0; index < printed.vertices.size(); ++index)
    {
        auto by =
            changed.vertices[index].position - printed.vertices[index].position;

        if (length(by) > 1.e-5f)
            check(distance(by, moved) < 1.e-4f);
        else
            ++others;
    }

    check(others > 0 && others < printed.vertices.size());
};

auto tDeskPlaceMeet30 = test("DeskPlace/getsPastWhomItMeetsAt30") = []
{ meetAt(30); };
auto tDeskPlaceMeet144 = test("DeskPlace/getsPastWhomItMeetsAt144") = []
{ meetAt(144); };

// Whoever thinks better of it walks off, until the animal is beside them.
auto tDeskPlaceTurn = test("DeskPlace/canTurnBackFromAMeeting") = []
{
    constexpr auto seconds = 1.f / 60.f;
    constexpr auto resting = 5;
    const auto& route = deskCircuit();

    for (auto turnsAfter: {1.f, 3.f, 5.f})
    {
        auto animals = DeskAnimals {};
        auto walker = Walker {deskSite().network};
        auto alongNow = [&]
        { return route.nearestDistance(siteToDesk(walker.frame()).position); };

        auto met = animals.company().animals()[resting].distance;
        auto from = deskToSite(route.bodyAt(met + 2.1));
        from.forward = -from.forward;
        check(walker.placeNear(from, 1.5f));

        auto go = [&](float duration, double ahead)
        {
            for (auto time = 0.f; time < duration; time += seconds)
            {
                auto to = deskToSite(route.bodyAt(alongNow() + ahead)).position;
                auto wish = normalize(to - walker.frame().position);
                walker.advance(
                    animals.wayPast(walker.frame(), 1.f, wish), 1.4f, seconds);
                animals.step(walker.frame(), 1.f, seconds);
            }
        };

        go(turnsAfter, -0.4);
        auto turnedAt = alongNow();
        go(2.5f, 0.4);
        std::printf("  turns after %.0f s at %.2f, then at %.2f\n",
                    turnsAfter,
                    turnedAt,
                    alongNow());
        check(route.onwards(turnedAt, alongNow()) > 0.4);
        check(route.onwards(turnedAt, alongNow()) < 4.0);
    }
};

// Stands in the way of the animals and lets them come.
auto tDeskPlaceWait = test("DeskPlace/animalsWaitForAVisitor") = []
{
    auto animals = DeskAnimals {};
    const auto& company = animals.company();
    const auto& route = company.route();

    // Where the round is emptiest.
    auto stand = Frame {};
    auto least = 0.f;

    for (auto along = 0.0; along < route.length(); along += 0.25)
    {
        auto place = deskToSite(route.bodyAt(along));

        if (auto room = animals.roomLeft(place, 1.f); room > least)
        {
            least = room;
            stand = place;
        }
    }

    check(least > 0.5f);

    for (auto step = 0; step < 60 * 60; ++step)
    {
        animals.step(stand, 1.f, 1.f / 60.f);
        least = std::min(least, animals.roomLeft(stand, 1.f));
    }

    std::printf("  they come within %.2f m\n", least);
    check(least > 0.1f);
    check(least < 2.f);

    // Held up by nothing else, whoever waited goes on.
    auto after = 1.e6f;

    for (auto step = 0; step < 60 * 20; ++step)
    {
        animals.step(1.f / 60.f);
        after = std::min(after, animals.roomLeft(stand, 1.f));
    }

    check(after < 0.f);
};
