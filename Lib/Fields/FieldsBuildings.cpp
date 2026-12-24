#include "FieldsLand.h"
#include "FieldsTowns.h"

namespace MissingFigure
{
void addFieldsBuildings(MeshData& mesh)
{
    auto town = buildFieldsTown();

    for (auto side: {-1.f, 1.f})
        town.appendTo(mesh, side);
}
} // namespace MissingFigure
