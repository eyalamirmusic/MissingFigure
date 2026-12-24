#include "ChangingPlayer.h"

#include "PersonalSpace.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace MissingFigure
{
namespace
{
constexpr auto samePlace = 0.02f;

// Metres a second. A join may lead somewhere far off, which is not walked.
constexpr auto fastestWalk = 2.f;

// The share of the pace lost halfway through a change shorter than the usual.
constexpr auto slowedByShortChange = 0.35f;

bool isSameGround(const SurfaceNetwork& network,
                  const SurfacePoint& point,
                  const Frame& here)
{
    if (point.patch >= network.patches().size())
        return false;

    auto axes = network.axesAt(point);
    return distance(axes.position, here.position) < samePlace
           && dot(axes.up, here.up) > 0.999f;
}
} // namespace

ChangingPlayer::ChangingPlayer(const SurfaceNetwork& networkToUse,
                               const WalkingPaces& pacesToUse,
                               const WalkerPose& start,
                               const FigureLook& look,
                               const PlayerForms& formsToUse)
    : network(&networkToUse)
    , paces(&pacesToUse)
    , forms(formsToUse)
    , personLook(look)
{
    player.reset(new FormPlayer {
        networkToUse, start, looks(look, forms.lizardScale), fields()});
    now = player->change();
    before = now;
    shownNow = walker().frame();
    shownBefore = shownNow;
}

void ChangingPlayer::prepareLanding(const PlayerLanding& place)
{
    // A lizard, whatever the ground there says at present.
    auto isPeeled = std::exchange(peeledBefore, 0.f);
    auto scale = place.lizardScale.value_or(forms.lizardScale);
    landing.reset(new FormPlayer {
        *network, place.pose, looks(personLook, scale), fields()});
    peeledBefore = isPeeled;
    landingFrame = landing->walker().frame();
    landingChangesWithin = place.metresToChange.value_or(metresToChange);
}

FormLooks ChangingPlayer::looks(const FigureLook& look, float lizardScale) const
{
    auto result =
        FormLooks {.person = look,
                   .lizard = forms.lizard,
                   .sizes = {.metresPerUnit = lizardScale,
                             .others = forms.otherLizardScales}};
    result.lizard.objectId = look.objectId;
    return result;
}

BodyFields ChangingPlayer::fields()
{
    auto result = BodyFields {};
    result.change = [this](const SurfacePoint& point) { return formAt(point); };

    if (forms.flatness)
        result.flatness = [this](const SurfacePoint& point)
        { return clamp01(forms.flatness(placeOf(point))); };

    return result;
}

Vec3 ChangingPlayer::placeOf(const SurfacePoint& point) const
{
    return network->axesAt(point).position;
}

float ChangingPlayer::groundForm(const SurfacePoint& point) const
{
    return clamp01(forms.change ? forms.change(placeOf(point)) : forms.form);
}

float ChangingPlayer::wantedForm(const SurfacePoint& point) const
{
    return wanted ? *wanted : groundForm(point);
}

float ChangingPlayer::formAt(const SurfacePoint& point) const
{
    if (peeledBefore < 1.f)
        return 1.f;

    if (isStepping)
    {
        if (isGrounds)
            return groundForm(point);

        if (staysPerson)
            return before;

        auto walked = std::min(distance(placeOf(point), placeBefore), mostWalked);
        auto most = walked / changesWithin;
        auto left = wantedForm(point) - before;
        return std::abs(left) <= most ? wantedForm(point)
                                      : before + std::clamp(left, -most, most);
    }

    if (wasGrounds)
        return groundForm(point);

    return blendDrawn < 1.f ? mix(before, now, blendDrawn) : now;
}

void ChangingPlayer::setForm(std::optional<float> formToHave)
{
    wanted = formToHave;

    if (wanted)
    {
        wanted = clamp01(*wanted);
        letGoOfGround();
    }
}

void ChangingPlayer::letGoOfGround()
{
    changesWithin = metresToChange;
    isGrounds = false;

    // The ground may be about to say something else.
    wasGrounds = false;
}

void ChangingPlayer::setStaysPerson(bool shouldStay)
{
    staysPerson = shouldStay && now <= 0.f;

    if (staysPerson)
        letGoOfGround();
}

bool ChangingPlayer::canTakeOff() const
{
    // The last step may still be drawn, from its beginning on.
    return before <= 0.f && now <= 0.f && !isAway && peeledBefore >= 1.f;
}

void ChangingPlayer::leaveGround()
{
    treading.start(walker().frame(), player->velocity());
    isOffGround = true;
    letGoOfGround();
}

void ChangingPlayer::treadAir(float seconds)
{
    treading.step(player->liftedPerson(), seconds);
}

void ChangingPlayer::standInAir()
{
    treading.stand(player->liftedPerson());
}

bool ChangingPlayer::comeDown(const Frame& where)
{
    if (!player->comeDown(where))
        return false;

    backOnGround();
    return true;
}

void ChangingPlayer::standStill()
{
    player->standStill();
    backOnGround();
}

void ChangingPlayer::backOnGround()
{
    isOffGround = false;
    before = now;
    backs = false;
    shownNow = walker().frame();
    shownBefore = shownNow;
}

void ChangingPlayer::setLizardScale(float metresPerUnit)
{
    scaleWanted = metresPerUnit;
    matchScale();
}

void ChangingPlayer::matchScale()
{
    // The last step may still be drawn, from its beginning on.
    auto isPerson = before <= 0.f && now <= 0.f && !isOffGround;

    if (scaleWanted && isPerson && player->setLizardSize(*scaleWanted))
        scaleWanted.reset();
}

Travel ChangingPlayer::walk(const Vec3& wish,
                            const Vector<Frame>& others,
                            float seconds)
{
    const auto& from = walker().surfacePoint();

    // Stairs and curves slow a person down, but hardly an animal on all fours.
    auto pace = mix(paces->shareOn(from.patch), 1.f, now);

    // Where there is little way to change in, they take more time over it.
    if (!isGrounds && changesWithin < metresToChange)
        pace *= 1.f - slowedByShortChange * 4.f * now * (1.f - now);

    auto way = wayRoundOthers(walker().frame(), wish * pace, others);

    before = now;
    wasGrounds = isGrounds;
    placeBefore = placeOf(from);
    mostWalked = fastestWalk * seconds;

    isStepping = true;
    auto travel = player->step(way, seconds);
    isStepping = false;

    now = player->change();

    auto here = walker().frame();
    auto gone = here.position - travel.mapped.pointToWorld(placeBefore);
    backs = now > 0.f && dot(gone, here.forward) < 0.f;

    if (!isGrounds && !wanted && now == groundForm(walker().surfacePoint()))
        isGrounds = true;

    return travel;
}

Travel ChangingPlayer::step(const Vec3& wish,
                            const Vector<Frame>& others,
                            float seconds,
                            const std::optional<PlayerHold>& hold)
{
    matchScale();
    peeledBefore = peeled;

    if (hold.has_value() != isHeld || std::exchange(hasLanded, false))
    {
        auto ground = hold ? hold->frame : walker().frame();
        offsetAtFirst = ground.inverse() * shownNow;
        offsetNow = offsetAtFirst;
        settled = nearlyEqual(offsetAtFirst, {}, 1.e-5f) ? 1.f : 0.f;
        isHeld = hold.has_value();
    }

    auto travel = walk(hold ? Vec3 {} : wish, others, seconds);
    auto ground = hold ? hold->frame : walker().frame();
    surface = hold ? hold->surface : nullptr;
    isAway = isHeld || settled < 1.f;
    settle(ground, seconds);
    peeled = std::min(1.f, peeled + seconds / peelSeconds);

    if (!isAway)
        return travel;

    // Whoever follows it goes by what is seen.
    travel.mapped = {};
    travel.carried = shownNow * shownBefore.inverse();
    travel.distance = distance(shownNow.position, shownBefore.position);
    return travel;
}

void ChangingPlayer::settle(const Frame& ground, float seconds)
{
    settled = std::min(1.f, settled + seconds / settleSeconds);
    offsetBefore = offsetNow;
    offsetNow =
        settled < 1.f ? interpolate(offsetAtFirst, {}, ease(settled)) : Frame {};
    shownBefore = shownNow;
    shownNow = settled < 1.f ? ground * offsetNow : ground;
}

bool ChangingPlayer::retreat()
{
    if (isAway)
        return false;

    before = now;
    wasGrounds = isGrounds;

    if (!player->retreat())
        return false;

    now = player->change();
    before = now;
    shownNow = walker().frame();
    shownBefore = shownNow;
    return true;
}

bool ChangingPlayer::hasGround(const Frame& here) const
{
    return isSameGround(*network, walker().surfacePoint(), here);
}

bool ChangingPlayer::canLand() const
{
    return landing
           && isSameGround(
               *network, landing->walker().surfacePoint(), landingFrame);
}

void ChangingPlayer::rememberLying()
{
    lying = made;
    placeVertices(1.f, lying);
}

void ChangingPlayer::land()
{
    player = std::move(landing);
    peeledBefore = 0.f;
    peeled = 0.f;
    before = 1.f;
    now = 1.f;
    changesWithin = landingChangesWithin;
    wanted.reset();
    isGrounds = false;
    wasGrounds = false;
    hasLanded = true;
}

void ChangingPlayer::placeVertices(float blend, Vector<MeshVertex>& vertices) const
{
    auto toBody = player->frame(blend).inverse() * madeAt.transform;
    auto toShown = interpolate(shownBefore, shownNow, blend);

    if (surface)
        toBody = interpolate(offsetBefore, offsetNow, blend) * toBody;

    for (auto& vertex: vertices)
    {
        auto place = toBody.pointToWorld(vertex.position);
        auto under = toShown;

        if (surface)
        {
            under = surface({place.x, -place.z}, blend);
            place = {0.f, place.y, 0.f};
        }

        auto turned = [&](const Vec3& direction)
        { return under.directionToWorld(toBody.directionToWorld(direction)); };

        vertex.position = under.pointToWorld(place);
        vertex.normal = turned(vertex.normal);
        vertex.markDirection = turned(vertex.markDirection);
    }

    if (peeledBefore >= 1.f || lying.size() != vertices.size())
        return;

    auto off = ease(mix(peeledBefore, peeled, blend));

    for (auto index = 0; index < vertices.size(); ++index)
    {
        auto& vertex = vertices[index];
        const auto& from = lying[index];
        vertex.position = lerp(from.position, vertex.position, off);

        auto normal = lerp(from.normal, vertex.normal, off);
        auto mark = lerp(from.markDirection, vertex.markDirection, off);
        vertex.normal = length(normal) > 0.01f ? normalize(normal) : vertex.normal;
        vertex.markDirection =
            length(mark) > 0.01f ? normalize(mark) : vertex.markDirection;
    }
}

int ChangingPlayer::bend(float blend, Vector<MeshData>& meshes)
{
    blendDrawn = blend;
    auto bent = player->bend(blend, meshes);
    blendDrawn = 1.f;

    if (bent >= 0)
    {
        auto instances = Vector<MeshInstance> {};
        player->addInstances(instances);
        madeAt = instances[0];
        made = meshes[bent].vertices;
    }

    if (madeAt.meshIndex < 0)
        return bent;

    auto& mesh = meshes[madeAt.meshIndex];
    auto isReshaped = surface || peeledBefore < 1.f;

    if (isReshaped)
    {
        mesh.vertices = made;
        placeVertices(blend, mesh.vertices);
        drawnAt = {madeAt.meshIndex, {}};
        wasReshaped = true;
        return madeAt.meshIndex;
    }

    if (std::exchange(wasReshaped, false) && bent < 0)
    {
        mesh.vertices = made;
        bent = madeAt.meshIndex;
    }

    drawnAt = madeAt;

    if (isAway)
        drawnAt.transform = interpolate(shownBefore, shownNow, blend)
                            * player->frame(blend).inverse() * madeAt.transform;

    return bent;
}

void ChangingPlayer::addMeshes(Vector<MeshData>& meshes)
{
    player->addMeshes(meshes);

    if (landing)
        landing->addMeshes(meshes);
}

void ChangingPlayer::addInstances(Vector<MeshInstance>& instances) const
{
    if (drawnAt.meshIndex >= 0)
        instances.add(drawnAt);
}
} // namespace MissingFigure
