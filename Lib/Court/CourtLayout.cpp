#include "CourtLayout.h"

#include "CourtParts.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
template <typename T>
const T* findNamed(const Vector<T>& items, std::string_view id)
{
    for (const auto& item: items)
        if (item.id == id)
            return &item;

    return nullptr;
}

CourtLayout buildLayout()
{
    auto layout = CourtLayout {};
    auto builder = CourtBuilder {layout};

    addCourtStairs(builder);
    addCourtWalls(builder);
    addCourtOpenings(builder);
    addCourtRails(builder);
    addCourtSurroundings(builder);
    addBookDoor(builder);

    addCourtSurfaces(layout);
    addCourtAnchors(layout);

    return layout;
}
} // namespace

Vec3 CourtFlight::pointOn(int step, float acrossFromMiddle, float alongStep) const
{
    return foot.pointAlong(
        acrossFromMiddle, rise * (float) (step + 1), run * (float) step + alongStep);
}

Frame CourtCove::frameAt(float amount, float across) const
{
    auto angle = halfPi * amount;
    auto sine = std::sin(angle);
    auto cosine = std::cos(angle);

    return {start.pointAlong(across, radius * (1.f - cosine), radius * sine),
            start.up * cosine - start.forward * sine,
            start.forward * cosine + start.up * sine};
}

const CourtFloor* CourtLayout::findFloor(std::string_view id) const
{
    return findNamed(floors, id);
}

const CourtFlight* CourtLayout::findFlight(std::string_view id) const
{
    return findNamed(flights, id);
}

const CourtAnchor* CourtLayout::findAnchor(std::string_view id) const
{
    return findNamed(anchors, id);
}

const CourtLayout& courtLayout()
{
    static const auto layout = buildLayout();
    return layout;
}

CameraView courtReferenceView(float aspect)
{
    auto eye = Vec3 {-27.2f, -6.1f, 36.5f};
    auto target = Vec3 {1.21f, 17.75f, 6.04f};
    auto forward = normalize(target - eye);

    auto view = CameraView {};
    view.frame = Frame::fromUpAndForward(eye * courtUnit, {0.f, 1.f, 0.f}, forward);

    // Looks up; then a slight roll that raises the picture's right side.
    auto right = view.frame.right();
    view.frame = {eye * courtUnit, cross(right, forward), forward};
    view.frame = view.frame.turnedAbout(forward, radians(-0.7f));

    auto halfHeight = std::tan(radians(49.3f) * 0.5f);
    auto narrowing = std::max(1.f, courtReferenceAspect / aspect);

    view.verticalFov = 2.f * std::atan(halfHeight * narrowing);
    view.nearPlane = 0.1f;
    view.farPlane = 120.f;
    return view;
}

SceneLight courtLight()
{
    return {.towardLight = {-0.45f, 0.6f, 0.65f},
            .shadowLevel = 0.61f,
            .shadowStrength = 0.12f,
            .shadowSoftness = 0.12f};
}
} // namespace MissingFigure
