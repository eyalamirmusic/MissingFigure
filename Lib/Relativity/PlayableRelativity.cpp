#include "PlayableRelativity.h"

#include "CourtGround.h"
#include "CourtObstacles.h"

#include <Figures/Curves.h>

#include <cassert>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto followFov = radians(45.f);

const RelativityFigure& playersPlace()
{
    return *relativityScene().findFigure("A1");
}

PlayableSetup courtSetup()
{
    const auto& player = playersPlace();
    auto view = courtReferenceView();
    auto stop = courtStop(player.surface, player.frame.position / courtUnit);

    auto setup = PlayableSetup {};
    setup.network = playersGround();
    setup.cameraObstacles = courtObstacles();
    setup.playerLook = player.look;
    setup.start = {stop.patch, stop.position, {0.f, 1.f}};

    // About the player, so that coming closer hardly turns the picture.
    auto focus = dot(player.frame.position - view.frame.position, view.frame.forward);
    setup.openingCamera = orbitFrom(view, player.frame.up, focus);
    setup.ambience.room = 0.45f;
    return setup;
}

// The reference view leans a little, which an orbit cannot.
float openingRoll()
{
    auto view = courtReferenceView().frame;
    auto level = normalize(cross(view.forward, {0.f, 1.f, 0.f}));
    auto tilt = cross(level, view.right());
    return std::atan2(dot(tilt, view.forward), dot(level, view.right()));
}

Vector<RouteStop> downTheStair()
{
    return {courtStop("near.stair", {-7.2f, 0.f, 10.4f}),
            courtStop("court.step", {-9.1f, 0.f, 10.3f})};
}

Vector<RouteStop> joinedTo(Vector<RouteStop> stops, const Vector<RouteStop>& more)
{
    for (const auto& stop: more)
        stops.add(stop);

    return stops;
}
} // namespace

bool CourtExit::contains(const Vec3& feet) const
{
    auto local = frame.pointToLocal(feet);
    constexpr auto below = -0.1f;
    return std::abs(local.x) <= size.x * 0.5f && std::abs(local.z) <= size.z * 0.5f
           && local.y >= below && local.y <= size.y;
}

const Vector<CourtExit>& courtExits()
{
    static const auto exits = []
    {
        auto at = [](const Vec3& study, const Vec3& facing)
        {
            return Frame::fromUpAndForward(
                study * courtUnit, {0.f, 1.f, 0.f}, facing);
        };

        return Vector<CourtExit> {
            {"exit.mill",
             at({-5.f, -9.f, -14.f}, {0.f, 0.f, -1.f}),
             Vec3 {8.4f, 7.f, 4.f} * courtUnit},
            {"exit.book",
             at({-7.6f, 18.25f, 1.1f}, {1.f, 0.f, 0.f}),
             Vec3 {2.2f, 7.f, 1.6f} * courtUnit},
            {"exit.book.door",
             at({11.6f, 18.25f, -3.4f}, {1.f, 0.f, 0.f}),
             Vec3 {3.6f, 7.f, 6.4f} * courtUnit}};
    }();

    return exits;
}

const CourtExit* findCourtExit(std::string_view name)
{
    for (const auto& exit: courtExits())
        if (exit.name == name)
            return &exit;

    return nullptr;
}

const Vector<RouteStop>& walkTo(std::string_view name)
{
    static const auto mill =
        joinedTo(downTheStair(),
                 {courtStop("court.foot", {-9.1f, 0.f, 5.6f}),
                  courtStop("court.foot", {-6.5f, 0.f, 3.f}),
                  courtStop("court.mill", {-5.f, 0.f, -3.f}),
                  courtStop("mill.door", {-4.8f, 0.f, -7.3f}),
                  courtStop("mill.passage", {-5.f, 0.f, -13.f})});

    static const auto garden =
        joinedTo(downTheStair(),
                 {courtStop("court.step", {-9.1f, 0.f, 13.f}),
                  courtStop("court.east", {-9.f, 0.f, 15.f}),
                  courtStop("court.east", {-5.f, 0.f, 17.5f}),
                  courtStop("court.east", {13.f, 0.f, 17.7f}),
                  courtStop("garden.door", {17.5f, 0.f, 17.7f}),
                  courtStop("garden.stair", {28.f, 0.f, 17.5f}),
                  courtStop("garden.landing", {33.4f, 0.f, 16.8f}),
                  courtStop("garden.walk", {33.2f, 0.f, 14.45f}),
                  courtStop("garden.walk", {23.f, 0.f, 14.45f})});

    static const auto book =
        Vector<RouteStop> {courtStop("near.stair", {0.2f, 0.f, 10.8f}),
                           courtStop("near.landing", {2.6f, 0.f, 9.f}),
                           courtStop("middle.stair", {2.6f, 0.f, 3.f}),
                           courtStop("corner.landing", {1.f, 0.f, -2.6f}),
                           courtStop("left.stair", {-6.f, 0.f, -2.4f}),
                           courtStop("left.landing.edge", {-12.2f, 0.f, -2.8f}),
                           courtStop("left.landing", {-14.6f, 0.f, -5.5f}),
                           courtStop("reader.stair", {-12.f, 0.f, -5.6f}),
                           courtStop("reader.gallery", {-6.4f, 0.f, -5.7f}),
                           courtStop("reader.floor", {-6.8f, 0.f, -2.5f}),
                           courtStop("reader.ledge", {-6.9f, 0.f, 0.55f}),
                           courtStop("reader.ledge", {-7.6f, 0.f, 1.1f})};

    static const auto bookDoor = []
    {
        auto stops = Vector<RouteStop> {};

        // Short of the reader's own floor.
        for (const auto& stop: book)
        {
            if (stop.patch == "reader.floor")
                break;

            stops.add(stop);
        }

        return joinedTo(stops,
                        {courtStop("reader.floor", {-5.f, 0.f, -3.4f}),
                         courtStop("reader.threshold", {-2.3f, 0.f, -3.4f}),
                         courtStop("reader.room", {4.f, 0.f, -3.6f}),
                         courtStop("reader.room", {8.7f, 0.f, -3.4f})});
    }();

    if (name == "exit.mill")
        return mill;

    if (name == "exit.book")
        return book;

    return name == "exit.book.door" ? bookDoor : garden;
}

const Vector<RouteStop>& overTheCove()
{
    static const auto stops = joinedTo(
        downTheStair(),
        {courtStop("court.step", {-9.1f, 0.f, 13.f}),
         courtStop("court.east", {-9.f, 0.f, 15.f}),
         courtStop("court.east", {-3.f, 0.f, 18.f}),
         courtStop("court.middle", {0.f, 0.f, 29.f}),
         courtStop("court.south", {4.f, 0.f, 37.f}),
         coveStop(-6.f * courtUnit, 6.f * courtUnit * halfPi * 0.5f),
         courtStop("cloister.wall", {0.f, 5.f, 37.f}),
         courtStop("gallery.steps", {0.f, 13.5f, 37.f}),
         courtStop("gallery.pier", {0.f, 25.f, 37.f}),
         courtStop("gallery.pier", {0.f, 35.2f, 36.6f}),
         courtStop("gallery.stair", {0.f, 35.2f, 33.f}),
         courtStop("gallery.roof", {0.f, 34.7f, 27.f}),
         courtStop("gallery.wall", {0.f, 34.6f, 21.f}),
         courtStop("gallery.descent", {0.f, 34.6f, 16.f}),
         courtStop("top.foot.B", {0.f, 34.4f, 13.5f}),
         courtStop("top.foot.B", {0.f, 32.f, 13.5f}),
         courtStop("top.stair.B.low", {0.f, 31.6f, 10.f}),
         courtStop("top.stair.B", {0.f, 32.f, 5.f})});
    return stops;
}

const Vector<RouteStop>& underTheRightFlight()
{
    static const auto stops = Vector<RouteStop> {
        courtStop("near.stair", {0.2f, 0.f, 10.8f}),
        courtStop("near.landing", {2.6f, 0.f, 9.f}),
        courtStop("near.landing", {7.6f, 0.f, 7.f}),
        courtStop("near.recess", {7.6f, 0.f, 5.2f}),
        {"recess.cove",
         {0.f, courtLayout().recessCove.radius * halfPi * 0.5f}},
        courtStop("right.wall", {7.6f, 3.5f, 0.f}),
        courtStop("right.wall", {6.8f, 7.f, 0.f}),
        courtStop("right.underside", {6.8f, 13.f, 0.f})};
    return stops;
}

const Vector<RouteStop>& toTheTerrace()
{
    static const auto stops = []
    {
        // Not on to the walk's far end.
        auto there = walkTo("garden");
        there.getVector().pop_back();

        return joinedTo(there,
                        {courtStop("garden.walk", {28.f, 0.f, 14.45f}),
                         {"garden.cove",
                          {0.f, courtLayout().gardenCove.radius * halfPi * 0.5f}},
                         courtStop("garden.foot", {26.f, 6.5f, 0.f}),
                         courtStop("garden.ground", {23.6f, 11.f, 0.f}),
                         courtStop("garden.ground", {22.6f, 14.9f, 0.f}),
                         courtStop("garden.ground", {16.f, 14.9f, 0.f}),
                         courtStop("terrace", {12.5f, 14.9f, 0.f}),
                         courtStop("terrace", {11.88f, 14.f, 0.f}),
                         courtStop("terrace", {11.88f, 4.f, 0.f}),
                         courtStop("terrace", {13.f, 2.6f, 0.f})});
    }();

    return stops;
}

PlayableRelativity::PlayableRelativity()
    : PlayablePlace(courtSetup())
    , courtMeshes {relativityScene().staticMesh, {}}
    , opening(playersPlace())
    , body(playersPlace().look)
    , others(courtMeshes.dynamicMeshes)
{
    bodyMesh = courtMeshes.dynamicMeshes.size();
    courtMeshes.dynamicMeshes.add(opening.mesh());

    for (const auto& door: relativityScene().doors)
        addDrawn(door.leaf, door.placement);

    auto frame = walker().frame();
    body.placeAt(frame,
                 Footing {description().network, walker().surfacePoint(), frame});

    current = {opening.description().frame, opening.pose()};
    previous = current;
    drawn = current.pose;
}

void PlayableRelativity::addDrawn(const MeshData& mesh, const Frame& frame)
{
    doors.add({courtMeshes.dynamicMeshes.size(), frame});
    courtMeshes.dynamicMeshes.add(mesh);
}

void PlayableRelativity::walkByItself(const Vector<RouteStop>& stops)
{
    guide.emplace(stops);
}

void PlayableRelativity::step(const PlayerInput& input, float seconds)
{
    auto steered = input;

    if (guide && input.move == Vec2 {})
    {
        steered.move = guide->move(*this);

        // Looks where it goes, once well round a corner.
        auto isAskew = steered.move.y < 0.6f * length(steered.move);
        steered.shouldRecentre = isAskew && !wasAskew;
        wasAskew = steered.shouldRecentre;
    }

    if (steered.move != Vec2 {})
        steered.move = roundPeople(steered.move);

    PlayablePlace::step(steered, seconds);
    followPlayer(seconds);

    others.step(BodyLine::of(walker().frame()), seconds);
    others.addSounds(walker().frame().position, sounds);
}

// What would go into someone goes round them instead.
Vec2 PlayableRelativity::roundPeople(const Vec2& move) const
{
    constexpr auto sidestep = 0.6f;

    auto up = heading().up;
    auto wish = wishDirection(move, heading(), up);
    auto onward = shortOfPeople(wish);
    auto lost = length(wish) - length(onward);

    if (lost > 0.01f)
    {
        auto self = BodyLine::of(walker().frame());
        auto side = normalize(cross(wish, up));
        auto nearest = Vec3 {100.f, 0.f, 0.f};

        for (auto index = 0; index < others.size(); ++index)
        {
            auto way = wayBetween(self, others.body(index));

            if (length(way) < length(nearest))
                nearest = way;
        }

        // To the right if in doubt.
        auto away = dot(nearest, side) > 0.02f ? -1.f : 1.f;
        onward = shortOfPeople(onward + side * (away * lost * sidestep));
    }

    return {dot(onward, heading().right()), dot(onward, heading().forward)};
}

// The wish, as slow as its way brings the player near anyone. Slopes, walls and people
// of another gravity all have a part in that, so it tries where the way leads.
Vec3 PlayableRelativity::shortOfPeople(const Vec3& wish) const
{
    constexpr auto elbowRoom = 0.46f;
    constexpr auto noticedWithin = 1.f;
    constexpr auto probe = 0.05f;

    const auto& network = description().network;
    auto here = walker().surfacePoint();
    auto way = patchDirection(network.axesAt(here), wish);
    auto self = BodyLine::of(walker().frame());
    auto ahead = BodyLine::of(network.walk(here, way, probe).carried
                              * walker().frame());
    auto share = 1.f;

    for (auto index = 0; index < others.size(); ++index)
    {
        auto other = others.body(index);
        auto away = length(wayBetween(self, other));

        if (away >= noticedWithin)
            continue;

        auto closing = (away - length(wayBetween(ahead, other))) / probe;
        auto allowed = clamp01((away - elbowRoom) / (noticedWithin - elbowRoom));
        auto speed = closing * length(wish);

        if (speed > allowed)
            share = std::min(share, allowed / speed);
    }

    return wish * share;
}

void PlayableRelativity::followPlayer(float seconds)
{
    constexpr auto wakingSeconds = 0.7f;

    // Further than any step: the player was put back somewhere.
    constexpr auto jump = 0.3f;

    auto frame = walker().frame();
    auto ground = Footing {description().network, walker().surfacePoint(), frame};
    auto moved = distance(frame.position, body.frame().position);

    if (moved > jump)
        body.placeAt(frame, ground);
    else
        body.advance(frame, seconds, ground);

    if (awake > 0.f || moved > 0.f)
        awake = std::min(awake + seconds / wakingSeconds, 1.f);

    previous = current;

    if (awake == 0.f)
        return;

    current.placement = frame;
    current.pose = awake < 1.f
                       ? interpolate(opening.pose(), body.pose(), ease(awake))
                       : body.pose();

    if (moved > jump)
        previous = current;
}

CameraView PlayableRelativity::cameraView(float blend) const
{
    auto view = PlayablePlace::cameraView(blend);

    // How much of the opening is left in it.
    auto openingFov = description().openingCamera.verticalFov;
    auto amount = (view.verticalFov - followFov) / (openingFov - followFov);
    static const auto roll = openingRoll();

    view.frame = view.frame.turnedAbout(view.frame.forward, roll * clamp01(amount));
    return view;
}

Vector<int> PlayableRelativity::bendMeshes(float blend)
{
    auto changed = others.bend(blend, courtMeshes.dynamicMeshes);
    auto pose = previous.pose == current.pose
                    ? current.pose
                    : interpolate(previous.pose, current.pose, blend);

    if (pose != drawn)
    {
        opening.writeMesh(pose, courtMeshes.dynamicMeshes[bodyMesh]);
        drawn = pose;
        changed.add(bodyMesh);
    }

    return changed;
}

Vector<MeshInstance> PlayableRelativity::instances(float blend) const
{
    auto result = doors;

    // The base leaves the player out when the camera is as good as in their head.
    if (!PlayablePlace::instances(blend).empty())
        result.add({bodyMesh,
                    previous.placement == current.placement
                        ? current.placement
                        : interpolate(previous.placement, current.placement, blend)});

    others.addInstances(blend, result);
    return result;
}

Vector<WorldSound> PlayableRelativity::takeSounds()
{
    auto result = PlayablePlace::takeSounds();

    for (const auto& sound: sounds)
        result.add(sound);

    sounds.clear();
    return result;
}

const CourtExit* PlayableRelativity::exitHere() const
{
    for (const auto& exit: courtExits())
        if (exit.contains(walker().frame().position))
            return &exit;

    return nullptr;
}

OwningPointer<PlayablePlace> makePlayableRelativity()
{
    return OwningPointer<PlayablePlace> {new PlayableRelativity};
}
} // namespace MissingFigure
