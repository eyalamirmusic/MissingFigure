#include "PlaceRegistry.h"

#include "RegisteredViews.h"

namespace MissingFigure
{
const Vector<NamedView>& namedViews()
{
    static const auto views = collectRegisteredViews();
    return views;
}

const NamedView* findNamedView(std::string_view name)
{
    for (const auto& view: namedViews())
        if (view.name == name)
            return &view;

    return nullptr;
}
} // namespace MissingFigure
