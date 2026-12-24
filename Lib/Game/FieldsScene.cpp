#include "FieldsScene.h"

#include <Fields/FieldsArrival.h>
#include <Fields/FieldsFlight.h>
#include <Fields/FieldsGap.h>
#include <Fields/FieldsInk.h>
#include <Fields/FieldsLand.h>
#include <Figures/Curves.h>

#include <algorithm>
#include <cassert>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto toTheCanal = "field-shed";
} // namespace

FieldsScene::FieldsScene(bool hasStream)
{
    auto& land = drawnMeshes.staticMesh;
    addFieldsSky(land);
    addFieldsLand(land);
    addFieldsBuildings(land);
    settleFieldsMarks(land);
    addFieldsWalkworks(land, true);
    addFieldsBarnDoor(land);
    addFieldsGap(land);

    drawnMeshes.dynamicMeshes = flocks.meshes(0.f);
    firstCrossingMesh = drawnMeshes.dynamicMeshes.size();
    crossingMeshes.resize(FieldsCrossing::partCount);

    for (const auto& mesh: crossingMeshes)
        drawnMeshes.dynamicMeshes.add(mesh);

    if (hasStream)
        stream.finish();

    firstStreamMesh = drawnMeshes.dynamicMeshes.size();
    streamMeshes.resize(Tributary::partCount);
    stream.bend(1.f, streamMeshes);

    for (const auto& mesh: streamMeshes)
        drawnMeshes.dynamicMeshes.add(mesh);

    addVestibule(placeCrossing(toTheCanal),
                 Vestibule::fromFarDoor(fieldsBarnDoor(), 0.f),
                 fieldsYard);

    wings = fieldsWings();
    [[maybe_unused]] auto isJoined = make(FieldsStream::There);

    if (!hasStream)
    {
        isJoined &= make(FieldsStream::None);
        isJoined &= make(FieldsStream::Rising);
    }

    assert(isJoined);
    walkOn(stream.ground());

    playerAt = fieldsArrival().position;
    now.shares = flocks.sharesNear({playerAt});
    now.eye = playerAt;
    before = now;
}

void FieldsScene::step(const Frame& player, float seconds)
{
    constexpr auto middleHeight = 1.f;

    auto body = player.pointAlong(0.f, middleHeight, 0.f);
    playerAt = player.position;
    before = now;
    now.seconds += seconds;
    now.eye = eye.value_or(body);
    now.shares = flocks.sharesNear({body, now.eye});

    // In the air nobody is in its way: they come down beside it.
    stream.step(seconds, isPlayerInAir || walked != FieldsStream::None);

    // It is told again before every step here.
    eye.reset();
    isCrossingStill = !std::exchange(isLed, false);
}

bool FieldsScene::make(FieldsStream amount)
{
    auto& made = madeWith(amount);
    made.network = fieldsNetwork(amount);
    made.solids = fieldsObstacles(amount);

    auto isJoined =
        addFieldsYard(made.network) && addVestibulesTo(made.network, made.solids);

    made.flight =
        std::make_shared<const Flight>(made.network, wings.airspace, wings.limits);
    return isJoined;
}

void FieldsScene::walkOn(FieldsStream amount)
{
    const auto& made = madeWith(amount);
    takeGround(made.network, made.solids);
    wings.madeAhead = made.flight;
    walked = amount;
}

bool FieldsScene::changeGroundFor(const PlayablePlace& player)
{
    constexpr auto margin = 0.4f;

    isPlayerInAir = player.isInAir();
    auto wanted = stream.ground();

    if (wanted == walked || isPlayerInAir)
        return false;

    if (walked == FieldsStream::None
        && isInStreamCourse(player.playerFrame().position, margin))
        return false;

    auto patch = player.walker().surfacePoint().patch;
    const auto& patches = madeWith(wanted).network.patches();

    if (patch >= patches.size() || patches[patch].id != player.walker().patchId())
        return false;

    walkOn(wanted);
    return true;
}

std::optional<PlayerWings> FieldsScene::playerWings() const
{
    return wings;
}

void FieldsScene::lead(PlayablePlace& player,
                       const PlayerInput& input,
                       float seconds)
{
    joinedFlights.step(player, input, seconds);
    isLed = true;
}

Vector<int> FieldsScene::bend(float blend)
{
    auto shares = Vector<float> {};

    for (auto index = 0; index < now.shares.size(); ++index)
        shares.add(std::lerp(before.shares[index], now.shares[index], blend));

    flocks.pose(std::lerp(before.seconds, now.seconds, blend),
                drawnMeshes.dynamicMeshes,
                shares);

    auto changed = Vector<int> {};

    for (auto index = 0; index <= FieldsFlocks::freeBirds().size(); ++index)
        changed.add(index);

    joinedFlights.bend(isCrossingStill ? 1.f : blend,
                       playerAt,
                       before.eye + (now.eye - before.eye) * blend,
                       crossingMeshes);

    for (auto part = 0; part < crossingMeshes.size(); ++part)
    {
        drawnMeshes.dynamicMeshes[firstCrossingMesh + part] = crossingMeshes[part];
        changed.add(firstCrossingMesh + part);
    }

    if (stream.bend(blend, streamMeshes))
    {
        for (auto part = 0; part < streamMeshes.size(); ++part)
        {
            drawnMeshes.dynamicMeshes[firstStreamMesh + part] = streamMeshes[part];
            changed.add(firstStreamMesh + part);
        }
    }

    return changed;
}

void FieldsScene::addInstances(float blend, Vector<MeshInstance>& instances) const
{
    for (const auto& instance:
         flocks.instances(std::lerp(before.seconds, now.seconds, blend)))
        instances.add(instance);

    // Where they are in the world already. An empty one is not there.
    for (auto part = 0; part < crossingMeshes.size(); ++part)
        if (!crossingMeshes[part].isEmpty())
            instances.add({firstCrossingMesh + part, {}});

    for (auto part = 0; part < streamMeshes.size(); ++part)
        if (!streamMeshes[part].isEmpty())
            instances.add({firstStreamMesh + part, {}});

    addVestibuleInstances(instances);
}

// As PlayableFields has it.
Ambience FieldsScene::ambience(const Vec3& ear) const
{
    constexpr auto loudest = 0.3f;
    constexpr auto silentBeyond = 70.f;

    const auto& layout = fieldsLayout();
    auto across = std::abs(ear.x);
    auto toWater = std::max({layout.innerBank.xAt(ear.z) - across,
                             across - layout.outerBank.xAt(ear.z),
                             0.f});
    auto away = std::hypot(toWater, ear.y);
    return {.water = loudest * clamp01(1.f - away / silentBeyond)};
}

SceneLight FieldsScene::light() const
{
    return {.towardLight = fieldsTowardLight, .shadowStrength = 0.f};
}

float FieldsScene::farPlane() const
{
    return FieldsLayout::farPlane;
}

// As far off as the land needs it, but not so far that it cuts through the walls of the
// passage, which the camera comes close to.
float FieldsScene::nearPlane(const Vec3& camera) const
{
    constexpr auto inThePassage = 0.08f;
    constexpr auto passageReach = 7.f;
    constexpr auto clearOfIt = 9.f;

    // As PlayableFields has it: up where nothing but the bird is near, land kilometres
    // off needs the depth.
    constexpr auto lowest = 12.f;
    constexpr auto farthestNearPlane = 3.f;
    auto inTheOpen = std::clamp((camera.y - lowest) * 0.15f,
                                FieldsLayout::closestNearPlane,
                                farthestNearPlane);

    auto door = vestibule().pointAlong(
        -Vestibule::turnLength, 0.f, Vestibule::onwardLength);
    auto local = vestibule().pointToLocal(camera);
    auto outside = clamp01(-local.z - Vestibule::onwardLength);
    auto apart = easeBetween(passageReach, clearOfIt, distance(camera, door));
    return std::lerp(inThePassage, inTheOpen, std::max(outside, apart));
}

WalkerPose FieldsScene::arrivalAt(std::string_view) const
{
    return fieldsPose(fieldsArrival(), walked);
}

std::optional<WalkerPose> FieldsScene::resumedAt(const WalkerPose& saved) const
{
    constexpr auto margin = 0.5f;
    constexpr auto farthest = 12;
    constexpr auto ways = 16;

    auto patch = ground().find(saved.patch);

    if (patch < 0)
        return std::nullopt;

    auto isAdded = saved.patch.starts_with("fields.stream.");
    auto axes = ground().axesAt({patch, saved.position});

    if (walked == FieldsStream::None || isAdded
        || !isInStreamCourse(axes.position, margin))
        return saved;

    auto facing = axes.directionToWorld({saved.heading.x, 0.f, -saved.heading.y});

    for (auto metres = 1; metres <= farthest; ++metres)
    {
        for (auto way = 0; way < ways; ++way)
        {
            auto angle = twoPi * (float) way / (float) ways;
            auto beside = Frame::fromUpAndForward(
                axes.position
                    + Vec3 {std::cos(angle), 0.f, std::sin(angle)} * (float) metres,
                axes.up,
                facing);

            auto body = beside.pointAlong(0.f, 1.f, 0.f);
            auto isInWall = std::any_of(obstacles().begin(),
                                        obstacles().end(),
                                        [&](const CameraObstacle& solid)
                                        { return solid.distanceTo(body) < margin; });

            if (!isInWall && !isInStreamCourse(beside.position, margin)
                && ground().closestTo(beside, margin))
                return fieldsPose(beside, walked);
        }
    }

    return arrivalAt({});
}
} // namespace MissingFigure
