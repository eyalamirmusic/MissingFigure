#include <Places/PlaceRegistry.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace MissingFigure;

auto tViewsOpen = test("NamedViews/everyViewOpensWithSomethingToDraw") = []
{
    for (const auto& view: namedViews())
    {
        auto place = view.open();

        check(!place->meshes().staticMesh.isEmpty());

        for (const auto& instance: place->instances(1.f))
            check(instance.meshIndex < place->meshes().dynamicMeshes.size());
    }
};

// Finding the view itself also shows that no two share a name.
auto tViewsFound = test("NamedViews/everyViewIsFoundByItsOwnName") = []
{
    for (const auto& view: namedViews())
        check(findNamedView(view.name) == &view);

    check(findNamedView("no such view") == nullptr);
};

auto tPlacesListed = test("NamedViews/relativityComesFirstAndTheDeskIsListed") = []
{
    check(namedViews().front().name == "relativity");
    check(findNamedView("stair") != nullptr);
    check(findNamedView("reptiles") != nullptr);
};
