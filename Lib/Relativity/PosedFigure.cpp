#include "PosedFigure.h"

#include <Figures/Curves.h>
#include <Figures/Props.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto approachSpeed = 0.95f;
constexpr auto secondsPerStep = 1.f / 120.f;

// From the wrist to the middle of the palm, and from there to its skin.
constexpr auto palmReach = 0.075f;
constexpr auto palmDepth = 0.022f;

// Of the pelvis over a straight leg's sole, for the default stature.
constexpr auto standingPelvis = 0.91f;

LowerBodyTargets standingOn(const RelativityFigure& about,
                            const FigureSkeleton& skeleton,
                            LowerBodyTargets lower)
{
    auto size = skeleton.scale();
    auto middle = Vec3 {};

    for (const auto& step: about.steps)
    {
        auto sole = about.frame.pointToLocal(step.point);
        auto& foot = lower.feet[(int) step.side];
        foot = {.ankle = sole + Vec3 {0.f, skeleton.ankleHeight(), 0.f},
                .rotation = turnY(-signOf(step.side) * radians(9.f)),
                .kneeToward = {signOf(step.side) * 0.12f, 0.2f, -1.f}};
        foot.toes = foot.rotation;
        middle = middle + sole * (1.f / (float) about.steps.size());
    }

    auto bearing = about.frame.pointToLocal(about.steps.front().point);
    lower.pelvis = lerp(bearing, middle, 0.45f);
    lower.pelvis.y = bearing.y + standingPelvis * size;
    lower.pelvisRotation = turnX(-radians(4.f));
    return lower;
}

// A closed bell of folds from the waist down, in the figure's own frame.
void addSkirt(MeshData& mesh, const Vec3& waist, const FigureLook& look, float size)
{
    constexpr auto sides = 48;
    constexpr auto rings = 9;
    auto style = SurfaceStyle {
        .tone = look.topTone, .medium = Medium::Cloth, .objectId = look.objectId};
    auto hem = 0.13f * size;

    auto pointAt = [&](int ring, int side)
    {
        auto down = (float) ring / (float) (rings - 1);
        auto angle = twoPi * (float) side / (float) sides;
        auto fold = 1.f + 0.07f * down * std::sin(angle * 9.f);
        auto radius = (0.15f + 0.15f * ease(down * 0.8f) + 0.04f * down) * size;
        return Vec3 {waist.x + radius * fold * std::cos(angle),
                     mix(waist.y, hem, down),
                     waist.z + radius * 0.85f * fold * std::sin(angle)};
    };

    auto add = [&](const Vec3& position,
                   const Vec3& normal,
                   const Vec3& marks,
                   const Vec2& surface)
    {
        return mesh.addVertex({position,
                               normal,
                               marks,
                               surface,
                               style.tone,
                               (std::uint32_t) style.medium,
                               style.objectId});
    };

    auto first = (std::uint32_t) mesh.vertices.size();

    for (auto ring = 0; ring < rings; ++ring)
        for (auto side = 0; side <= sides; ++side)
        {
            auto here = pointAt(ring, side % sides);
            auto round = normalize(pointAt(ring, (side + 1) % sides)
                                   - pointAt(ring, (side + sides - 1) % sides));
            auto down =
                normalize(pointAt(std::min(ring + 1, rings - 1), side % sides)
                          - pointAt(std::max(ring - 1, 0), side % sides));
            add(here,
                normalize(cross(down, round) * -1.f),
                round,
                {0.2f * twoPi * (float) side / (float) sides, here.y});
        }

    auto at = [&](int ring, int side)
    { return first + (std::uint32_t) (ring * (sides + 1) + side); };

    for (auto ring = 0; ring + 1 < rings; ++ring)
        for (auto side = 0; side < sides; ++side)
        {
            mesh.addTriangle(at(ring, side), at(ring, side + 1), at(ring + 1, side));
            mesh.addTriangle(
                at(ring, side + 1), at(ring + 1, side + 1), at(ring + 1, side));
        }

    for (auto ring: {0, rings - 1})
    {
        auto normal = Vec3 {0.f, ring == 0 ? 1.f : -1.f, 0.f};
        auto centre = add({waist.x, ring == 0 ? waist.y : hem, waist.z},
                          normal,
                          {1.f, 0.f, 0.f},
                          {});

        for (auto side = 0; side < sides; ++side)
        {
            auto from = pointAt(ring, side);
            auto to = pointAt(ring, (side + 1) % sides);
            auto a = add(from, normal, {1.f, 0.f, 0.f}, {from.x, from.z});
            auto b = add(to, normal, {1.f, 0.f, 0.f}, {to.x, to.z});

            if (ring == 0)
                mesh.addTriangle(centre, b, a);
            else
                mesh.addTriangle(centre, a, b);
        }
    }
}
} // namespace

float heightOverFlight(const CourtFlight& flight,
                       const Frame& frame,
                       float localForward,
                       float localRight)
{
    auto world = frame.pointAlong(localRight, 0.f, localForward);
    auto along = dot(world - flight.foot.position, flight.foot.forward);
    auto step = std::clamp(
        (int) std::floor(along / flight.run + 1.e-4f), -1, flight.stepCount - 1);
    auto level = flight.rise * (float) (step + 1);
    return level - dot(frame.position - flight.foot.position, flight.foot.up);
}

PosedFigure::PosedFigure(const RelativityFigure& descriptionToUse)
    : about(descriptionToUse)
    , body(descriptionToUse.look)
{
    body.setFurniture(about.furniture);
    body.setCompanion(about.companion);
    body.setActivity(about.activity, true);
    walkUp();
    solve();
}

void PosedFigure::walkUp()
{
    const auto* flight = courtLayout().findFlight(about.surface);
    const auto& frame = about.frame;

    // Back along the walk, down or up the slope with it.
    auto frameBefore = [&](float distance)
    {
        auto rise = 0.f;

        if (flight != nullptr)
            rise = dot(frame.forward, flight->foot.forward) * flight->rise
                   / flight->run;

        return frame.movedTo(frame.pointAlong(0.f, -rise * distance, -distance));
    };

    auto place = [&](const Frame& at, auto&& move)
    {
        if (flight == nullptr)
            return move(at, GroundHeight::level());

        auto ground = [&](float forward, float right)
        { return heightOverFlight(*flight, at, forward, right); };

        move(at, GroundHeight {ground});
    };

    place(frameBefore(about.approach),
          [&](const Frame& at, const GroundHeight& ground)
          { body.placeAt(at, ground); });

    auto steps = (int) std::ceil(about.approach / (approachSpeed * secondsPerStep));

    for (auto step = steps - 1; step >= 0; --step)
        place(frameBefore(about.approach * (float) step / (float) steps),
              [&](const Frame& at, const GroundHeight& ground)
              { body.advance(at, secondsPerStep, ground); });
}

void PosedFigure::solve()
{
    const auto& skeleton = body.skeleton();
    const auto& gait = body.gait();
    const auto& bearing = about.bearing;

    auto input = ActivityInput {.activity = about.activity,
                                .furniture = about.furniture,
                                .companion = about.companion,
                                .groundLevel = gait.groundLevel(),
                                .walkAmount = gait.walkAmount(),
                                .armSwing = gait.armSwing(),
                                .climbLean = gait.climbLean()};

    auto targets = BodyTargets {};
    targets.lower = usesOwnLegs(about.activity) ? lowerBodyFor(skeleton, input)
                                                : gait.lowerBody();

    if (!about.steps.empty())
        targets.lower = standingOn(about, skeleton, targets.lower);

    targets.upper = upperBodyFor(skeleton, targets.lower, input);

    auto shoulders =
        PerSide<Vec3> {shoulderPosition(skeleton, targets, Side::Left),
                       shoulderPosition(skeleton, targets, Side::Right)};

    targets.upper.chest = turnY(bearing.turn) * turnZ(-bearing.tilt)
                          * turnX(-bearing.lean) * targets.upper.chest;
    targets.upper.head =
        turnY(bearing.headTurn) * turnX(-bearing.headNod) * targets.upper.head;

    // The arms go with the shoulders.
    for (auto side: {Side::Left, Side::Right})
        targets.upper.hands[(int) side].wrist +=
            shoulderPosition(skeleton, targets, side) - shoulders[(int) side];

    for (const auto& hold: about.holds)
    {
        auto& hand = targets.upper.hands[(int) hold.side];
        auto fingers = normalize(hold.fingers);
        auto palm = normalize(across(hold.palm, fingers));
        auto size = skeleton.scale();

        hand.wrist = about.frame.pointToLocal(hold.point)
                     - (fingers * palmReach + palm * palmDepth) * size;
        hand.rotation = handRotation(skeleton, hold.side, fingers, palm);
        hand.elbowToward = hold.elbow;
        hand.curl = hold.curl;
        hand.thumbCurl = hold.curl * 0.4f;
    }

    posed = solvePose(skeleton, targets);
}

MeshData PosedFigure::mesh() const
{
    auto result = MeshData {};
    writeMesh(posed, result);
    return result;
}

void PosedFigure::writeMesh(const FigurePose& pose, MeshData& mesh) const
{
    body.body().deform(pose, mesh);

    if (about.hasSkirt)
        addSkirt(mesh,
                 body.skeleton().place(pose).position(Joint::Spine),
                 about.look,
                 body.skeleton().scale());
}

MeshData PosedFigure::prop() const
{
    auto result = propMesh(about.activity, about.propObjectId);

    // Paler than Lib/Figures has them, but for the sack: it is as large as its bearer
    // and would be the whitest thing on the wall.
    auto factor = about.activity == Activity::CarrySack ? 0.85f : 1.6f;

    for (auto& vertex: result.vertices)
        vertex.tone *= factor;

    return result;
}

Frame PosedFigure::propFrame() const
{
    auto placed = joints();

    // With a hand on the rail, the other balances the tray.
    if (about.activity == Activity::CarryTray && !about.holds.empty())
    {
        auto free = otherSide(about.holds.front().side);
        auto palm = placed.position(jointOn(free, Joint::LeftHand));
        return Frame::at(palm + Vec3 {0.f, 0.03f, -0.09f});
    }

    return propPlacement(body.skeleton(), placed, about.activity);
}
} // namespace MissingFigure
