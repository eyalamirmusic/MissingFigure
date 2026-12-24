#pragma once

#include "FormPose.h"
#include "PlayerMark.h"

#include <Lizard/LizardMesh.h>

namespace MissingFigure
{
struct FormSizes
{
    // In metres a unit of the lizard library. This large, the lizard's shoulders
    // and hips are as far apart as the person's, and there the two bodies meet.
    static constexpr float matching = 0.49f;

    // The lizard's own size once the change is over.
    float metresPerUnit = 0.32f;

    // Those it may be given later, made ready along with the first.
    Vector<float> others;
};

// All that is particular to one instant of the change, in the walked frame: its
// origin on the ground under the body, up its up, -z ahead, in metres.
struct FormStance
{
    // How the person would be walking here.
    FigurePose walk;

    // Where the lizard's feet are, and how far each hand and shoe has gone over to
    // them.
    PerFormLimb<FormFoot> feet;

    // The lizard here, in a space of its own, and what brings it into this one.
    const MeshData* lizard = nullptr;
    Frame lizardFrame;
    float lizardScale = FormSizes::matching;
};

// A person becoming a lizard as one closed skin. A plain function of its arguments:
// the same progress and stance always give the same mesh, whichever way they were
// come to. At 0 it lies exactly on the person and at 1 exactly on the lizard.
class FormChange
{
public:
    // Matching the two skins takes a while: make it as a place is opened.
    FormChange(const FigureLook& person,
               const LizardLook& lizard,
               const FormSizes& sizesToUse = {});

    // Allocates nothing.
    const MeshData& update(float progress, const FormStance& stance);

    const MeshData& data() const { return mesh; }

    // Changes every form but the person at 0. Slow for a size not in FormSizes.
    void setLizardSize(float metresPerUnit);
    float lizardSize() const { return sizes.metresPerUnit; }

    // Metres a unit for the lizard here; the person shrinks along with it.
    float lizardScale(float progress) const;

    // How far each limb should have gone over to the lizard's foot.
    float gripAt(float progress, LizardLimb limb) const;

    // Someone standing still on level ground.
    FormStance standing(float progress) const;

    const FigureBody& person() const { return body; }

    // The first part of the mesh is the skin; the rest is the small forked mark.
    int skinVertexCount() const { return skin.vertexCount(); }
    int skinTriangleCount() const { return skin.triangleCount(); }

    // Out of the skin under the mark, as last updated.
    Vec3 markNormal() const { return skin.forkNormal(); }

private:
    static constexpr auto stageCount = 512;

    // How far the change has come at even steps of progress, for a lizard this large.
    struct Stages
    {
        float metresPerUnit = 0.f;
        Array<float, stageCount + 1> at;
    };

    // Even steps of progress move the fastest part of the body evenly.
    float stageOf(float progress) const;
    Stages measureStages();

    float scaleAtStage(float stage) const;
    FormStance standingAtStage(float stage) const;
    FormSkinSource placeSkin(float stage, const FormStance& stance);

    FormSizes sizes;
    FigureBody body;
    LizardMesh standingLizard;
    LizardGait standingGait;

    FormSkin skin;
    MeshData personMesh;
    PlayerMark mark;
    MeshData mesh;

    // One for each size there has been, and which is in use.
    Vector<Stages> measured;
    int stagesInUse = 0;
};
} // namespace MissingFigure
