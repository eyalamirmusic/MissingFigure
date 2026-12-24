#pragma once

#include <Core/MeshData.h>

#include <functional>

namespace MissingFigure
{
using MapLine = Vector<Vec2>;

// Takes a drawing's own coordinates to the sheet.
struct MapSpace
{
    Vec2 at(const Vec2& drawn) const;
    MapLine at(const MapLine& drawn) const;

    Vec2 middle;
    float scale = 1.f;

    // Radians, counter-clockwise.
    float turn = 0.f;
};

Vec2 mapDirection(float angle);

// A quarter turn counter-clockwise.
Vec2 acrossMap(const Vec2& direction);

// Smooth, through every point.
MapLine curveThrough(const MapLine& points, float spacing);
float lengthOf(const MapLine& line);

// The stretch between two distances along it.
MapLine partOf(const MapLine& line, float from, float to);
bool isInsideMap(const MapLine& outline, const Vec2& point);

// -1 to 1, smooth over about `size`.
float mapNoise(const Vec2& point, float size);

struct StrokeEnds
{
    // Lengths over which it comes to a point.
    float start = 0.f;
    float end = 0.f;
};

// Prints on a sheet lying across a frame's up, x to its right and y forward. What is
// printed later lies on top.
class MapInk
{
public:
    void stroke(const MapLine& line, float width, const StrokeEnds& ends = {});
    void outline(const MapLine& closed, float width);

    // A width for every point; it lifts wherever there is none.
    void stroke(const MapLine& line, const Vector<float>& widths);

    void fill(const MapLine& closed);

    // Uncut paper, over whatever was there, this far beyond the outline too.
    void clear(const MapLine& closed, float beyond = 0.f);
    void clearLine(const MapLine& line, float width);

    // Parallel cuts inside an outline, heavier where `weight` is; each comes to a
    // point at its end.
    void hatch(const MapLine& closed, float angle, float spacing, float width);

    // Strokes that fill the sheet, all of one layer. `bend` moves a stroke aside.
    struct Field
    {
        float angle = 0.f;
        float spacing = 0.008f;
        std::function<float(const Vec2&)> bend;
        std::function<float(const Vec2&)> width;
    };

    void field(const Field& strokes, const Vec2& sheetSize);

    void paper(const MapLine& closed);

    MeshData takeMesh() { return std::move(mesh); }

    static constexpr std::uint32_t objectId = 900;

private:
    void addShape(const MapLine& closed, float tone, Medium medium);
    void addStrip(const MapLine& line,
                  const Vector<float>& widths,
                  float tone,
                  Medium medium);
    void addFacingUp(std::uint32_t a, std::uint32_t b, std::uint32_t c);
    std::uint32_t
        addPoint(const Vec2& point, const Vec2& along, float tone, Medium medium);
    void raise() { height += 0.00001f; }

    MeshData mesh;
    float height = 0.f;
};
} // namespace MissingFigure
