#include "DeskPlacePlace.h"

#include "DeskSite.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
PlayableSetup deskPlaceSetup()
{
    const auto& site = deskSite();

    auto setup = PlayableSetup {};
    setup.network = site.network;
    setup.cameraObstacles = site.obstacles;
    setup.start = site.start;
    setup.playerForms = PlayerForms {.change = &deskForm};

    // From behind the one who sets out, over the flight to the desk. The camera is in
    // the closed book, where that is open for it behind the door.
    auto inwards = site.courtDoor.frame;
    inwards.forward = -inwards.forward;
    setup.openingCamera.setBase(
        inwards.movedTo(inwards.pointAlong(0.f, 1.2f, 1.4f)));
    setup.openingCamera.setYawAndPitch(radians(-6.f), radians(-9.f));
    setup.openingCamera.setDistance(4.5f);

    setup.ambience.room = 0.35f;
    return setup;
}

DeskVisit::DeskVisit(const PlayableSetup& setup,
                     const Vector<RouteStop>& stopsToReach)
    : stops(stopsToReach)
    , player(setup)
{
    if (!stops.empty())
        walk.emplace(stops);

    drawn.staticMesh = deskSite().staticMesh;
    drawn.dynamicMeshes = player.meshes().dynamicMeshes;
    playerMeshes = drawn.dynamicMeshes.size();

    roomMesh = playerMeshes;
    drawn.dynamicMeshes.add(deskSite().room);
    animals.addMeshes(drawn.dynamicMeshes);
    bendMeshes(1.f);
}

void DeskVisit::keepPlaceInWalk()
{
    // More than there are stops in a row on any one patch.
    constexpr auto lookAhead = 12;

    const auto& patch = player.walker().patchId();

    if (stops[stopOnPatch].patch == patch)
        return;

    auto end = std::min(stopOnPatch + lookAhead, stops.size());

    for (auto index = stopOnPatch + 1; index < end; ++index)
        if (stops[index].patch == patch)
        {
            stopOnPatch = index;
            return;
        }
}

void DeskVisit::resumeWalk()
{
    const auto& patch = player.walker().patchId();
    auto first = stopOnPatch;

    // It may have been led on as well as back.
    for (auto away = 0; away < stops.size(); ++away)
    {
        auto isOn = [&](int index)
        { return index >= 0 && index < stops.size() && stops[index].patch == patch; };

        if (isOn(stopOnPatch - away) || isOn(stopOnPatch + away))
        {
            first = isOn(stopOnPatch - away) ? stopOnPatch - away
                                             : stopOnPatch + away;
            break;
        }
    }

    auto left = Vector<RouteStop> {};

    for (auto index = first; index < stops.size(); ++index)
        left.add(stops[index]);

    stopOnPatch = first;
    walk.emplace(left);
}

void DeskVisit::lookAhead(float seconds)
{
    constexpr auto nearEnough = radians(60.f);
    constexpr auto turnSpeed = radians(45.f);

    const auto& view = player.heading();
    auto body = player.walker().frame().forward;
    auto toLeft = std::atan2(-dot(body, view.right()), dot(body, view.forward));

    if (std::abs(toLeft) > nearEnough)
        player.look({std::copysign(turnSpeed * seconds, toLeft), 0.f});
}

Vec2 DeskVisit::guided(float seconds)
{
    constexpr auto patience = 2.f;
    constexpr auto letsPassFor = 9.f;
    constexpr auto near = 0.8f;
    constexpr auto farEnough = 3.f;

    auto body = player.walker().frame();
    auto room = animals.roomLeft(body, player.playerForm());

    if (givingWay > 0.f)
    {
        givingWay -= seconds;

        if (givingWay <= 0.f)
            resumeWalk();

        if (room > farEnough)
            return {};

        auto way = animals.wayFromNearest(body, player.playerForm());
        const auto& view = player.heading();
        return {dot(way, view.right()), dot(way, view.forward)};
    }

    keepPlaceInWalk();

    // Behind one on the same way it only has to follow, and all go the same way where
    // there is no room to step aside.
    auto isInTheWay = room < near && player.walker().patchId() == "page"
                      && !animals.goesAlong(body, player.playerForm());
    heldUp = isInTheWay ? heldUp + seconds : 0.f;

    if (heldUp > patience)
    {
        heldUp = 0.f;
        givingWay = letsPassFor;
    }

    return walk->move(player);
}

void DeskVisit::step(const PlayerInput& input, float seconds)
{
    auto steered = input;
    auto meeting = DeskAnimals::Meeting::GivesWay;

    if (walk && !walk->isDone() && input.move == Vec2 {})
    {
        // guided() gives way in its own manner, and has to find back to its stops.
        meeting = DeskAnimals::Meeting::OnlyStops;
        lookAhead(seconds);
        steered.move = guided(seconds);
    }

    const auto& view = player.heading();
    auto body = player.walker().frame();
    auto wish = view.right() * steered.move.x + view.forward * steered.move.y;
    auto way = animals.wayPast(body, player.playerForm(), wish, meeting);
    auto change = way - wish;

    // What is left alone stays exactly as it was asked for.
    steered.move += {dot(change, view.right()), dot(change, view.forward)};

    pace.step(body, animals.roomLeft(body, player.playerForm()), seconds);
    player.step(steered, seconds * pace.now());
    animals.step(player.walker().frame(), player.playerForm(), seconds);
}

CameraView DeskVisit::cameraView(float blend) const
{
    auto view = player.cameraView(blend);
    view.farPlane = deskFarPlane;
    return view;
}

Vector<MeshInstance> DeskVisit::instances(float blend) const
{
    auto result = player.instances(blend);
    result.add({.meshIndex = roomMesh});
    animals.addInstances(result);
    return result;
}

Vector<int> DeskVisit::bendMeshes(float blend)
{
    auto changed = player.bendMeshes(blend);

    for (auto index: changed)
        drawn.dynamicMeshes[index].vertices =
            player.meshes().dynamicMeshes[index].vertices;

    for (auto index: animals.bend(drawn.dynamicMeshes))
        changed.add(index);

    return changed;
}

Vector<WorldSound> DeskVisit::takeSounds()
{
    auto result = player.takeSounds();
    animals.addSounds(result);
    return result;
}

const Vector<NamedView>& deskplaceNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"desk",
         "Down the book's stair onto the desk of the reptiles, to walk about on",
         []
         {
             // Tilted down where it stands, until the cover of the book it stands in is
             // out of the picture.
             auto setup = deskPlaceSetup();
             auto& camera = setup.openingCamera;
             auto from = camera.toView().frame.position;
             camera.turn(0.f, radians(-5.f));
             camera.setTarget(
                 from + camera.toView().frame.forward * camera.distance());
             return OwningPointer<Place> {new DeskVisit {setup}};
         }},
        {"desk-walk",
         "The same, walked by itself: once round and out along the margin",
         []
         {
             return OwningPointer<Place> {
                 new DeskVisit {deskPlaceSetup(), deskSite().walkOut}};
         }}};

    return views;
}
} // namespace MissingFigure
