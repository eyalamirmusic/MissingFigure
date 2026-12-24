#include "PlayableFields.h"

#include "FieldsLand.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto upward = Vec3 {0.f, 1.f, 0.f};

// Behind someone about to walk on, a little to one side of the way they go.
OrbitCamera openingBehind(const Frame& walker)
{
    constexpr auto turn = radians(14.f);
    constexpr auto distance = 7.5f;

    auto way = walker.forward;
    auto view = CameraView {};
    auto aim = walker.position + way * 2.f + upward * 1.5f;
    auto along = Frame::fromUpAndForward(aim, upward, way).turnedAbout(upward, turn);
    along = along.turnedAbout(along.right(), radians(-7.f)).orthonormalized();

    view.frame = along.movedTo(aim - along.forward * distance);
    view.verticalFov = radians(50.f);
    return orbitFrom(view, upward, distance);
}

// The same in every one of these places.
const FieldsFlocks& fieldsFlocks()
{
    static const auto flocks = FieldsFlocks {};
    return flocks;
}

class SelfFlyingFields final : public PlayableFields
{
public:
    explicit SelfFlyingFields(const Vector<Vector<Vec3>>& flights)
        : PlayableFields(fieldsPlayableSetup(start()))
        , pilot(flights)
    {
    }

    void step(const PlayerInput& input, float seconds) override
    {
        auto guided = pilot.input(*this);

        if (input.move != Vec2 {} || input.shouldInteract)
        {
            guided.move = input.move;
            guided.shouldInteract = input.shouldInteract;
        }

        guided.isStudying = input.isStudying;
        guided.shouldRecentre = input.shouldRecentre;
        guided.shouldRetreat = input.shouldRetreat;
        PlayableFields::step(guided, seconds);
    }

private:
    // A few steps before the line.
    static Frame start()
    {
        auto top = fieldsTakeOff();
        return top.movedTo(top.position - top.forward * 5.f);
    }

    FieldsPilot pilot;
};
} // namespace

PlayableSetup fieldsPlayableSetup(const Frame& start, bool hasStream)
{
    auto setup = PlayableSetup {};
    auto stream = hasStream ? FieldsStream::There : FieldsStream::None;

    // They take a while to build, which should not be as the stream comes.
    fieldsNetwork(FieldsStream::Rising);
    fieldsNetwork(FieldsStream::There);

    addFieldsSky(setup.staticMesh);
    addFieldsLand(setup.staticMesh);
    addFieldsBuildings(setup.staticMesh);
    settleFieldsMarks(setup.staticMesh);
    addFieldsWalkworks(setup.staticMesh);
    addFieldsGap(setup.staticMesh);

    setup.network = fieldsNetwork(stream);
    setup.cameraObstacles = fieldsObstacles(stream);

    setup.start = fieldsPose(start, stream);
    setup.openingCamera = openingBehind(start);
    setup.footstep = Audio::SoundKind::FootstepPaper;

    setup.wings = fieldsWings();

    auto meshes = fieldsFlocks().meshes(0.f);

    for (const auto& instance: fieldsFlocks().instances(0.f))
        setup.movingParts.add(
            {.mesh = meshes[instance.meshIndex], .placement = instance.transform});

    for (auto part = 0; part < FieldsCrossing::partCount + Tributary::partCount;
         ++part)
        setup.movingParts.add(MovingPart {});

    return setup;
}

PlayableFields::PlayableFields(PlayableSetup setupToUse,
                               const Vector<RouteStop>& tour)
    : PlayablePlace(std::move(setupToUse))
    , walk(tour)
    , flocks(fieldsFlocks().meshes(0.f))
{
    crossingMeshes.resize(FieldsCrossing::partCount);
    streamMeshes.resize(Tributary::partCount);

    if (description().network.find("fields.stream.landing") >= 0)
    {
        ground = FieldsStream::There;
        stream.finish();
    }

    now.shares = sharesNow();
    before = now;
    PlayableFields::bendMeshes(1.f);
}

Vector<float> PlayableFields::sharesNow() const
{
    constexpr auto middleHeight = 1.f;
    auto body = playerFrame();
    return fieldsFlocks().sharesNear({body.position + body.up * middleHeight,
                                      PlayablePlace::cameraView(1.f).frame.position});
}

void PlayableFields::step(const PlayerInput& input, float seconds)
{
    auto guided = input;

    if (input.move == Vec2 {})
        guided.move = walk.move(*this);

    joinedFlights.step(*this, guided, seconds);
    PlayablePlace::step(guided, seconds);
    stepStream(seconds);

    before = now;
    now.seconds += seconds;
    now.shares = sharesNow();

    auto instances = fieldsFlocks().instances(now.seconds);

    for (auto part = 0; part < instances.size(); ++part)
        movePart(part, instances[part].transform);
}

void PlayableFields::stepStream(float seconds)
{
    if (const auto& sky = joinedFlights.enclosedSky(); sky && !stream.hasBegun())
        stream.begin(*sky);

    // In the air nobody is in its way: they come down beside it.
    auto exchangeGround = [&]
    {
        constexpr auto margin = 0.4f;
        auto wanted = stream.ground();

        if (wanted == ground || isInAir()
            || (ground == FieldsStream::None
                && isInStreamCourse(playerFrame().position, margin)))
            return;

        if (changeGround(fieldsGroundWith(wanted)))
            ground = wanted;
    };

    exchangeGround();
    stream.step(seconds, isInAir() || ground != FieldsStream::None);
    exchangeGround();
}

Vector<int> PlayableFields::bendMeshes(float blend)
{
    auto shares = Vector<float> {};

    for (auto index = 0; index < now.shares.size(); ++index)
        shares.add(std::lerp(before.shares[index], now.shares[index], blend));

    fieldsFlocks().pose(
        std::lerp(before.seconds, now.seconds, blend), flocks, shares);

    for (auto part = 0; part < flocks.size(); ++part)
        reshapePart(part, flocks[part]);

    joinedFlights.bend(blend,
                       playerFrame().position,
                       PlayablePlace::cameraView(blend).frame.position,
                       crossingMeshes);

    for (auto part = 0; part < crossingMeshes.size(); ++part)
        reshapePart(flocks.size() + part, crossingMeshes[part]);

    if (stream.bend(blend, streamMeshes))
        for (auto part = 0; part < streamMeshes.size(); ++part)
            reshapePart(flocks.size() + crossingMeshes.size() + part,
                        streamMeshes[part]);

    return PlayablePlace::bendMeshes(blend);
}

CameraView PlayableFields::cameraView(float blend) const
{
    // Up where nothing but the bird is near, land kilometres off needs the depth.
    constexpr auto lowest = 12.f;
    constexpr auto farthestNearPlane = 3.f;

    auto view = PlayablePlace::cameraView(blend);
    view.nearPlane = std::clamp((view.frame.position.y - lowest) * 0.15f,
                                FieldsLayout::closestNearPlane,
                                farthestNearPlane);
    view.farPlane = FieldsLayout::farPlane;
    return view;
}

SceneLight PlayableFields::light() const
{
    return {.towardLight = fieldsTowardLight, .shadowStrength = 0.f};
}

Ambience PlayableFields::ambience() const
{
    constexpr auto loudest = 0.3f;
    constexpr auto silentBeyond = 70.f;

    const auto& layout = fieldsLayout();
    auto place = playerFrame().position;
    auto across = std::abs(place.x);
    auto toWater = std::max({layout.innerBank.xAt(place.z) - across,
                             across - layout.outerBank.xAt(place.z),
                             0.f});
    auto away = std::hypot(toWater, place.y);
    return {.water = loudest * std::clamp(1.f - away / silentBeyond, 0.f, 1.f)};
}

OwningPointer<Place> makePlayableFields()
{
    return OwningPointer<Place> {
        new PlayableFields {fieldsPlayableSetup(fieldsDikeWalk(false))}};
}

OwningPointer<Place> makeFieldsWalk()
{
    return OwningPointer<Place> {
        new PlayableFields {fieldsPlayableSetup(fieldsArrival()), fieldsTour()}};
}

OwningPointer<Place> makeFieldsFlight()
{
    return OwningPointer<Place> {new SelfFlyingFields {fieldsFlights()}};
}

OwningPointer<Place> makeFieldsCrossing()
{
    return OwningPointer<Place> {new SelfFlyingFields {{fieldsCrossingFlight()}}};
}

OwningPointer<Place> makeFieldsStream()
{
    return OwningPointer<Place> {
        new PlayableFields {fieldsPlayableSetup(fieldsStreamOutlook(), true)}};
}

OwningPointer<Place> makeFieldsStreamWalk()
{
    return OwningPointer<Place> {new PlayableFields {
        fieldsPlayableSetup(fieldsArrival(), true), fieldsStreamWalk()}};
}

namespace
{
OwningPointer<Place> withSkyComing(PlayableFields* place)
{
    auto result = OwningPointer<Place> {place};
    auto sky = EnclosedSky {};

    // Round by the day and back by the night, from above the ridge.
    for (const auto& point: fieldsCrossingFlight())
        sky.outline.add({point.x, point.z});

    sky.crossedAt = {0.f, 0.f};
    place->beginStream(sky);
    return result;
}

class FieldsFromTheAir final : public PlayableFields
{
public:
    FieldsFromTheAir()
        : PlayableFields(fieldsPlayableSetup(fieldsStreamOutlook()))
    {
    }

    CameraView cameraView(float) const override
    {
        constexpr auto eye = Vec3 {-22.f, 46.f, -118.f};
        constexpr auto target = Vec3 {-78.f, 0.f, -158.f};

        auto forward = normalize(target - eye);
        auto right = normalize(cross(forward, upward));
        auto view = CameraView {};
        view.frame = Frame::fromUpAndForward(eye, cross(right, forward), forward);
        view.verticalFov = radians(60.f);
        view.nearPlane = 1.f;
        view.farPlane = FieldsLayout::farPlane;
        return view;
    }
};
} // namespace

OwningPointer<Place> makeFieldsStreamChange(bool isFromTheAir)
{
    if (isFromTheAir)
        return withSkyComing(new FieldsFromTheAir {});

    return withSkyComing(
        new PlayableFields {fieldsPlayableSetup(fieldsStreamOutlook())});
}
} // namespace MissingFigure
