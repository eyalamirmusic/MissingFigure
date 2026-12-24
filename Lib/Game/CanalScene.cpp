#include "CanalScene.h"

#include <Canal/PlayableCanal.h>
#include <Figures/Curves.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto hearing = 14.f;
constexpr auto stepGain = 0.5f;
constexpr auto fullStepSpeed = 1.2f;
constexpr auto footVariation = 0.15f;

// What the wheel is heard over, and how near it is all there is to hear.
constexpr auto quietWater = 0.28f;
constexpr auto loudWithin = 4.f;
constexpr auto quietBeyond = 20.f;

// From the low door's anchor to the face of its house.
constexpr auto beforeTheDoor = 0.7f;

// And from the shore door's to the face of its page.
constexpr auto beforeThePage = 0.92f;

// From the shore door's anchor.
constexpr auto personBeyond = 5.1f;

// 1 at the page, where the lizards of the desk come out, and 0 well before the low door.
float formNearThePage(const Vec3& ground)
{
    constexpr auto lizardWithin = 0.7f;
    auto away = distance(ground, canalLayout().shoreDoor.position);
    return clamp01((personBeyond - away) / (personBeyond - lizardWithin));
}

PlayableSetup canalSetup(bool startsBuilt)
{
    auto setup = canalPlayableSetup(startsBuilt);

    // Everyone's ground has the panel to be walked on, though only a lizard does.
    if (!startsBuilt)
    {
        auto standing = canalGround(CanalSpan::Standing);
        setup.network = std::move(standing.network);
        setup.cameraObstacles = std::move(standing.cameraObstacles);
    }

    return setup;
}
} // namespace

CanalScene::CanalScene(bool startsBuilt, bool hasBirdFlown)
    : setup(canalSetup(startsBuilt))
    , paces(setup.network)
    , crowd(setup.network, paces, setup.inhabitants)
    , isSpanBuilt(startsBuilt)
    , shownFold(startsBuilt ? 1.f : 0.f)
    , isShownImpressed(startsBuilt)
{
    auto& meshes = drawnMeshes.dynamicMeshes;

    for (auto index = 0; index < crowd.size(); ++index)
    {
        // What is carried is outlined apart from who carries it.
        constexpr auto carried = 0x10000u;
        drawnCrowd.add(DrawnFigure {crowd.figure(index),
                                    crowd.description(index).look.objectId + carried,
                                    meshes});
        footfalls.add(0);
    }

    firstPart = meshes.size();

    for (const auto& part: setup.movingParts)
        meshes.add(part.mesh);

    drawnMeshes.staticMesh = setup.staticMesh;
    addVestibule(
        placeCrossing("low-door"),
        Vestibule::fromFarDoor(canalLayout().findAnchor("door.relativity")->frame,
                               beforeTheDoor),
        "towpath.west");
    addVestibule(placeCrossing("margin-shore"),
                 Vestibule::fromFarDoor(
                     canalLayout().findAnchor("margin.desk")->frame, beforeThePage),
                 "towpath.west");
    addVestibule(
        placeCrossing("field-shed"), canalLayout().fieldsDoor, "mill.shed");
    openTheDoors();

    if (hasBirdFlown)
        bird.setGone();

    if (!startsBuilt)
        preparePuzzle();
}

GroundField CanalScene::playerForm() const
{
    if (!puzzleForms.change)
        return &formNearThePage;

    return [atThePuzzle = puzzleForms.change](const Vec3& ground)
    { return std::max(formNearThePage(ground), atThePuzzle(ground)); };
}

float CanalScene::lizardScaleAt(const Vec3& ground) const
{
    // Settled while there is still a person to walk on.
    constexpr auto beforeChanging = 0.3f;
    auto away = distance(ground, canalLayout().shoreDoor.position);
    auto isByThePage = away < personBeyond + beforeChanging;
    return missingSpan && !isByThePage ? CanalPuzzle::lizardScale
                                       : PlayerForms::usualLizardScale;
}

Vector<float> CanalScene::otherLizardScales() const
{
    if (!missingSpan)
        return {};

    return {CanalPuzzle::lizardScale};
}

void CanalScene::preparePuzzle()
{
    // Everyone else keeps the routes they have, on ground of their own.
    missingSpan.emplace(
        [this](CanalSpan span)
        {
            auto change = canalGround(span);
            change.routes.clear();
            [[maybe_unused]] auto isJoined =
                addVestibulesTo(change.network, change.cameraObstacles);
            assert(isJoined);
            return change;
        });

    auto prepared = PlayableSetup {};
    missingSpan->prepare(prepared);
    puzzleForms = std::move(*prepared.playerForms);
}

void CanalScene::openTheDoors()
{
    [[maybe_unused]] auto isJoined =
        openVestibules(setup.network, setup.cameraObstacles);
    assert(isJoined);
}

void CanalScene::step(const Frame& player, float seconds)
{
    crowd.step(player.position, seconds);
    bird.step(player.position, seconds);
    bird.addSounds(heard);

    for (auto index = 0; index < crowd.size(); ++index)
    {
        drawnCrowd[index].follow(crowd.figure(index));
        addFootsteps(index, player.position, heard);
    }

    lastAngle = angle;
    angle += (double) (setup.movingParts[CanalPart::wheel].turnSpeed * seconds);
}

Vector<int> CanalScene::bend(float blend)
{
    if (missingSpan && !isSpanBuilt)
    {
        auto fold = missingSpan->fold(blend);
        auto isImpressed = missingSpan->isImpressed();

        if (fold != shownFold || isImpressed != isShownImpressed)
            showFold(fold, isImpressed);
    }

    auto changed = std::exchange(reshaped, {});

    for (auto index = 0; index < crowd.size(); ++index)
        if (drawnCrowd[index].bend(
                crowd.figure(index), blend, drawnMeshes.dynamicMeshes))
            changed.add(drawnCrowd[index].bodyMesh());

    if (bird.isMoving())
    {
        auto mesh = firstPart + CanalPart::bird;
        drawnMeshes.dynamicMeshes[mesh] = bird.mesh(blend);
        changed.add(mesh);
    }

    return changed;
}

void CanalScene::addInstances(float blend, Vector<MeshInstance>& instances) const
{
    for (const auto& drawn: drawnCrowd)
        drawn.addInstances(blend, instances);

    for (auto part = 0; part < setup.movingParts.size(); ++part)
    {
        if (part == CanalPart::bird && bird.isGone())
            continue;

        auto placement = setup.movingParts[part].placement;

        if (part == CanalPart::bird)
            placement = bird.frame(blend);

        if (part == CanalPart::wheel)
        {
            auto turned = lastAngle + (angle - lastAngle) * (double) blend;
            placement = placement.turnedAbout(
                placement.right(), (float) std::remainder(turned, (double) twoPi));
        }

        instances.add({firstPart + part, placement});
    }

    addVestibuleInstances(instances);
}

Vector<BodyLine> CanalScene::people() const
{
    auto result = Vector<BodyLine> {};

    for (auto index = 0; index < crowd.size(); ++index)
        result.add(BodyLine::of(crowd.figure(index).frame()));

    return result;
}

void CanalScene::addFootsteps(int person,
                              const Vec3& ear,
                              Vector<WorldSound>& sounds)
{
    const auto& figure = crowd.figure(person);
    auto before = footfalls[person];
    footfalls[person] += figure.footPlants().size();

    if (distance(figure.frame().position, ear) > hearing)
        return;

    // Everyone a little higher or lower than the next.
    auto pitch = 0.1f * (float) (person % 5 - 2);

    for (const auto& plant: figure.footPlants())
        sounds.add(
            {.kind = setup.footstep,
             .position = plant.position,
             .gain = stepGain * mix(0.4f, 1.f, clamp01(plant.speed / fullStepSpeed)),
             .variation = pitch + footVariation * signOf(plant.foot)});

    if (figure.activity() == Activity::CarryTray
        && before / 3 != footfalls[person] / 3)
        sounds.add({.kind = Audio::SoundKind::CrockeryClink,
                    .position = (figure.frame() * figure.propFrame()).position,
                    .gain = 0.3f,
                    .variation = pitch});
}

void CanalScene::addSounds(const Vec3&, Vector<WorldSound>& sounds)
{
    for (const auto& sound: std::exchange(heard, {}))
        sounds.add(sound);

    if (missingSpan)
        for (const auto& sound: missingSpan->takeSounds())
            sounds.add(sound);
}

Ambience CanalScene::ambience(const Vec3& ear) const
{
    auto away = distance(ear, canalLayout().wheelFrame.position);
    auto near = 1.f - easeBetween(loudWithin, quietBeyond, away);
    return {mix(quietWater, 1.f, near), 0.f};
}

WalkerPose CanalScene::arrivalAt(std::string_view name) const
{
    const auto* anchor = canalLayout().findAnchor(name);

    if (anchor == nullptr)
        anchor = canalLayout().findAnchor("door.relativity");

    auto walker = Walker {ground()};
    walker.placeNear(anchor->frame);
    return walker.isPlaced() ? walker.pose() : setup.start;
}

bool CanalScene::finishSpan()
{
    if (isSpanBuilt)
        return true;

    auto network = canalNetwork(true);
    std::swap(setup.network, network);

    if (!crowd.findGround({{CanalPerson::trayAttendant, canalTrayRoute(true)}}))
    {
        std::swap(setup.network, network);
        return false;
    }

    paces = WalkingPaces {setup.network};
    setup.cameraObstacles = canalObstacles(true);
    openTheDoors();
    showFold(1.f, true);
    isSpanBuilt = true;
    return true;
}

void CanalScene::showFold(float fold, bool isImpressed)
{
    const auto& panel = canalSpanPanel();
    auto& meshes = drawnMeshes.dynamicMeshes;
    shownFold = fold;
    isShownImpressed = isImpressed;

    meshes[firstPart + CanalPart::panelSheet] = panel.sheetMesh(fold, isImpressed);
    meshes[firstPart + CanalPart::panelDetail] = panel.detailMesh(fold, isImpressed);
    reshaped.add(firstPart + CanalPart::panelSheet);
    reshaped.add(firstPart + CanalPart::panelDetail);
}
} // namespace MissingFigure
