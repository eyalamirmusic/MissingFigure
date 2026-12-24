#include "FormChange.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
LizardSurface levelGround()
{
    return [](const Vec2& offset)
    { return LizardGround {{offset.x, 0.f, -offset.y}}; };
}

FigureLook withoutMark(FigureLook look)
{
    look.hasCuffMark = false;
    return look;
}

float gripStage(float stage, LizardLimb limb)
{
    auto isFore = limb == LizardLimb::LeftFore || limb == LizardLimb::RightFore;
    return isFore ? easeBetween(0.2f, 0.43f, stage)
                  : easeBetween(0.22f, 0.54f, stage);
}
} // namespace

FormChange::FormChange(const FigureLook& person,
                       const LizardLook& lizard,
                       const FormSizes& sizesToUse)
    : sizes(sizesToUse)
    , body(person)
    , standingLizard(lizard)
    , standingGait(levelGround())
    , skin(FigureBody {withoutMark(person)}.restMesh(),
           body.skeleton(),
           standingLizard.update(levelGround(), standingGait, {}),
           lizard)
    , personMesh(body.restMesh())
    , mark(personMesh, FigureBody {withoutMark(person)}.restMesh().vertices.size())
{
    skin.addTo(mesh);
    mark.addTo(mesh);

    for (auto other: sizesToUse.others)
        setLizardSize(other);

    setLizardSize(sizesToUse.metresPerUnit);
}

void FormChange::setLizardSize(float metresPerUnit)
{
    sizes.metresPerUnit = metresPerUnit;
    stagesInUse = measured.getIndexIf(
        [&](const Stages& each) { return each.metresPerUnit == metresPerUnit; });

    if (stagesInUse >= 0)
        return;

    measured.add(measureStages());
    stagesInUse = measured.size() - 1;
}

float FormChange::stageOf(float progress) const
{
    const auto& stages = measured[stagesInUse].at;
    auto position = clamp01(progress) * (float) stageCount;
    auto index = std::min((int) position, stageCount - 1);
    return mix(stages[index], stages[index + 1], position - (float) index);
}

float FormChange::scaleAtStage(float stage) const
{
    return mix(
        FormSizes::matching, sizes.metresPerUnit, easeBetween(0.1f, 1.f, stage));
}

float FormChange::lizardScale(float progress) const
{
    return scaleAtStage(stageOf(progress));
}

float FormChange::gripAt(float progress, LizardLimb limb) const
{
    return gripStage(stageOf(progress), limb);
}

FormStance FormChange::standing(float progress) const
{
    return standingAtStage(stageOf(progress));
}

FormStance FormChange::standingAtStage(float stage) const
{
    auto result = FormStance {};
    result.lizard = &standingLizard.data();
    result.lizardScale = scaleAtStage(stage);

    auto walk = Gait {body.skeleton()};
    walk.placeAt({}, GroundHeight::level());
    auto lower = walk.lowerBody();
    auto upper = upperBodyFor(body.skeleton(), lower, {});
    result.walk = solvePose(body.skeleton(), {upper, lower});

    for (auto limb = 0; limb < lizardLimbCount; ++limb)
    {
        const auto& foot = standingGait.foot((LizardLimb) limb);
        result.feet[limb] = {
            Frame::fromUpAndForward(foot.ground.position * result.lizardScale,
                                    foot.ground.normal,
                                    foot.heading),
            gripStage(stage, (LizardLimb) limb)};
    }

    return result;
}

FormChange::Stages FormChange::measureStages()
{
    auto result = Stages {.metresPerUnit = sizes.metresPerUnit, .at = {}};
    auto& stages = result.at;

    // Finer than the table, and finest at the start, where a straight knee gives
    // way all at once; an elbow does later. Then read back the other way.
    constexpr auto sampleCount = 1000;
    auto moved = Vector<float> {0.f};
    auto before = Vector<Vec3> {};
    auto stageAt = [](float sample)
    { return std::pow(sample / (float) sampleCount, 1.6f); };

    for (auto sample = 0; sample <= sampleCount; ++sample)
    {
        auto stage = stageAt((float) sample);
        placeSkin(stage, standingAtStage(stage));
        const auto& points = skin.points();

        if (sample > 0)
        {
            auto most = 0.f;

            for (auto index = 0; index < points.size(); ++index)
                most = std::max(most, lengthSquared(points[index] - before[index]));

            moved.add(moved.back() + std::sqrt(most));
        }

        before = points;
    }

    auto sample = 0;

    for (auto index = 0; index <= stageCount; ++index)
    {
        auto wanted = moved.back() * (float) index / (float) stageCount;

        while (sample + 1 < sampleCount && moved[sample + 1] < wanted)
            ++sample;

        auto step = moved[sample + 1] - moved[sample];
        auto share = step > 0.f ? clamp01((wanted - moved[sample]) / step) : 0.f;
        stages[index] = stageAt((float) sample + share);
    }

    stages[0] = 0.f;
    stages[stageCount] = 1.f;
    return result;
}

const MeshData& FormChange::update(float progress, const FormStance& stance)
{
    auto stage = stageOf(progress);
    auto source = placeSkin(stage, stance);
    skin.writeMesh(source, stage, mesh);
    mark.place(source, skin, stage, mesh, skin.vertexCount());
    return mesh;
}

FormSkinSource FormChange::placeSkin(float stage, const FormStance& stance)
{
    auto size = stance.lizardScale / FormSizes::matching;

    auto tailLift = 0.f;

    // Past the last of the person there is nothing more to bend.
    if (stage < 1.f)
    {
        const auto& bones = body.skeleton();
        auto pose = poseOnTheWayDown(bones, stance.walk, stance.feet, stage, size);
        body.deform(pose, personMesh);

        // From the seam at the seat to where a lizard's tail begins.
        constexpr auto rootOfTail = 0.25f;
        auto seat = bones.restPosition(Joint::Pelvis).y + pose.pelvisOffset.y;
        tailLift = std::max(0.f, seat * size - rootOfTail * stance.lizardScale)
                   * (1.f - easeBetween(0.5f, 1.f, stage));
    }

    auto source = FormSkinSource {.person = personMesh,
                                  .personScale = size,
                                  .lizard = *stance.lizard,
                                  .lizardFrame = stance.lizardFrame,
                                  .lizardScale = stance.lizardScale,
                                  .tailLift = tailLift};
    skin.placePoints(source, stage);
    return source;
}
} // namespace MissingFigure
