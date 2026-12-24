#include "Crossing.h"

#include <cassert>

namespace MissingFigure
{
namespace
{
// The court's low door, and the canal's lower one, which has a surround of its own.
Vestibule lowDoor()
{
    return {{.name = "mill"},
            {.name = "door",
             .height = 1.72f,
             .setBack = 0.03f,
             .clearance = 0.005f,
             .cutBeyond = 0.15f,
             .lintelLeeway = 0.1f,
             .hasLeaf = true}};
}
} // namespace

const Vector<PlaceCrossing>& placeCrossings()
{
    static const auto all = Vector<PlaceCrossing> {
        {.path = "low-door",
         .from = {"court", "exit.mill"},
         .to = {"canal", "door.relativity"},
         .vestibule = lowDoor(),
         .isActive = true},

        // From the room behind the reader to the head of the book stair. The doors'
        // names begin as the patches of the places they are part of do in the
        // WorldGraph.
        {.path = "book-landing",
         .from = {"court", "exit.book.door"},
         .to = {"desk", "passage.court"},
         .vestibule = {{.name = "reader"}, {.name = "gutter"}},
         .isActive = true},

        // Out from under the page's edge to the page on the canal's shore.
        {.path = "margin-shore",
         .from = {"desk", "margin"},
         .to = {"canal", "margin.desk"},
         .vestibule = {{.name = "margin"}, {.name = "shore"}},
         .isActive = true},

        // Through the shed behind the mill yard to the barn in the fields, whose eaves
        // hang over its door.
        {.path = "field-shed",
         .from = {"canal", "exit.fields"},
         .to = {"fields", "yard"},
         .vestibule = {{.name = "mill.shed"},
                       {.name = "fields.barn", .cutBeyond = 0.35f, .hasLeaf = true}},
         .isActive = true}};

    return all;
}

const PlaceCrossing& placeCrossing(std::string_view path)
{
    const auto& all = placeCrossings();
    auto index = all.getIndexIf([&](const PlaceCrossing& crossing)
                                { return crossing.path == path; });
    assert(index >= 0);
    return all[index];
}
} // namespace MissingFigure
