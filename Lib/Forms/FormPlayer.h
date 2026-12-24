#pragma once

#include "FormChange.h"
#include "SurfaceLizard.h"

namespace MissingFigure
{
struct FormLooks
{
    FigureLook person {.hasCuffMark = true, .objectId = 900};

    // Darker in ink than any of a page's three grays, so it is never lost there.
    LizardLook lizard {.pageTone = 0.3f, .objectId = 900, .hasForkMark = true};
    FormSizes sizes;
};

// The player in every form there is: a person where fields.change is 0, a lizard
// where it is 1, and between them on the way from one to the other, exactly as far
// as they have walked. It can stop, stay or turn back anywhere.
class FormPlayer final : public PlayerBody
{
public:
    // The network must outlive it. Takes about half a second to make.
    FormPlayer(const SurfaceNetwork& networkToUse,
               const WalkerPose& start,
               const FormLooks& looks,
               const BodyFields& fieldsToUse);

    Travel step(const Vec3& wish, float seconds) override;
    bool retreat() override;

    const Walker& walker() const override { return steering.walker(); }
    Frame frame(float blend) const override { return steering.placeAt(blend).frame; }
    CameraHints cameraHints(float blend) const override;

    // Three: the person, the skin between, and the lizard.
    void addMeshes(Vector<MeshData>& meshes) override;
    int bend(float blend, Vector<MeshData>& meshes) override;
    void addInstances(Vector<MeshInstance>& instances) const override;

    Span<const BodyPlant> footPlants() const override;
    float flatness() const override;
    float change() const override { return progress; }
    Frame leftForefoot() const override;

    const FormChange& form() const { return forms; }

    // False, changing nothing, unless it is wholly a person, who looks the same
    // whatever the lizard's size.
    bool setLizardSize(float metresPerUnit);

    // The person's own walk, which is what is drawn where change() is 0.
    const Figure& walkingPerson() const { return person; }

    // While wholly a person, for whoever takes them off the ground: the body to move
    // about meanwhile, and then one of the two below before the next step.
    Figure& liftedPerson() { return person; }
    const Vec3& velocity() const { return steering.currentVelocity(); }

    // Standing where the ground was left, or on the ground right under there; false
    // when there is none.
    void standStill();
    bool comeDown(const Frame& where);

private:
    enum class Form
    {
        Person,
        Between,
        Lizard
    };

    static Form formAt(float progressHere);

    void stand();
    void walkOn(const Steered& steered, float seconds);
    void shiftGrips(const Steered& steered);
    void addPlants();
    FormStance stanceAt(const Steering::Place& place, float blend) const;

    // How far each limb may at most be, or must at least be, in step with the
    // lizard, so that both ends of the change are clean.
    float clampedGrip(float grip) const;

    BodyFields fields;
    Steering steering;
    FormChange forms;
    Figure person;
    SurfaceLizard lizard;

    // Where the last step ended.
    float progress = 0.f;
    FigurePose poseBefore;
    PerFormLimb<float> grips;

    // By shoe: in the air in the person's walk, and in the lizard's.
    struct Lifted
    {
        bool inWalk = false;
        bool inCrawl = false;
    };

    Lifted liftedNow(int shoe) const;

    Array<Lifted, 2> lifted;

    static constexpr auto mostPlants = 16;
    Array<BodyPlant, mostPlants> plants;
    int plantCount = 0;

    int firstMesh = -1;
    int drawn = -1;
    Frame drawnAt;
    bool isDrawn = false;
};
} // namespace MissingFigure
