#include "FieldsLandPlace.h"

#include "FieldsFlocks.h"
#include "FieldsLand.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
class FieldsLandPlace final : public Place
{
public:
    explicit FieldsLandPlace(const CameraView& viewToUse)
        : view(viewToUse)
    {
        addFieldsSky(placeMeshes.staticMesh);
        addFieldsLand(placeMeshes.staticMesh);
        addFieldsBuildings(placeMeshes.staticMesh);
        placeMeshes.dynamicMeshes = flocks.meshes(0.f);
    }

    const PlaceMeshes& meshes() const override { return placeMeshes; }

    void step(const PlayerInput&, float seconds) override
    {
        elapsedBefore = elapsed;
        elapsed += seconds;
    }

    Vector<int> bendMeshes(float blend) override
    {
        auto seconds = std::lerp(elapsedBefore, elapsed, blend);
        auto changed = Vector<int> {};

        if (seconds == posedAt)
            return changed;

        posedAt = seconds;
        flocks.pose(seconds, placeMeshes.dynamicMeshes);

        for (auto index = 0; index < placeMeshes.dynamicMeshes.size(); ++index)
            changed.add(index);

        return changed;
    }

    void look(const Vec2& turnBy) override
    {
        turned.x += turnBy.x;
        turned.y = std::clamp(turned.y + turnBy.y, -1.2f, 1.2f);
    }

    // Nothing is orbited, so closer is straight ahead.
    void scaleDistance(float factor) override
    {
        constexpr auto stride = 100.f;
        ahead += (1.f - factor) * stride;
    }

    CameraView cameraView(float) const override
    {
        auto result = view;
        result.frame = view.frame.turnedAbout({0.f, 1.f, 0.f}, turned.x);
        result.frame = result.frame.turnedAbout(result.frame.right(), turned.y)
                           .orthonormalized();
        result.frame.position += view.frame.forward * ahead;
        return result;
    }

    Vector<MeshInstance> instances(float) const override
    {
        return flocks.instances(posedAt);
    }

    // Day and night lie under one light, so both are in the inks alone.
    SceneLight light() const override
    {
        return {.towardLight = fieldsTowardLight, .shadowStrength = 0.f};
    }

private:
    PlaceMeshes placeMeshes;
    CameraView view;
    Vec2 turned;
    float ahead = 0.f;

    FieldsFlocks flocks;
    float elapsedBefore = 0.f;
    float elapsed = 0.f;
    float posedAt = 0.f;
};

CameraView cameraToward(const Vec3& eye, const Vec3& target, float fov, float near)
{
    auto forward = normalize(target - eye);
    auto right = normalize(cross(forward, {0.f, 1.f, 0.f}));

    auto camera = CameraView {};
    camera.frame.position = eye;
    camera.frame.forward = forward;
    camera.frame.up = cross(right, forward);
    camera.verticalFov = radians(fov);
    camera.nearPlane = near;
    camera.farPlane = FieldsLayout::farPlane;
    return camera;
}
} // namespace

OwningPointer<Place> makeFieldsLandPlace(const CameraView& view)
{
    return OwningPointer<Place> {new FieldsLandPlace(view)};
}

CameraView fieldsDikeCamera(bool isNight)
{
    const auto& dikes = fieldsLayout().innerDike;
    auto side = isNight ? 1.f : -1.f;

    auto crestNear = [&](float planZ)
    {
        auto place = std::find_if(dikes.begin(),
                                  dikes.end() - 1,
                                  [&](const RiverDike& dike)
                                  { return dike.waterside.y < fieldsPlan(planZ); });
        auto middle = (place->crestNear + place->crestFar) * 0.5f;
        return Vec3 {middle.x * side, place->height, middle.y};
    };

    constexpr auto eyes = Vec3 {0.f, 1.7f, 0.f};
    return cameraToward(crestNear(-160.f) + eyes,
                        crestNear(-290.f) + eyes,
                        55.f,
                        FieldsLayout::closestNearPlane);
}

CameraView fieldsFlightCamera()
{
    return cameraToward({-60.f, 60.f, -120.f}, {120.f, 0.f, -420.f}, 60.f, 1.f);
}

CameraView fieldsRisingCamera()
{
    return cameraToward({135.f, 112.f, -40.f}, {0.f, 92.f, -40.f}, 65.f, 1.f);
}

CameraView fieldsRidgeCamera()
{
    return cameraToward({-14.f, 6.7f, -215.f}, {0.f, 48.f, -90.f}, 65.f, 0.25f);
}
} // namespace MissingFigure
