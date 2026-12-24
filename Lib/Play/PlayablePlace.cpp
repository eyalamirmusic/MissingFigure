#include "PlayablePlace.h"

#include <Figures/Curves.h>

#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto earHeight = 1.55f;
constexpr auto hearing = 14.f;

// The camera is as good as inside the player. Any farther off it is over a shoulder.
constexpr auto tooNearToDraw = 0.35f;

constexpr auto footVariation = 0.15f;
constexpr auto playerStepGain = 0.8f;
constexpr auto otherStepGain = 0.5f;
constexpr auto fullStepSpeed = 1.2f;

constexpr auto lizardEarHeight = 0.25f;

// Radians a second. No cove a person walks turns this fast.
constexpr auto fastestLean = 3.5f;
} // namespace

OwningPointer<ChangingPlayer>
    PlayablePlace::changingPlayer(PlayableSetup& setup, const WalkingPaces& paces)
{
    if (!setup.playerForms)
        return {};

    auto made =
        OwningPointer<ChangingPlayer> {new ChangingPlayer {setup.network,
                                                           paces,
                                                           setup.start,
                                                           setup.playerLook,
                                                           *setup.playerForms}};

    if (auto& landing = setup.playerForms->landing)
    {
        std::swap(setup.network, landing->network);
        made->prepareLanding(*landing);
        std::swap(setup.network, landing->network);
    }

    return made;
}

OwningPointer<FlyingPlayer>
    PlayablePlace::flyingPlayer(const PlayableSetup& setup,
                                const PlayerOnFoot& onFoot)
{
    if (!setup.wings)
        return {};

    return OwningPointer<FlyingPlayer> {new FlyingPlayer {
        setup.network, *setup.wings, setup.playerLook, onFoot.placement()}};
}

PlayerOnFoot& PlayablePlace::playerOnFoot()
{
    if (changing)
        return *changing;

    return player;
}

float PlayablePlace::distanceToFollow(const PlayableSetup& setup,
                                      const ChangingPlayer* changing)
{
    return changing ? BodyFraming::distanceFor(changing->cameraHints(),
                                               setup.followDistance)
                    : setup.followDistance;
}

PlayablePlace::PlayablePlace(PlayableSetup setupToUse)
    : setup(std::move(setupToUse))
    , paces(setup.network)
    , player(setup.network, paces, setup.start, setup.playerLook)
    , changing(changingPlayer(setup, paces))
    , flying(flyingPlayer(setup, playerOnFoot()))
    , crowd(setup.network, paces, setup.inhabitants)
    , camera(setup.openingCamera,
             setup.cameraObstacles,
             followed(),
             distanceToFollow(setup, changing.get()))
    , placeMeshes {setup.staticMesh, {}}
{
    if (changing)
    {
        framing.emplace(changing->cameraHints());
        changing->addMeshes(placeMeshes.dynamicMeshes);
    }
    else
        drawnPlayer.emplace(player.figure(),
                            setup.playerLook.objectId,
                            placeMeshes.dynamicMeshes);

    if (flying)
        flying->addMesh(placeMeshes.dynamicMeshes);

    for (auto index = 0; index < crowd.size(); ++index)
    {
        // What is carried is outlined apart from who carries it.
        constexpr auto carried = 0x10000u;
        auto objectId = crowd.description(index).look.objectId + carried;

        drawnCrowd.add(
            DrawnFigure {crowd.figure(index), objectId, placeMeshes.dynamicMeshes});
        footfalls.add(0);

        if (const auto& pose = crowd.description(index).heldPose)
            drawnCrowd[index].hold(*pose);
    }

    if (setup.playerPose && drawnPlayer)
        drawnPlayer->hold(*setup.playerPose);

    camera.setOpeningRoll(setup.openingRoll);
    camera.setAutomaticFollow(setup.followsAutomatically);

    for (const auto& part: setup.movingParts)
    {
        drawnParts.add({placeMeshes.dynamicMeshes.size(),
                        part.turnSpeed,
                        part.placement,
                        part.placement,
                        part.placement});
        placeMeshes.dynamicMeshes.add(part.mesh);
    }

    // So that a picture taken before the first step is right.
    bendMeshes(1.f);
}

Frame PlayablePlace::followed() const
{
    auto body = playerFrame();
    return changing ? BodyFraming::seen(leaned(body), changing->cameraHints())
                    : body;
}

Frame PlayablePlace::leaned(const Frame& body) const
{
    return (lean * body.movedTo({})).movedTo(body.position);
}

Travel PlayablePlace::leanBehind(const Travel& travel, float seconds)
{
    auto up = playerFrame().up;
    auto last = travel.mapped.directionToWorld(
        lean.directionToWorld(travel.carried.inverse().directionToWorld(up)));
    auto between = std::atan2(length(cross(last, up)), dot(last, up));
    auto most = fastestLean * seconds;
    auto before = lean;

    if (between <= most)
        lean = {};
    else
    {
        auto axis = normalize(cross(last, up));
        auto reached = Frame {}.turnedAbout(axis, most).directionToWorld(last);
        lean = Frame::fromRotation({}, rotationBetween(up, reached));
    }

    if (before == Frame {} && lean == Frame {})
        return travel;

    auto result = travel;
    result.carried = lean * travel.carried * before.inverse();
    return result;
}

void PlayablePlace::scaleDistance(float factor)
{
    if (framing)
        framing->scaleDistance(camera, factor);
    else
        camera.scaleDistance(factor);
}

void PlayablePlace::setReducedRoll(bool isReduced)
{
    camera.setReducedRoll(isReduced);

    if (flying)
        flying->setCalm(isReduced);
}

CameraView PlayablePlace::cameraView(float blend) const
{
    auto view = camera.view(blend);

    if (auto roll = flying ? flying->cameraLean(blend) : 0.f; roll != 0.f)
        view.frame = view.frame.turnedAbout(view.frame.forward, roll);

    return view;
}

void PlayablePlace::setPlayerForm(std::optional<float> form)
{
    if (changing)
        changing->setForm(form);
}

void PlayablePlace::setLizardScale(float metresPerUnit)
{
    if (changing)
        changing->setLizardScale(metresPerUnit);
}

bool PlayablePlace::changeGround(GroundChange change)
{
    if (isInAir())
        return false;

    auto here = walker().frame();
    std::swap(setup.network, change.network);

    auto hasGround = changing ? changing->hasGround(here) : player.hasGround(here);

    if (!hasGround || !crowd.findGround(change.routes))
    {
        std::swap(setup.network, change.network);
        return false;
    }

    if (!changing)
        player.findGround(here);

    takeOver(std::move(change));
    return true;
}

void PlayablePlace::takeOver(GroundChange change)
{
    paces = WalkingPaces {setup.network};
    setup.cameraObstacles = std::move(change.cameraObstacles);

    if (!flying)
        return;

    setup.wings->airspace = change.airspace;
    setup.wings->takeOffs = std::move(change.takeOffs);
    setup.wings->madeAhead = std::move(change.madeAhead);
    flying->findGround();
}

void PlayablePlace::holdPlayer(PlayerHold holdToUse)
{
    if (changing)
        hold = std::move(holdToUse);
}

bool PlayablePlace::landPlayer(GroundChange change)
{
    if (!changing || isInAir() || (flying && flying->form() > 0.f))
        return false;

    changing->rememberLying();
    std::swap(setup.network, change.network);

    if (!changing->canLand() || !crowd.findGround(change.routes))
    {
        std::swap(setup.network, change.network);
        return false;
    }

    changing->land();
    takeOver(std::move(change));
    return true;
}

void PlayablePlace::movePart(int part, const Frame& placement)
{
    drawnParts[part].next = placement;
}

void PlayablePlace::reshapePart(int part, MeshData mesh)
{
    auto index = drawnParts[part].mesh;
    placeMeshes.dynamicMeshes[index] = std::move(mesh);

    if (!reshaped.contains(index))
        reshaped.add(index);
}

void PlayablePlace::stepParts(float seconds)
{
    for (auto& part: drawnParts)
    {
        part.previous = part.current;
        part.current = part.next;
        part.lastAngle = part.angle;
        part.angle += (double) (part.turnSpeed * seconds);
    }
}

Frame PlayablePlace::DrawnPart::placedAt(float blend) const
{
    auto placement =
        previous == current ? current : interpolate(previous, current, blend);

    if (turnSpeed == 0.f)
        return placement;

    auto turned = lastAngle + (angle - lastAngle) * (double) blend;
    return placement.turnedAbout(placement.right(),
                                 (float) std::remainder(turned, (double) twoPi));
}

bool PlayablePlace::retreatPlayer()
{
    auto& onFoot = playerOnFoot();

    // Out of the air to where it was left.
    if (isInAir())
        onFoot.standStill();
    else if (!onFoot.retreat())
        return false;

    if (flying)
    {
        flying->stopAt(onFoot.placement());
        frameFlight();
    }

    if (drawnPlayer)
        drawnPlayer->jumpTo(player.figure());

    return true;
}

void PlayablePlace::frameFlight()
{
    camera.setStandOff(flying->cameraDistance(), flying->cameraTilt());
}

Travel PlayablePlace::stepPlayer(const PlayerInput& input, float seconds)
{
    if (isInAir())
    {
        hold.reset();
        auto travel = flying->fly(playerOnFoot(), input, seconds);

        if (drawnPlayer)
            drawnPlayer->jumpTo(player.figure());

        return travel;
    }

    if (flying && changing)
        changing->setStaysPerson(flying->form() > 0.f);

    auto move = flying ? flying->walkingMove(input.move) : input.move;
    auto view = heading();
    auto wish = wishDirection(move, view, view.up);
    auto travel = walkPlayer(wish, seconds);

    if (flying)
        flying->walk(playerOnFoot(), travel, wish, input, seconds);

    return travel;
}

Travel PlayablePlace::walkPlayer(const Vec3& wish, float seconds)
{
    if (changing)
        return changing->step(
            wish, crowd.frames(), seconds, std::exchange(hold, std::nullopt));

    auto travel = player.step(wish, crowd.frames(), seconds);
    hasMoved |= travel.distance > 0.f;

    if (hasMoved)
        drawnPlayer->letGo(seconds);

    drawnPlayer->follow(player.figure(), travel.mapped);
    return travel;
}

void PlayablePlace::step(const PlayerInput& input, float seconds)
{
    stepParts(seconds);

    auto isRetreating = input.shouldRetreat && !wasRetreatHeld;
    wasRetreatHeld = input.shouldRetreat;

    if (isRetreating && retreatPlayer())
    {
        lean = {};
        camera.cutTo(followed());
        return;
    }

    auto travel = stepPlayer(input, seconds);

    if (flying)
        frameFlight();

    if (changing)
        travel = leanBehind(travel, seconds);

    if (framing)
        framing->step(camera, changing->cameraHints(), input, seconds);

    camera.expect(walkingOn(travel.distance / seconds));
    camera.step(input, travel, followed(), seconds);
    crowd.step(playerFrame(), seconds);

    for (auto index = 0; index < crowd.size(); ++index)
    {
        if (!crowd.isWaiting(index))
            drawnCrowd[index].letGo(seconds);

        drawnCrowd[index].follow(crowd.figure(index));
    }

    addSounds();
}

Array<Frame, 5> PlayablePlace::walkingOn(float speed) const
{
    const auto& from = walker().surfacePoint();
    auto seen = followed();
    auto way = patchDirection(setup.network.axesAt(from), seen.forward);
    auto result = Array<Frame, 5> {};

    if (isInAir())
    {
        for (auto moment = 0; moment < result.size(); ++moment)
            result[moment] = seen.movedTo(
                seen.position
                + flying->velocity()
                      * FollowCamera::aheadSeconds[(std::size_t) moment]);

        return result;
    }

    if (changing && changing->isBackingUp())
        way = way * -1.f;

    for (auto moment = 0; moment < result.size(); ++moment)
    {
        auto metres = speed * FollowCamera::aheadSeconds[(std::size_t) moment];
        result[moment] = seen;

        if (metres <= 0.f || (changing && changing->isAwayFromWalker()))
            continue;

        // As it lies from here, whatever join is gone through.
        auto travel = setup.network.walk(from, way, metres);
        result[moment] = travel.mapped.inverse() * travel.carried * seen;
    }

    return result;
}

Frame PlayablePlace::listener(float blend) const
{
    // Left and right are the picture's, near and far the player's.
    auto body = playerFrame();
    auto height = mix(earHeight, lizardEarHeight, playerForm());
    return cameraView(blend).frame.movedTo(body.position + body.up * height);
}

Vector<int> PlayablePlace::bendMeshes(float blend)
{
    auto changed = std::exchange(reshaped, {});

    auto bend = [&](DrawnFigure& drawn, const Figure& figure)
    {
        if (drawn.bend(figure, blend, placeMeshes.dynamicMeshes))
            changed.add(drawn.bodyMesh());
    };

    if (flying && flying->isSeen(blend))
        changed.add(flying->bend(blend, placeMeshes.dynamicMeshes));
    else if (drawnPlayer)
        bend(*drawnPlayer, player.figure());
    else if (auto bent = changing->bend(blend, placeMeshes.dynamicMeshes); bent >= 0)
        changed.add(bent);

    for (auto index = 0; index < crowd.size(); ++index)
        bend(drawnCrowd[index], crowd.figure(index));

    return changed;
}

bool PlayablePlace::isPlayerDrawn(float blend) const
{
    return camera.arm(blend) >= tooNearToDraw;
}

Vector<MeshInstance> PlayablePlace::instances(float blend) const
{
    auto result = Vector<MeshInstance> {};

    if (isPlayerDrawn(blend))
    {
        if (flying && flying->isSeen(blend))
            result.add(flying->instance(blend));
        else if (drawnPlayer)
            drawnPlayer->addInstances(blend, result);
        else
            changing->addInstances(result);
    }

    for (const auto& drawn: drawnCrowd)
        drawn.addInstances(blend, result);

    for (const auto& part: drawnParts)
        if (!placeMeshes.dynamicMeshes[part.mesh].isEmpty())
            result.add({part.mesh, part.placedAt(blend)});

    return result;
}

void PlayablePlace::addPlayerSteps()
{
    if (flying && flying->hasLanded())
        addSound(setup.footstep, playerFrame().position, playerStepGain, 0.f);

    if (flying && flying->hasBeatenWings())
        addSound(Audio::SoundKind::WingBeat,
                 playerFrame().pointAlong(0.f, earHeight, 0.f),
                 mix(0.3f, 0.9f, flying->wingEffort()),
                 0.f);

    if (isInAir())
        return;

    if (!changing)
    {
        addFootsteps(player.figure(), playerStepGain, 0.f);
        return;
    }

    auto solid = 1.f - changing->body().flatness();

    for (const auto& plant: changing->body().footPlants())
    {
        auto side = plant.limb == LizardLimb::LeftFore
                            || plant.limb == LizardLimb::LeftHind
                        ? -1.f
                        : 1.f;
        addSound(plant.isShoe ? setup.footstep : Audio::SoundKind::LizardFoot,
                 plant.position,
                 playerStepGain * plant.strength * solid,
                 footVariation * side);
    }
}

void PlayablePlace::addSounds()
{
    addPlayerSteps();

    auto ear = playerFrame().position;

    for (auto index = 0; index < crowd.size(); ++index)
    {
        const auto& figure = crowd.figure(index);

        if (crowd.isWaiting(index))
            continue;

        // Before the distance, so that what is heard does not depend on it.
        auto stepsBefore = footfalls[index];
        footfalls[index] += figure.footPlants().size();

        if (distance(figure.frame().position, ear) > hearing)
            continue;

        // Everyone a little higher or lower than the next.
        auto pitch = 0.1f * (float) (index % 5 - 2);
        addFootsteps(figure, otherStepGain, pitch);

        auto hasRattled = stepsBefore / 3 != footfalls[index] / 3;

        if (figure.activity() == Activity::CarryTray && hasRattled)
            addSound(Audio::SoundKind::CrockeryClink,
                     (figure.frame() * figure.propFrame()).position,
                     0.3f,
                     pitch);
    }

    for (const auto& sound: crowd.tableSounds())
    {
        const auto& figure = crowd.figure(sound.person);
        auto table = figure.frame().pointAlong(
            0.f, crowd.description(sound.person).furniture.tableHeight, 0.35f);

        if (distance(table, ear) > hearing)
            continue;

        addSound(sound.isGlass ? Audio::SoundKind::CrockeryClink
                               : Audio::SoundKind::Cutlery,
                 table,
                 0.45f,
                 0.1f * (float) (sound.person % 5 - 2));
    }
}

void PlayablePlace::addFootsteps(const Figure& figure, float gain, float pitch)
{
    for (const auto& plant: figure.footPlants())
        addSound(setup.footstep,
                 plant.position,
                 gain * mix(0.4f, 1.f, clamp01(plant.speed / fullStepSpeed)),
                 pitch + footVariation * signOf(plant.foot));
}

void PlayablePlace::addSound(Audio::SoundKind kind,
                             const Vec3& position,
                             float gain,
                             float variation)
{
    sounds.add(
        {.kind = kind, .position = position, .gain = gain, .variation = variation});
}

Vector<WorldSound> PlayablePlace::takeSounds()
{
    return std::exchange(sounds, {});
}
} // namespace MissingFigure
