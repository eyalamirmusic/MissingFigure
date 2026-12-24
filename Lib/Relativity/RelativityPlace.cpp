#include "RelativityPlace.h"

#include "PlayableRelativity.h"

namespace MissingFigure
{
RelativityPlace::RelativityPlace(const CameraView& viewToUse)
    : view(viewToUse)
{
    const auto& scene = relativityScene();
    placeMeshes.staticMesh = scene.staticMesh;

    for (const auto& door: scene.doors)
        addDrawn(door.leaf, door.placement);

    for (const auto& figure: scene.figures)
    {
        auto inhabitant = PosedFigure {figure};
        addDrawn(inhabitant.mesh(), figure.frame);

        if (figure.propObjectId != 0)
            addDrawn(inhabitant.prop(), figure.frame * inhabitant.propFrame());
    }
}

void RelativityPlace::addDrawn(const MeshData& mesh, const Frame& frame)
{
    shown.add({placeMeshes.dynamicMeshes.size(), frame});
    placeMeshes.dynamicMeshes.add(mesh);
}

void RelativityPlace::look(const Vec2& turnBy)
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

    result.frame = {eye * courtUnit, cross(upright.right(), forward), forward};
    result.verticalFov = radians(fovDegrees);
    return result;
}

NamedView
    namedView(const char* name, const char* description, const CameraView& view)
{
    return {name, description, [view] { return makeRelativityPlace(view); }};
}

NamedView guidedView(const char* name,
                     const char* description,
                     const Vector<RouteStop>& stops)
{
    return {name,
            description,
            [stops]
            {
                auto* place = new PlayableRelativity;
                auto opened = OwningPointer<Place> {place};
                place->walkByItself(stops);
                return opened;
            }};
}
} // namespace

OwningPointer<Place> makeRelativityPlace(const CameraView& view)
{
    return OwningPointer<Place> {new RelativityPlace(view)};
}

const Vector<NamedView>& relativityNamedViews()
{
    static const auto views = Vector<NamedView> {
        {"relativity",
         "The court and its people, as the print has them, to walk about in",
         [] { return OwningPointer<Place> {new PlayableRelativity}; }},
        guidedView("relativity-cove",
                   "The same, walked over the cove to the shared stair",
                   overTheCove()),
        guidedView("relativity-underside",
                   "The same, walked up the steps under the right flight",
                   underTheRightFlight()),
        guidedView("relativity-book",
                   "The same, walked up to the back of the reader's book",
                   walkTo("exit.book")),
        guidedView("relativity-book-door",
                   "The same, walked to the shut door behind the reader",
                   walkTo("exit.book.door")),
        guidedView("relativity-mill",
                   "The same, walked through the low door toward the mill",
                   walkTo("exit.mill")),
        guidedView("relativity-diners",
                   "The same, walked round to the diners' garden",
                   walkTo("garden")),
        guidedView("relativity-terrace",
                   "The same, walked into the diners' garden and onto the terrace",
                   toTheTerrace()),
        namedView("relativity-still",
                  "The opening instant, held",
                  courtReferenceView()),
        namedView("relativity-behind",
                  "The same instant from the far landing, looking back",
                  viewFrom({9.f, 26.5f, 17.f}, {-9.f, 13.f, 3.f}, 70.f)),
        namedView("relativity-garden",
                  "The court through the diners' opening",
                  viewFrom({24.f, 8.f, 17.5f}, {4.f, 13.f, 14.5f}, 60.f))};

    return views;
}
} // namespace MissingFigure
