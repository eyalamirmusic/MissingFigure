#include "NamedViews.h"

#include "StairStudy.h"

namespace MissingFigure
{
namespace
{
OwningPointer<Place> openStairStudy(const OrbitCamera& camera)
{
    return OwningPointer<Place> {new StairStudy(camera)};
}

Vector<NamedView> buildStairStudyViews()
{
    auto views = Vector<NamedView> {};

    views.add({"stair",
               "The bring-up stair from its foot",
               [] { return openStairStudy(StairStudy::defaultCamera()); }});

    views.add({"stair-underside",
               "The same stair from below and behind",
               []
               {
                   auto camera = StairStudy::defaultCamera();
                   camera.setYawAndPitch(radians(140.f), radians(4.f));
                   camera.setDistance(5.5f);
                   return openStairStudy(camera);
               }});

    views.add({"stair-sideways",
               "The same stair with down toward the left",
               []
               {
                   auto camera = StairStudy::defaultCamera();
                   camera.setUp({1.f, 0.f, 0.f});
                   camera.setYawAndPitch(radians(-38.f), radians(-16.f));
                   return openStairStudy(camera);
               }});

    return views;
}
} // namespace

const Vector<NamedView>& stairStudyNamedViews()
{
    static const auto views = buildStairStudyViews();
    return views;
}
} // namespace MissingFigure
