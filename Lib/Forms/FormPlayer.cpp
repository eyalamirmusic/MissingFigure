#include "FormPlayer.h"

#include "LizardPlayer.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// While a foot is in the air it goes from the one gait to the other over this much
// of the way: well within a person's swing, or in the lizard's units one of its own.
constexpr auto metresToShift = 0.22f;
constexpr auto unitsToShift = 0.3f;

// The real treads round a body, for the person's own gait.
class GroundUnder
{
public:
    GroundUnder(const SurfaceNetwork& networkToUse,
                const Steering::Place& placeToUse)
        : network(networkToUse)
        , place(placeToUse)
        , axes(network.axesAt(place.point))
    {
    }

    float operator()(float ahead, float right) const
    {
        // Unrolled, a stair is longer than the way it covers, so the first guess is
        // put right by how far it missed.
        constexpr auto guesses = 4;
        constexpr auto closeEnough = 0.003f;

        auto asked = Vec2 {right, ahead};
        auto offset = asked;
        auto height = 0.f;
        auto missedBy = 1.e9f;

        for (auto guess = 0; guess < guesses; ++guess)
        {
            auto world =
                place.frame.right() * offset.x + place.frame.forward * offset.y;
            auto way = Vec2 {dot(world, axes.right()), dot(world, axes.forward)};
            auto travel = network.walk(place.point, way, length(way));
            auto tread = network.treadPointAt(travel.end);

            // Past a mapped join the tread is in the other place's coordinates.
            if (travel.mapped != Frame {})
                tread = travel.mapped.pointToLocal(tread);

            auto local = place.frame.pointToLocal(tread);
            auto missed = asked - Vec2 {local.x, -local.z};
            auto miss = length(missed);

            if (miss < missedBy)
            {
                missedBy = miss;
                height = local.y;
            }

            if (miss < closeEnough || travel.touchedWall)
                break;

            offset += missed;
        }

        return height;
    }

private:
    const SurfaceNetwork& network;
    const Steering::Place& place;
    Frame axes;
};
} // namespace

FormPlayer::FormPlayer(const SurfaceNetwork& networkToUse,
                       const WalkerPose& start,
                       const FormLooks& looks,
                       const BodyFields& fieldsToUse)
    : fields(fieldsToUse)
    , steering(networkToUse, start)
    , forms(looks.person, looks.lizard, looks.sizes)
    , person(looks.person)
    , lizard(networkToUse, looks.lizard)
{
    stand();
}

FormPlayer::Form FormPlayer::formAt(float progressHere)
{
    return progressHere <= 0.f   ? Form::Person
           : progressHere >= 1.f ? Form::Lizard
                                 : Form::Between;
}

bool FormPlayer::setLizardSize(float metresPerUnit)
{
    if (formAt(progress) != Form::Person)
        return false;

    if (metresPerUnit != forms.lizardSize())
        forms.setLizardSize(metresPerUnit);

    return true;
}

float FormPlayer::clampedGrip(float grip) const
{
    auto least = easeBetween(0.72f, 0.95f, progress);
    auto most = easeBetween(0.f, 0.12f, progress);
    return std::clamp(grip, least, std::max(least, most));
}

void FormPlayer::stand()
{
    auto place = steering.placeAt(1.f);
    progress = clamp01(fields.changeAt(place.point));

    auto ground = GroundUnder {steering.network(), place};
    person.placeAt(place.frame, ground);
    poseBefore = person.pose();
    lizard.stand(place, forms.lizardScale(progress));

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
    {
        auto grip = forms.gripAt(progress, (LizardLimb) limb);

        // A shoe is in the one gait or the other.
        grips[limb] = clampedGrip(limb < 2 ? grip : grip < 0.5f ? 0.f : 1.f);
    }

    for (auto shoe: {0, 1})
        lifted[shoe] = liftedNow(shoe);

    plantCount = 0;
    isDrawn = false;
}

Travel FormPlayer::step(const Vec3& wish, float seconds)
{
    auto handling = Handling::between(Handling::person(),
                                      Handling::lizard(lizard.scale()),
                                      easeBetween(0.f, 0.8f, progress));
    auto steered = steering.step(wish, handling, seconds);
    auto wasMoving = !steering.isStill() || person.pose() != poseBefore
                     || !lizard.gait().isSettled();

    walkOn(steered, seconds);

    if (wasMoving || person.pose() != poseBefore)
        isDrawn = false;

    return steered.travel;
}

void FormPlayer::walkOn(const Steered& steered, float seconds)
{
    auto place = steering.placeAt(1.f);
    auto before = formAt(progress);
    progress = clamp01(fields.changeAt(place.point));
    auto now = formAt(progress);
    auto ground = GroundUnder {steering.network(), place};

    // Whichever body is left behind starts afresh when it is next wanted.
    if (now != Form::Lizard)
    {
        if (before == Form::Lizard)
            person.placeAt(place.frame, ground);
        else if (steered.travel.mapped != Frame {})
            person.carry(steered.travel.mapped);

        poseBefore = person.pose();
        person.advance(place.frame, seconds, ground);

        if (before == Form::Lizard)
            poseBefore = person.pose();
    }
    else
        poseBefore = person.pose();

    auto scale = forms.lizardScale(progress);

    if (now == Form::Person || before == Form::Person)
        lizard.stand(place, scale);
    else
        lizard.advance(place, steered, scale, seconds);

    shiftGrips(steered);
    addPlants();
}

FormPlayer::Lifted FormPlayer::liftedNow(int shoe) const
{
    return {.inWalk = person.gait().foot((Side) shoe).isSwinging,
            .inCrawl = !lizard.gait().isPlanted((LizardLimb) (shoe + 2))};
}

void FormPlayer::shiftGrips(const Steered& steered)
{
    auto moved = std::abs(steered.along) + std::abs(steered.turn) * 0.2f;
    auto most = moved / metresToShift;

    for (auto index = 0; index < lizardLimbCount; ++index)
    {
        auto limb = (LizardLimb) index;
        auto wanted = forms.gripAt(progress, limb);
        auto& grip = grips[index];

        if (index < 2)
        {
            // A hand has nothing to slip on until it is down.
            grip += std::clamp(wanted - grip, -most, most);
        }
        else
        {
            // A shoe leaves the one gait as that lifts it and comes down in the
            // other, one shoe and then the other. Standing, it stays put. Begun
            // late in a swing it would come down between the two, and slide when
            // either of them lifts it.
            wanted = wanted < 0.5f ? 0.f : 1.f;
            auto isLeavingWalk = wanted > grip;
            auto before = lifted[index - 2];
            auto now = liftedNow(index - 2);
            auto isLifted = isLeavingWalk ? now.inWalk : now.inCrawl;
            auto wasLifted = isLeavingWalk ? before.inWalk : before.inCrawl;
            auto isUnderWay = grip > 0.f && grip < 1.f;

            auto mostBack = moved / (unitsToShift * lizard.scale());

            if (isLifted && (isUnderWay || !wasLifted))
                grip += std::clamp(wanted - grip, -mostBack, most);

            lifted[index - 2] = now;
        }

        grip = clampedGrip(grip);
    }
}

void FormPlayer::addPlants()
{
    plantCount = 0;
    auto form = formAt(progress);

    auto add = [&](const BodyPlant& plant)
    {
        if (plantCount < mostPlants && plant.strength > 0.05f)
            plants[plantCount++] = plant;
    };

    if (form != Form::Lizard)
        for (const auto& plant: person.footPlants())
        {
            auto limb = plant.foot == Side::Left ? LizardLimb::LeftHind
                                                 : LizardLimb::RightHind;
            add({limb, plant.position, 1.f - grips[(int) limb], true});
        }

    if (form != Form::Person)
        for (const auto& plant: lizard.gait().footPlants())
            add({plant.limb,
                 lizard.plantPosition(plant),
                 plant.strength * grips[(int) plant.limb]});
}

bool FormPlayer::retreat()
{
    if (!steering.retreat())
        return false;

    stand();
    return true;
}

void FormPlayer::standStill()
{
    steering.stop();
    stand();
}

bool FormPlayer::comeDown(const Frame& where)
{
    if (!steering.comeDown(where))
        return false;

    stand();
    return true;
}

FormStance FormPlayer::stanceAt(const Steering::Place& place, float blend) const
{
    auto result = FormStance {};
    result.walk = poseBefore == person.pose()
                      ? person.pose()
                      : interpolate(poseBefore, person.pose(), blend);
    result.lizard = &lizard.data();
    result.lizardFrame = lizard.bodySpace(place.frame);
    result.lizardScale = lizard.scale();

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
        result.feet[limb] = {place.frame.inverse() * lizard.foot((LizardLimb) limb),
                             grips[limb]};

    return result;
}

CameraHints FormPlayer::cameraHints(float blend) const
{
    auto place = steering.placeAt(blend);
    auto here = clamp01(fields.changeAt(place.point));
    auto upright = CameraHints {};
    auto low = LizardPlayer::hintsFor(forms.lizardScale(1.f),
                                      clamp01(fields.flatnessAt(place.point)));

    // The head comes down evenly over the stretch, and the camera with it.
    return {.focusHeight = mix(upright.focusHeight, low.focusHeight, here),
            .distance = mix(upright.distance, low.distance, here),
            .pitch = mix(upright.pitch, low.pitch, here)};
}

void FormPlayer::addMeshes(Vector<MeshData>& meshes)
{
    firstMesh = meshes.size();
    meshes.add(person.body().restMesh());
    meshes.add(forms.data());
    meshes.add(lizard.data());
    isDrawn = false;
}

int FormPlayer::bend(float blend, Vector<MeshData>& meshes)
{
    if (isDrawn || firstMesh < 0)
        return -1;

    auto place = steering.placeAt(blend);
    auto here = clamp01(fields.changeAt(place.point));
    auto form = formAt(here);
    auto& mesh = meshes[firstMesh + (int) form];

    if (form != Form::Person)
        lizard.bend(place, fields);

    auto stance = stanceAt(place, blend);
    drawnAt = place.frame;

    if (form == Form::Person)
        person.body().deform(stance.walk, mesh);
    else if (form == Form::Between)
        mesh.vertices = forms.update(here, stance).vertices;
    else
    {
        mesh.vertices = lizard.data().vertices;

        for (auto& vertex: mesh.vertices)
        {
            vertex.position *= lizard.scale();
            vertex.surface = vertex.surface * lizard.scale();
        }

        drawnAt = place.frame * stance.lizardFrame;
    }

    drawn = firstMesh + (int) form;
    isDrawn = steering.isStill() && person.pose() == poseBefore
              && (form == Form::Person || lizard.gait().isSettled());
    return drawn;
}

void FormPlayer::addInstances(Vector<MeshInstance>& instances) const
{
    if (drawn >= 0)
        instances.add({drawn, drawnAt});
}

Span<const BodyPlant> FormPlayer::footPlants() const
{
    return {plants.data(), (std::size_t) plantCount};
}

float FormPlayer::flatness() const
{
    return clamp01(fields.flatnessAt(steering.walker().surfacePoint()));
}

Frame FormPlayer::leftForefoot() const
{
    auto foot = lizard.foot(LizardLimb::LeftFore);

    if (formAt(progress) == Form::Lizard)
        return foot;

    auto placed = person.skeleton().place(person.pose());
    auto hand = person.frame() * placed.frame(Joint::LeftHand);
    return interpolate(hand, foot, grips[(int) LizardLimb::LeftFore]);
}
} // namespace MissingFigure
