#include "CourtScene.h"

#include <Figures/Curves.h>
#include <Relativity/CourtGround.h>
#include <Relativity/CourtObstacles.h>
#include <Relativity/PlayableRelativity.h>

#include <algorithm>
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

// On the far wall of the dark room behind the low door.
Frame vestibuleInCourt()
{
    constexpr auto beyondExit = 3.f * courtUnit;
    const auto& exit = findCourtExit("exit.mill")->frame;
    return exit.movedTo(exit.pointAlong(0.f, 0.f, beyondExit));
}

// The reference view leans a little, which an orbit cannot.
float openingRoll()
{
    auto view = courtReferenceView().frame;
    auto level = normalize(cross(view.forward, {0.f, 1.f, 0.f}));
    auto tilt = cross(level, view.right());
    return std::atan2(dot(tilt, view.forward), dot(level, view.right()));
}
} // namespace

CourtScene::CourtScene()
    : others(drawnMeshes.dynamicMeshes)
{
    drawnMeshes.staticMesh = relativityScene().staticMesh;

    auto addStill = [&](const MeshData& mesh, const Frame& frame)
    {
        still.add({drawnMeshes.dynamicMeshes.size(), frame});
        drawnMeshes.dynamicMeshes.add(mesh);
    };

    for (const auto& door: relativityScene().doors)
        addStill(door.leaf, door.placement);

    addVestibule(placeCrossing("low-door"), vestibuleInCourt(), "mill.passage");
    addVestibule(placeCrossing("book-landing"),
                 findCourtExit("exit.book.door")->frame,
                 "reader.room");
    [[maybe_unused]] auto isJoined =
        openVestibules(playersGround(), courtObstacles());
    assert(isJoined);
}

void CourtScene::step(const Frame& player, float seconds)
{
    others.step(BodyLine::of(player), seconds);
}

Vector<int> CourtScene::bend(float blend)
{
    return others.bend(blend, drawnMeshes.dynamicMeshes);
}

void CourtScene::addInstances(float blend, Vector<MeshInstance>& instances) const
{
    for (const auto& each: still)
        instances.add(each);

    addVestibuleInstances(instances);
    others.addInstances(blend, instances);
}

Vector<BodyLine> CourtScene::people() const
{
    auto result = Vector<BodyLine> {};

    for (auto index = 0; index < others.size(); ++index)
        result.add(others.body(index));

    return result;
}

void CourtScene::addSounds(const Vec3& ear, Vector<WorldSound>& sounds)
{
    others.addSounds(ear, sounds);
}

Ambience CourtScene::ambience(const Vec3&) const
{
    return {0.f, 0.45f};
}

SceneLight CourtScene::light() const
{
    return courtLight();
}

GroundField CourtScene::playerForm() const
{
    return [](const Vec3&) { return 0.f; };
}

WalkerPose CourtScene::arrivalAt(std::string_view) const
{
    return CourtOpening::start();
}

CourtOpening::CourtOpening(GameScene& court)
    : posed(playersPlace())
    , body(playersPlace().look)
    , posedMesh(court.meshes().dynamicMeshes.size())
{
    court.meshes().dynamicMeshes.add(posed.mesh());

    auto walker = Walker {court.ground()};
    walker.place(start());
    auto frame = walker.frame();
    body.placeAt(frame, Footing {court.ground(), walker.surfacePoint(), frame});

    current = {posed.description().frame, posed.pose()};
    previous = current;
    drawn = current.pose;
}

WalkerPose CourtOpening::start()
{
    const auto& player = playersPlace();
    auto stop = courtStop(player.surface, player.frame.position / courtUnit);
    return {stop.patch, stop.position, {0.f, 1.f}};
}

OrbitCamera CourtOpening::camera()
{
    // About the player, so that coming closer hardly turns the picture.
    const auto& player = playersPlace();
    auto view = courtReferenceView();
    auto focus =
        dot(player.frame.position - view.frame.position, view.frame.forward);
    return orbitFrom(view, player.frame.up, focus);
}

FigureLook CourtOpening::playerLook()
{
    return playersPlace().look;
}

void CourtOpening::step(const SurfaceNetwork& ground,
                        const Walker& walker,
                        float seconds)
{
    constexpr auto wakingSeconds = 0.7f;

    // Further than any step: the player was put back somewhere.
    constexpr auto jump = 0.3f;

    auto frame = walker.frame();
    auto moved = distance(frame.position, body.frame().position);
    body.advance(frame, seconds, Footing {ground, walker.surfacePoint(), frame});

    if (awake > 0.f || moved > 0.f)
        awake = std::min(awake + seconds / wakingSeconds, 1.f);

    if (moved > jump)
        end();

    previous = current;

    if (awake > 0.f)
        current = {frame, interpolate(posed.pose(), body.pose(), ease(awake))};
}

bool CourtOpening::bend(float blend, Vector<MeshData>& meshes)
{
    auto pose = previous.pose == current.pose
                    ? current.pose
                    : interpolate(previous.pose, current.pose, blend);

    if (pose == drawn)
        return false;

    posed.writeMesh(pose, meshes[posedMesh]);
    drawn = pose;
    return true;
}

MeshInstance CourtOpening::instance(float blend) const
{
    return {posedMesh,
            previous.placement == current.placement
                ? current.placement
                : interpolate(previous.placement, current.placement, blend)};
}

CameraView CourtOpening::leaning(const CameraView& view)
{
    static const auto roll = openingRoll();
    static const auto openingFov = courtReferenceView().verticalFov;

    auto amount = (view.verticalFov - followFov) / (openingFov - followFov);
    auto result = view;
    result.frame =
        view.frame.turnedAbout(view.frame.forward, roll * clamp01(amount));
    return result;
}
} // namespace MissingFigure
