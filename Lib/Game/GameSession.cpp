#include "GameSession.h"

#include "CanalScene.h"
#include "CourtScene.h"
#include "FieldsScene.h"

#include <Figures/Curves.h>
#include <Forms/LizardPlayer.h>

#include <eacp/Core/Utils/Logging.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
// Metres either side of the vestibule's middle: where the ground becomes both halves
// of it, and where it is one place's again.
constexpr auto middleBegins = 0.7f;
constexpr auto middleEnds = 0.9f;

// How far past the middle the camera is when the other place is shown.
constexpr auto pastMiddle = 0.15f;

// Metres along the vestibule's turn over which a place's light becomes the passage's.
constexpr auto ownLight = 0.7f;
constexpr auto passageLight = 1.7f;

LoadedJourney openJourney(const GameOptions& options, const WorldGraph& graph)
{
    if (!options.save || options.isNewGame)
        return {.journey = Journey {graph},
                .result = JourneyLoad::Fresh,
                .setAside = {}};

    auto loaded = loadJourney(*options.save, graph);

    if (!loaded.setAside.empty())
        eacp::LOG("The saved journey was set aside as ", loaded.setAside.str());

    if (!loaded.canSave())
        eacp::LOG(
            "The saved journey cannot be read or moved; this one is not saved");

    return loaded;
}

std::optional<eacp::FilePath> savePathFor(const GameOptions& options,
                                          const LoadedJourney& loaded)
{
    return loaded.canSave() ? options.save : std::nullopt;
}

// What the camera wants of someone this far a lizard.
CameraHints hintsFor(const PlayerForms& forms, float form)
{
    auto person = CameraHints {};
    auto lizard = LizardPlayer::hintsFor(forms.lizardScale, 0.f);
    return {.focusHeight = mix(person.focusHeight, lizard.focusHeight, form),
            .distance = mix(person.distance, lizard.distance, form),
            .pitch = mix(person.pitch, lizard.pitch, form)};
}

// Behind someone who has just come in.
OrbitCamera cameraBehind(const Frame& walker,
                         const std::optional<PlayerForms>& forms)
{
    auto body = walker;
    auto distance = PlayableSetup {}.followDistance;
    auto form = forms ? forms->change(walker.position) : 0.f;

    if (form > 0.f)
    {
        auto hints = hintsFor(*forms, form);
        body = BodyFraming::seen(walker, hints);
        distance = BodyFraming::distanceFor(hints, distance);
    }

    auto camera = OrbitCamera {};
    camera.setBase(
        body.movedTo(body.pointAlong(0.f, FollowCamera::focusHeight, 0.f)));
    camera.setYawAndPitch(0.f, FollowCamera::followPitch);
    camera.setDistance(distance);
    return camera;
}

// The wish, as slow as its way brings the walker near anyone. Slopes, walls and people
// of another gravity all have a part in that, so it tries where the way leads.
Vec3 shortOfPeople(const Vec3& wish,
                   const SurfaceNetwork& ground,
                   const Walker& walker,
                   const Vector<BodyLine>& people)
{
    constexpr auto elbowRoom = 0.46f;
    constexpr auto noticedWithin = 1.f;
    constexpr auto probe = 0.05f;

    auto here = walker.surfacePoint();
    auto way = patchDirection(ground.axesAt(here), wish);
    auto self = BodyLine::of(walker.frame());
    auto ahead =
        BodyLine::of(ground.walk(here, way, probe).carried * walker.frame());
    auto share = 1.f;

    for (const auto& other: people)
    {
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
} // namespace

eacp::FilePath defaultSavePath()
{
    return eacp::FilePath::appSupportDirectory("Eyal Amir", "The Missing Figure")
           / "journey.json";
}

GameSession::GameSession(const GameOptions& options, const GameWorld& world)
    : GameSession(options, world, openJourney(options, *world.graph))
{
}

GameSession::GameSession(const GameOptions& options,
                         const GameWorld& world,
                         const LoadedJourney& loaded)
    : story(loaded.journey)
    , keeper(savePathFor(options, loaded))
{
    openScenes(world);

    auto pose = story.record().stand.pose;
    auto place = story.place();
    auto isNowhere = sceneNamed(place.scene) < 0;
    auto isOpening =
        world.beginsInThePrint
        && (pose.patch.empty() || pose == CourtOpening::start() || isNowhere);

    if (isOpening || isNowhere)
        place = story.graph().start();

    if (isOpening)
        pose = CourtOpening::start();

    heldForm = story.record().stand.form == PlayerForm::Person ? 0.f : 1.f;

    standing = sceneNamed(place.scene);

    if (auto resumed = scenes[standing]->resumedAt(pose))
        pose = *resumed;
    else
        pose = scenes[standing]->arrivalAt(place.anchor);

    placePlayer(pose, isOpening);
    keeper.changed(story, loaded.result == JourneyLoad::Newer);
}

GameSession::~GameSession()
{
    save();
}

int GameSession::sceneNamed(std::string_view name) const
{
    return scenes.getIndexIf([&](const auto& scene)
                             { return scene->name() == name; });
}

int GameSession::addScene(const GameWorld& world, const std::string& name)
{
    if (auto index = sceneNamed(name); index >= 0)
        return index;

    auto scene = world.openScene(name, story);

    if (!scene)
        return -1;

    if (auto* found = dynamic_cast<CanalScene*>(&*scene))
        canal = found;

    if (auto* found = dynamic_cast<FieldsScene*>(&*scene))
        fields = found;

    forms.add(scene->playerForm());
    flatnesses.add(scene->playerFlatness());
    scenes.add(std::move(scene));
    return scenes.size() - 1;
}

// Every place that can be walked to is made before the first step.
void GameSession::openScenes(const GameWorld& world)
{
    for (const auto& crossing: world.crossings)
    {
        if (!crossing.isActive)
            continue;

        auto near = addScene(world, crossing.from.scene);
        auto far = addScene(world, crossing.to.scene);

        if (near < 0 || far < 0 || !scenes[near]->hasVestibule(crossing.path)
            || !scenes[far]->hasVestibule(crossing.path))
        {
            eacp::LOG("The crossing ", crossing.path, " has no door at one end");
            continue;
        }

        seams.add({crossing, {near, far}});
    }
}

void GameSession::standOn(std::string_view patch)
{
    seam = -1;

    if (!Vestibule::isInside(patch))
        return;

    for (auto index = 0; index < seams.size(); ++index)
    {
        for (auto end: {Vestibule::End::Near, Vestibule::End::Far})
        {
            if (!seams[index].crossing.vestibule.isAt(end, patch))
                continue;

            seam = index;
            standing = seams[index].sceneAt(end);
            return;
        }
    }
}

Vestibule::End GameSession::endOf(int scene) const
{
    return seams[seam].sceneAt(Vestibule::End::Near) == scene ? Vestibule::End::Near
                                                              : Vestibule::End::Far;
}

int GameSession::otherScene() const
{
    return seams[seam].sceneAt(endOf(standing) == Vestibule::End::Near
                                   ? Vestibule::End::Far
                                   : Vestibule::End::Near);
}

const Frame& GameSession::passageIn(int scene) const
{
    return scenes[scene]->vestibule(seams[seam].crossing.path);
}

Frame GameSession::between(int fromScene, int toScene) const
{
    return passageIn(toScene) * passageIn(fromScene).inverse();
}

GroundChange GameSession::middleOfSeam() const
{
    auto near = seams[seam].sceneAt(Vestibule::End::Near);
    auto far = seams[seam].sceneAt(Vestibule::End::Far);
    const auto& vestibule = seams[seam].crossing.vestibule;

    auto result = GroundChange {};
    result.network = vestibule.middleGround(scenes[near]->ground(),
                                            passageIn(near),
                                            scenes[far]->ground(),
                                            passageIn(far));
    vestibule.addObstacles(result.cameraObstacles, passageIn(near));
    vestibule.addObstacles(result.cameraObstacles, passageIn(far));
    return result;
}

GroundChange GameSession::groundOfScene(int scene) const
{
    auto result = GroundChange {.network = scenes[scene]->ground(),
                                .cameraObstacles = scenes[scene]->obstacles(),
                                .routes = {}};

    if (auto wings = scenes[scene]->playerWings())
    {
        result.airspace = wings->airspace;
        result.takeOffs = std::move(wings->takeOffs);
        result.madeAhead = std::move(wings->madeAhead);
    }

    return result;
}

std::optional<PlayerWings> GameSession::playerWings() const
{
    if (auto wings = scene().playerWings())
        return wings;

    for (const auto& each: scenes)
    {
        if (auto wings = each->playerWings())
        {
            wings->takeOffs.clear();
            return wings;
        }
    }

    return std::nullopt;
}

std::optional<PlayerForms> GameSession::playerForms(const Vec3& start)
{
    auto isGiven = [](const GroundField& field) { return (bool) field; };

    if (std::none_of(forms.begin(), forms.end(), isGiven))
        return std::nullopt;

    auto result = PlayerForms {};
    result.change = [this](const Vec3& ground) { return formAt(ground); };
    result.lizardScale = scene().lizardScaleAt(start);
    result.otherLizardScales.add(PlayerForms::usualLizardScale);

    for (const auto& each: scenes)
        for (auto scale: each->otherLizardScales())
            result.otherLizardScales.add(scale);

    if (std::any_of(flatnesses.begin(), flatnesses.end(), isGiven))
        result.flatness = [this](const Vec3& ground) { return flatnessAt(ground); };

    if (canal)
        result.landing = canal->playerLanding();

    return result;
}

float GameSession::formAt(const Vec3& ground) const
{
    const auto& form = forms[standing];
    return form && !isInVestibule() ? clamp01(form(ground)) : heldForm;
}

float GameSession::flatnessAt(const Vec3& ground) const
{
    const auto& flatness = flatnesses[standing];
    return flatness && !isInVestibule() ? clamp01(flatness(ground)) : 0.f;
}

void GameSession::matchForm()
{
    auto isGrounds = !isInVestibule() && forms[standing];

    if (isGrounds == isFormGrounds)
        return;

    isFormGrounds = isGrounds;

    if (isGrounds)
    {
        traveller->setPlayerForm(std::nullopt);
        return;
    }

    heldForm = traveller->playerForm();
    traveller->setPlayerForm(heldForm);
}

void GameSession::matchLizardScale()
{
    if (!isInVestibule())
        traveller->setLizardScale(
            scene().lizardScaleAt(traveller->walker().frame().position));
}

PlayerForm GameSession::formToSave() const
{
    if (traveller->playerForm() < 0.5f)
        return PlayerForm::Person;

    return traveller->changingBody()->flatness() > 0.5f ? PlayerForm::Ink
                                                        : PlayerForm::Lizard;
}

void GameSession::placePlayer(const WalkerPose& pose, bool isOpening)
{
    standOn(pose.patch);

    auto setup = PlayableSetup {};
    setup.network = scene().ground();
    setup.cameraObstacles = scene().obstacles();
    setup.playerLook = CourtOpening::playerLook();
    setup.start = pose;

    auto walker = Walker {setup.network};
    walker.place(pose);
    setup.playerForms = playerForms(walker.frame().position);
    setup.wings = playerWings();
    setup.openingCamera = isOpening
                              ? CourtOpening::camera()
                              : cameraBehind(walker.frame(), setup.playerForms);

    traveller.reset(new PlayablePlace {std::move(setup)});
    shown = standing;
    groundOf = standing;

    if (isOpening)
        opening = std::make_unique<CourtOpening>(*scenes[standing]);

    for (auto& each: scenes)
    {
        auto& meshes = each->meshes().dynamicMeshes;
        playerMeshes.add(meshes.size());

        for (const auto& mesh: traveller->meshes().dynamicMeshes)
            meshes.add(mesh);
    }

    followCrossing();
    bendMeshes(1.f);
}

void GameSession::step(const PlayerInput& input, float seconds)
{
    if (isPaused())
        return;

    auto steered = input;
    steered.shouldRetreat |= std::exchange(isReturning, false);

    // Nobody is met in the air, where walker() is still on the ground.
    if (steered.move != Vec2 {} && !traveller->isInAir())
        steered.move = pastAnimals(roundPeople(steered.move));

    auto pace = isInVestibule() ? 1.f : scene().playerPace();
    stepPuzzle(steered, seconds * pace);
    scenes[standing]->lead(*traveller, steered, seconds * pace);
    traveller->step(steered, seconds * pace);
    followPuzzle();
    followStream();

    for (auto sound: traveller->takeSounds())
    {
        if (sound.kind == Audio::SoundKind::FootstepStone && !isInVestibule())
            sound.kind = scene().footstep();

        sounds.add(sound);
    }

    if (opening)
        opening->step(
            traveller->description().network, traveller->walker(), seconds);

    followCrossing();

    auto player = traveller->playerFrame();
    scenes[standing]->watchFrom(traveller->cameraView(1.f).frame.position);
    scenes[standing]->step(player, seconds);
    scenes[standing]->addSounds(player.position, sounds);

    // So that what is behind the other door is under way when it comes into view.
    if (isInVestibule())
    {
        auto other = otherScene();
        auto there = between(standing, other) * player;
        auto unheard = Vector<WorldSound> {};
        scenes[other]->step(there, seconds);
        scenes[other]->addSounds(there.position, unheard);
    }

    recordBird();
    recordStand();
    keeper.poll();
}

// What would go into someone goes round them instead.
Vec2 GameSession::roundPeople(const Vec2& move) const
{
    constexpr auto sidestep = 0.6f;

    const auto& heading = traveller->heading();
    const auto& ground = traveller->description().network;
    const auto& walker = traveller->walker();
    auto people = scene().people();
    auto wish = wishDirection(move, heading, heading.up);
    auto onward = shortOfPeople(wish, ground, walker, people);
    auto lost = length(wish) - length(onward);

    if (lost <= 0.01f)
        return move;

    auto self = BodyLine::of(walker.frame());
    auto side = normalize(cross(wish, heading.up));
    auto nearest = Vec3 {100.f, 0.f, 0.f};

    for (const auto& other: people)
    {
        auto way = wayBetween(self, other);

        if (length(way) < length(nearest))
            nearest = way;
    }

    // To the right if in doubt.
    auto away = dot(nearest, side) > 0.02f ? -1.f : 1.f;
    onward = shortOfPeople(
        onward + side * (away * lost * sidestep), ground, walker, people);
    return {dot(onward, heading.right()), dot(onward, heading.forward)};
}

Vec2 GameSession::pastAnimals(const Vec2& move) const
{
    const auto& heading = traveller->heading();
    auto wish = heading.right() * move.x + heading.forward * move.y;
    auto change = scene().wayPast(traveller->walker().frame(), wish) - wish;

    // What is left alone stays exactly as it was asked for.
    return move + Vec2 {dot(change, heading.right()), dot(change, heading.forward)};
}

void GameSession::followCrossing()
{
    standOn(traveller->walker().patchId());
    matchForm();
    matchLizardScale();

    if (!isInVestibule())
    {
        shown = standing;
        matchGround();
        return;
    }

    // By the camera, which may look back long after the player is through.
    auto camera = traveller->cameraView(1.f).frame.position;
    auto left = Vestibule::leftOf(passageIn(standing), camera);

    if (left > Vestibule::middle + pastMiddle)
        shown = seams[seam].sceneAt(Vestibule::End::Far);
    else if (left < Vestibule::middle - pastMiddle)
        shown = seams[seam].sceneAt(Vestibule::End::Near);

    matchGround();
}

// The two halves are joined on a ground of their own, so that nothing of either place
// is in the way of what is seen and walked on in the other's coordinates.
void GameSession::matchGround()
{
    auto wanted = standing;

    if (isInVestibule())
    {
        auto feet = traveller->walker().frame().position;
        auto left = Vestibule::leftOf(passageIn(standing), feet);
        auto within = groundOf < 0 ? middleEnds : middleBegins;

        if (std::abs(left - Vestibule::middle) < within)
            wanted = -1;
    }

    if (wanted == groundOf && !isSpanWaiting && !isStreamWaiting)
        return;

    // It would be refused, after copying all of it.
    if (traveller->isInAir())
        return;

    auto change = wanted < 0 ? middleOfSeam() : groundOfScene(wanted);

    if (traveller->changeGround(std::move(change)))
    {
        groundOf = wanted;
        isSpanWaiting = false;
        isStreamWaiting = false;
    }
}

const CanalPuzzle* GameSession::missingSpan() const
{
    return canal ? std::as_const(*canal).puzzle() : nullptr;
}

bool GameSession::isInCanal() const
{
    return canal && &scene() == canal && !isInVestibule();
}

bool GameSession::isOnPanel() const
{
    return isInCanal() && traveller->walker().patchId().starts_with("panel.");
}

void GameSession::stepPuzzle(const PlayerInput& input, float seconds)
{
    if (isInCanal() && canal->puzzle())
        canal->puzzle()->step(*traveller, input, seconds);
}

void GameSession::followPuzzle()
{
    const auto* puzzle = missingSpan();

    if (!puzzle)
        return;

    if (puzzle->isCarrying())
    {
        // The press cannot be undone, so leaving in the middle of the fold comes back
        // to a finished stair.
        if (puzzle->save().isBuilt && !story.hasChange(spanBuiltChange)
            && story.record().span.state != SpanState::Folding)
        {
            story.recordSpan({SpanState::Folding, puzzle->fold(1.f)});
            keeper.changed(story, true);
        }

        return;
    }

    if (puzzle->isBuilt() && !story.hasChange(spanBuiltChange))
        recordSpan({SpanState::Built, 1.f});

    // Again and again until nobody is in the way.
    if (story.hasChange(spanBuiltChange))
        openSpan();
}

void GameSession::openSpan()
{
    if (!canal || canal->ground().find("span.stair") >= 0 || !canal->finishSpan())
        return;

    // Whoever rode the panel stands on the new ground already.
    isSpanWaiting = groundOf >= 0 && scenes[groundOf].get() == canal
                    && traveller->description().network.find("span.stair") < 0;

    auto* puzzle = canal->puzzle();

    if (!puzzle || puzzle->isBuilt())
        return;

    puzzle->finish(*traveller);

    // Which gave the player back to the ground, wherever they are.
    if (!isFormGrounds)
        traveller->setPlayerForm(heldForm);
}

void GameSession::recordBird()
{
    if (canal && canal->hasBirdFlown() && story.commit(birdFlownChange))
        keeper.changed(story, true);
}

void GameSession::followStream()
{
    if (!fields)
        return;

    if (auto sky = fields->takeEnclosedSky(); sky && story.commit(streamRisenChange))
    {
        fields->beginStream(*sky);
        keeper.changed(story, true);
    }

    // On the way through the passage the grounds are exchanged anyway.
    if (groundOf >= 0 && scenes[groundOf].get() == fields
        && scenes[standing].get() == fields)
        isStreamWaiting |= fields->changeGroundFor(*traveller);
}

void GameSession::recordStand()
{
    // A flight is not saved: a game left during one comes back to where it began, on
    // the last ground stood on, and from there it can be flown again.
    if (traveller->isInAir())
        return;

    // The panel takes them along, and is gone when it lets go.
    if (const auto* puzzle = missingSpan(); puzzle && puzzle->isCarrying())
        return;

    const auto& walker = traveller->walker();
    auto pose = walker.pose();
    const auto* place = story.graph().placeOfPatch(scene().name(), pose.patch);

    if (place == nullptr)
        return;

    // Either is another print of the map.
    auto form = formToSave();
    auto hasMoved =
        place->id != story.record().stand.place || form != story.record().stand.form;
    auto isSafe = walker.safePose() == pose && !isOnPanel();
    auto isNew = story.stand({place->id, pose, form}, isSafe);

    if (hasMoved || isNew)
        keeper.changed(story, isNew);
}

void GameSession::recordSpan(const SpanSave& span)
{
    if (story.recordSpan(span))
        keeper.changed(story, true);

    // While the panel has the player it has to finish first.
    const auto* puzzle = missingSpan();
    auto isCarrying = puzzle && puzzle->isCarrying();

    if (story.hasChange(spanBuiltChange) && !isCarrying)
        openSpan();
}

bool GameSession::save()
{
    return keeper.saveNow(story);
}

void GameSession::look(const Vec2& turnBy)
{
    if (!isPaused())
        traveller->look(turnBy);
}

void GameSession::scaleDistance(float factor)
{
    if (!isPaused())
        traveller->scaleDistance(factor);
}

void GameSession::setReducedRoll(bool isReduced)
{
    traveller->setReducedRoll(isReduced);

    if (auto* puzzle = canal ? canal->puzzle() : nullptr)
        puzzle->setReducedMotion(isReduced);
}

Frame GameSession::toShown() const
{
    if (shown == standing)
        return {};

    return between(standing, shown);
}

CameraView GameSession::cameraView(float blend) const
{
    if (mapCamera)
    {
        auto view = mapCamera->viewAt(mapProgress);

        if (isSheetShown())
            view.frame.position = view.frame.position - mapCamera->sheet().position;

        return view;
    }

    auto view = traveller->cameraView(blend);

    if (opening)
        view = CourtOpening::leaning(view);

    if (shown != standing)
        view.frame = toShown() * view.frame;

    view.nearPlane = scenes[shown]->nearPlane(view.frame.position);
    view.farPlane = scenes[shown]->farPlane();
    return view;
}

Vector<MeshInstance> GameSession::instances(float blend) const
{
    auto result = Vector<MeshInstance> {};
    scenes[shown]->addInstances(blend, result);

    auto drawn = traveller->instances(blend);

    // None when the camera is as good as in their head.
    if (opening && !opening->isOver() && shown == sceneNamed("court"))
    {
        if (!drawn.empty())
            result.add(opening->instance(blend));

        return result;
    }

    for (const auto& each: drawn)
        result.add(
            {playerMeshes[shown] + each.meshIndex,
             shown == standing ? each.transform : toShown() * each.transform});

    return result;
}

Vector<int> GameSession::bendMeshes(float blend)
{
    auto changed = scenes[shown]->bend(blend);
    auto& meshes = scenes[shown]->meshes().dynamicMeshes;
    const auto& own = traveller->meshes().dynamicMeshes;
    auto bent = traveller->bendMeshes(blend);

    for (auto index = 0; index < own.size(); ++index)
    {
        if (bentIn == shown && !bent.contains(index))
            continue;

        meshes[playerMeshes[shown] + index] = own[index];
        changed.add(playerMeshes[shown] + index);
    }

    bentIn = shown;

    if (opening && shown == sceneNamed("court") && opening->bend(blend, meshes))
        changed.add(opening->mesh());

    return changed;
}

SceneLight GameSession::light() const
{
    auto light = scenes[shown]->light();

    if (!isInVestibule())
        return light;

    const auto& vestibule = passageIn(shown);
    auto camera = toShown().pointToWorld(traveller->cameraView(1.f).frame.position);
    auto left = Vestibule::leftOf(vestibule, camera);
    auto isNear = endOf(shown) == Vestibule::End::Near;
    auto inward = isNear ? left : Vestibule::turnLength - left;
    auto share = easeBetween(ownLight, passageLight, inward);

    // The same in both places, and cast by nothing outside.
    auto toward = vestibule.directionToWorld({-0.45f, 0.75f, 0.5f});
    light.towardLight = normalize(normalize(light.towardLight) * (1.f - share)
                                  + normalize(toward) * share);
    light.shadowLevel = mix(light.shadowLevel, 0.5f, share);
    light.shadowStrength = mix(light.shadowStrength, 0.f, share);
    light.shadowSoftness = mix(light.shadowSoftness, 0.1f, share);
    return light;
}

Frame GameSession::listener(float blend) const
{
    return traveller->listener(blend);
}

Vector<WorldSound> GameSession::takeSounds()
{
    return std::exchange(sounds, {});
}

Ambience GameSession::ambience() const
{
    auto here = traveller->playerFrame().position;
    auto result = scene().ambience(here);

    if (!isInVestibule())
        return result;

    // Half of each in the middle.
    auto left = std::clamp(
        Vestibule::leftOf(passageIn(standing), here), 0.f, Vestibule::turnLength);
    auto other = otherScene();
    auto there =
        scenes[other]->ambience(between(standing, other).pointToWorld(here));
    auto share = left / Vestibule::turnLength;
    share = endOf(standing) == Vestibule::End::Near ? share : 1.f - share;

    return {mix(result.water, there.water, share),
            mix(result.room, there.room, share)};
}

void GameSession::update(float seconds)
{
    keeper.poll();

    if (!mapCamera || isHeld)
        return;

    auto by = seconds / mapSeconds;
    mapProgress = clamp01(mapProgress + (isMapClosing ? -by : by));

    if (isMapClosing && mapProgress <= 0.f)
        mapCamera.reset();
}

void GameSession::toggleMap(float aspect, float blend)
{
    if (mapCamera)
    {
        isMapClosing = !isMapClosing;
        return;
    }

    // Almost always done long ago.
    keeper.finish();
    mapCamera.emplace(cameraView(blend), keeper.print().player, aspect);
    mapProgress = 0.f;
    isMapClosing = false;
}

bool GameSession::isSheetShown() const
{
    return mapCamera && MapCamera::isOnSheet(mapProgress);
}

Frame GameSession::mapSheet() const
{
    return mapCamera ? mapCamera->sheet().movedTo({}) : Frame {};
}
} // namespace MissingFigure
