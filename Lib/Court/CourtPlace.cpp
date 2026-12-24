#include "CourtPlace.h"

namespace MissingFigure
{
CourtPlace::CourtPlace(const CameraView& viewToUse)
    : view(viewToUse)
{
    placeMeshes.staticMesh = courtLayout().mesh;
}

void CourtPlace::look(const Vec2& turnBy)
{
    view.frame = view.frame.turnedAbout({0.f, 1.f, 0.f}, turnBy.x)
                     .turnedAbout(view.frame.right(), turnBy.y);
}

namespace
{
// In the study's units.
CameraView viewFrom(const Vec3& eye, const Vec3& target, float fovDegrees)
{
    auto result = courtReferenceView();
    auto forward = normalize(target - eye);
    auto upright =
        Frame::fromUpAndForward(eye * courtUnit, {0.f, 1.f, 0.f}, forward);
    auto right = upright.right();

    result.frame = {eye * courtUnit, cross(right, forward), forward};
    result.verticalFov = radians(fovDegrees);
    return result;
}

NamedView
    namedView(const char* name, const char* description, const CameraView& view)
{
    return {name, description, [view] { return makeCourtPlace(view); }};
}
} // namespace

OwningPointer<Place> makeCourtPlace(const CameraView& view)
{
    return OwningPointer<Place> {new CourtPlace(view)};
}

const Vector<NamedView>& courtNamedViews()
{
    static const auto views = Vector<NamedView> {
        namedView(
            "relativity", "The court, seen as the print is", courtReferenceView()),
        namedView("relativity-inside",
                  "The court from the left landing",
                  viewFrom({-15.f, 20.6f, -3.f}, {1.f, 13.f, 5.f}, 80.f)),
        namedView("relativity-behind",
                  "The court's near walls and cove, from the near stair",
                  viewFrom({-4.f, 3.f, 14.f}, {6.f, -5.f, 43.f}, 70.f)),
        namedView("relativity-above",
                  "The court from over its near corner",
                  viewFrom({-50.f, 62.f, 78.f}, {-4.f, 8.f, 14.f}, 45.f))};

    return views;
}
} // namespace MissingFigure
