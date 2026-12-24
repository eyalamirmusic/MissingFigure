#pragma once

#include "SpanPlan.h"

namespace MissingFigure
{
// A lizard's place in the pattern. Row 0 is on the tread nearest the hinge.
struct SpanTile
{
    bool operator==(const SpanTile&) const = default;

    int row = 0;
    int column = 0;
};

// Where and which way the lizard lies in its own opening, in the coordinates of the
// back face: radians to the left of up the sheet.
struct TilePose
{
    Vec2 position;
    float heading = 0.f;
};

enum class InkKind
{
    LizardMark,
    BirdMark,
    BirdEdge,

    // Along the backs, from the missing lizard's tail; thickens as the fold begins.
    Crease,

    // Scales on the last tread that straighten into paving joints.
    Paving
};

struct InkLine
{
    InkKind kind = InkKind::BirdMark;
    float width = 0.004f;
    Vector<Vec2> points;

    // For paving, where each point ends; otherwise empty.
    Vector<Vec2> straightened;

    // For lizard marks.
    SpanTile tile;
};

// What is drawn on the sheet, in metres: x from the left edge and y up from the hinge
// as seen on the back face. Black lizards lie on the treads with only their forefeet
// over the edges; what is left between two rows is a row of white birds.
class SpanPattern
{
public:
    explicit SpanPattern(const SpanPlan& planToUse);

    // Every tread but the last has a row of lizards.
    int rowCount() const { return plan.treadCount - 1; }
    int columnCount() const { return columns; }
    float leftEdge() const { return margin; }
    float rightEdge() const { return plan.width - margin; }

    // Beside the left margin, tail toward it.
    SpanTile missingTile() const;
    TilePose tilePose(const SpanTile& tile) const;

    // Counter-clockwise from the snout. Row rowCount() gives the scales.
    Vector<Vec2> outline(const SpanTile& tile) const;

    // The same outline about the lizard: x to its right, y ahead of it.
    Vector<Vec2> lizardOutline() const;

    // How far a finished bird stands out below the sheet here. Nothing on lizards and
    // margins or along any outline.
    float reliefAt(const Vec2& point) const;

    Vector<InkLine> inkLines() const;

    static constexpr float margin = 0.2f;

private:
    struct Barrier
    {
        Vec2 start;
        Vec2 end;
    };

    Vec2 placed(const Vec2& drawn, const SpanTile& tile) const;
    Vector<Vec2> placedLine(const Vector<Vec2>& drawn, const SpanTile& tile) const;
    Vec2 birdPoint(const Vec2& drawn, const SpanTile& tile) const;
    void addLizardMarks(Vector<InkLine>& lines, const SpanTile& tile) const;
    void addBird(Vector<InkLine>& lines, const SpanTile& tile) const;
    void addPaving(Vector<InkLine>& lines) const;
    void buildBarriers();

    SpanPlan plan;
    int columns = 0;
    float cellWidth = 0.f;

    // Of a tile whose tread starts at 0 and whose cell starts at 0.
    Vector<Vec2> tileOutline;

    // Rows 0 and 1, and every line around the birds between them.
    Vector<Vector<Vec2>> neighbours;
    Vector<Barrier> barriers;
};

bool isInside(const Vector<Vec2>& outline, const Vec2& point);
} // namespace MissingFigure
