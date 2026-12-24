#include "LizardPlayer.h"

#include <Figures/Curves.h>

namespace MissingFigure
{
LizardPlayer::LizardPlayer(const SurfaceNetwork& networkToUse,
                           const WalkerPose& start,
                           const LizardLook& look,
                           float metresPerUnitToUse,
                           const BodyFields& fieldsToUse)
    : fields(fieldsToUse)
    , metresPerUnit(metresPerUnitToUse)
    , steering(networkToUse, start)
    , lizard(networkToUse, look)
{
    lizard.stand(steering.placeAt(1.f), metresPerUnit);
}

Travel LizardPlayer::step(const Vec3& wish, float seconds)
{
    auto steered = steering.step(wish, Handling::lizard(metresPerUnit), seconds);
    auto wasSettled = lizard.gait().isSettled();
    lizard.advance(steering.placeAt(1.f), steered, metresPerUnit, seconds);

    plantCount = 0;

    for (const auto& plant: lizard.gait().footPlants())
        if (plantCount < mostPlants)
            plants[plantCount++] = {
                plant.limb, lizard.plantPosition(plant), plant.strength};

    if (!steering.isStill() || !wasSettled)
        isDrawn = false;

    return steered.travel;
}

bool LizardPlayer::retreat()
{
    if (!steering.retreat())
        return false;

    lizard.stand(steering.placeAt(1.f), metresPerUnit);
    plantCount = 0;
    isDrawn = false;
    return true;
}

CameraHints LizardPlayer::hintsFor(float metresPerUnit, float flatness)
{
    // Lower behind an animal, and higher over a drawing, which would otherwise
    // close up to a line.
    return {.focusHeight = mix(0.45f, 0.15f, flatness) * metresPerUnit,
            .distance = 6.f * metresPerUnit,
            .pitch = mix(radians(-19.f), radians(-36.f), flatness)};
}

CameraHints LizardPlayer::cameraHints(float blend) const
{
    auto place = steering.placeAt(blend);
    return hintsFor(metresPerUnit, clamp01(fields.flatnessAt(place.point)));
}

void LizardPlayer::addMeshes(Vector<MeshData>& meshes)
{
    meshIndex = meshes.size();
    meshes.add(lizard.data());
    isDrawn = false;
}

int LizardPlayer::bend(float blend, Vector<MeshData>& meshes)
{
    if (isDrawn || meshIndex < 0)
        return -1;

    auto place = steering.placeAt(blend);
    meshes[meshIndex].vertices = lizard.bend(place, fields).vertices;

    for (auto& vertex: meshes[meshIndex].vertices)
    {
        vertex.position *= lizard.scale();
        vertex.surface = vertex.surface * lizard.scale();
    }

    drawnAt = place.frame * lizard.bodySpace(place.frame);
    isDrawn = steering.isStill() && lizard.gait().isSettled();
    return meshIndex;
}

void LizardPlayer::addInstances(Vector<MeshInstance>& instances) const
{
    if (meshIndex >= 0)
        instances.add({meshIndex, drawnAt});
}

Span<const BodyPlant> LizardPlayer::footPlants() const
{
    return {plants.data(), (std::size_t) plantCount};
}

float LizardPlayer::flatness() const
{
    return clamp01(fields.flatnessAt(steering.walker().surfacePoint()));
}
} // namespace MissingFigure
