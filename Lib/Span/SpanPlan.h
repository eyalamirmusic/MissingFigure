#pragma once

#include <Core/Frame.h>

#include <optional>

namespace MissingFigure
{
// Left and right as seen by someone crossing from the near landing to the far one.
struct LandingEdge
{
    Vec3 left;
    Vec3 right;
};

// The finished stair, worked out backward from the two landings, and the flat sheet
// that folds into it. Along the sheet from the hinge come a blank margin, then
// treads and risers in turn, then a blank margin and the rolled edge. The first
// tread is level with the near landing and the last with the far one.
struct SpanPlan
{
    // Nothing when the edges are not parallel or no even stair fits between them.
    static std::optional<SpanPlan> between(const LandingEdge& nearEdge,
                                           const LandingEdge& farEdge);

    float riserLength() const;
    float period() const { return run + riserLength(); }

    // Distances along the sheet from the hinge. These leave the margins out.
    float treadStart(int tread) const;
    float treadEnd(int tread) const { return treadStart(tread) + run; }

    // To where the rolled edge begins.
    float sheetLength() const;

    static constexpr float smallestRise = 0.14f;
    static constexpr float largestRise = 0.20f;
    static constexpr float endMargin = 0.12f;
    static constexpr float thickness = 0.03f;
    static constexpr float rollRadius = 0.028f;

    // The middle of the near edge, up, and forward level across the gap.
    Frame frame;
    float width = 0.f;

    // Forward and upward from the near edge to the far one.
    float reach = 0.f;
    float climb = 0.f;

    int treadCount = 0;
    float run = 0.f;

    // Negative when the far landing is the lower one.
    float rise = 0.f;
};
} // namespace MissingFigure
