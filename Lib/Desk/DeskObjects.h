#pragma once

#include <Core/MeshData.h>

namespace MissingFigure
{
// Each object of the still life carries its own id. The page's tiles have theirs
// from firstPageTileObjectId on.
enum class DeskObject : std::uint32_t
{
    Desk = 1,
    Sketchbook,
    BigBook,
    SmallBook,
    SetSquare,
    Dodecahedron,
    Vessel,
    LightBox,
    Packet,
    Spool,
    Bottle,
    Glass,
    PlantPot,
    Gravel,
    Cactus,
    Aloe,
    Matchbook,
    Room
};

// Tones are the print's own, lightest paper 0.84. Medium::Paper is grain without a
// direction, whatever the thing is made of; the others are hatched.

void addDesk(MeshData& mesh);

// The floor the desk stands on, four walls and a ceiling, out of the print's view.
void addRoom(MeshData& mesh);

// Without its drawing: see PagePattern.h.
void addSketchbook(MeshData& mesh);

// DeskLayout::marginStrip(), with a line ruled along either side. Not in the print.
void addPageMargin(MeshData& mesh);

void addBigBook(MeshData& mesh);
void addSmallBook(MeshData& mesh);
void addSetSquare(MeshData& mesh);
void addDodecahedron(MeshData& mesh);

// With the light box, the dark packet and the spool standing in it.
void addVessel(MeshData& mesh);

void addBottle(MeshData& mesh);
void addGlass(MeshData& mesh);

// With its gravel, the cactus and the aloe.
void addPlantPot(MeshData& mesh);

void addMatchbook(MeshData& mesh);
} // namespace MissingFigure
