#include "FieldsLand.h"

#include "FieldTile.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <iterator>

namespace MissingFigure
{
namespace
{
constexpr auto diagonal = 0.70710678f;

// The ways the two roads go, away from the eye.
constexpr auto alongRight = Vec2 {diagonal, -diagonal};
constexpr auto alongLeft = Vec2 {-diagonal, -diagonal};

constexpr auto smallestField = fieldsPlan(30.f);
constexpr auto fieldDoublings = 10;

// Of a field's side to its distance from the reference eye.
constexpr auto fieldShare = 0.16f;

// Half a ditch, as a share of the same distance: one width in the picture.
constexpr auto ditchShare = 0.0011f;

// Land on the ridge is bent in steps of this.
constexpr auto ridgeStep = 3.f;

constexpr auto markLift = 0.08f;
constexpr auto roadLift = 0.16f;

float distanceFromEye(const Vec2& place)
{
    auto over = length(place - FieldsLayout::eyeOverGround);
    return std::hypot(over, FieldsLayout::eyeHeight);
}

// Metres ahead of the reference eye, as far as fields can be told apart.
float depthOf(const Vec2& place)
{
    return std::max(FieldsLayout::eyeOverGround.y - place.y, 100.f);
}

Vec2 middleOf(const GroundOutline& outline)
{
    auto sum = Vec2 {};

    for (const auto& corner: outline)
        sum += corner;

    return sum / (float) outline.size();
}

// Lays convex pieces of ground on both sides of the middle.
class LandSheet
{
public:
    explicit LandSheet(MeshData& meshToFill)
        : mesh(meshToFill)
        , layout(fieldsLayout())
    {
    }

    // Cut off at the rivers.
    void
        addLand(const GroundOutline& outline, const FieldsInk& ink, float lift = 0.f)
    {
        for (auto side: {-1.f, 1.f})
        {
            auto half = clipOutline(outline, {-side, 0.f}, 0.f);

            if (half.empty())
                continue;

            addOnShore(half, layout.innerBank, side, side, ink, lift);
            addOnShore(half, layout.outerBank, side, -side, ink, lift);
        }
    }

private:
    // `within` is the sign of x in which the bank ends the land.
    void addOnShore(const GroundOutline& outline,
                    const RiverBank& bank,
                    float side,
                    float within,
                    const FieldsInk& ink,
                    float lift)
    {
        auto byZ = [](const Vec2& a, const Vec2& b) { return a.y < b.y; };
        auto [north, south] =
            std::minmax_element(outline.begin(), outline.end(), byZ);

        auto byX = [&](const Vec2& a, const Vec2& b)
        { return a.x * side < b.x * side; };
        auto [nearest, farthest] =
            std::minmax_element(outline.begin(), outline.end(), byX);

        // The stretches clear of the water are laid whole.
        auto rest = outline;
        const auto& points = bank.points;

        for (auto index = 0; index + 1 < points.size(); ++index)
        {
            auto from = points[index];
            auto to = points[index + 1];

            if (from.y <= north->y || to.y >= south->y)
                continue;

            auto closest = std::min(from.x, to.x);
            auto widest = std::max(from.x, to.x);
            auto isInner = within * side > 0.f;
            auto isClear = isInner ? farthest->x * side <= closest
                                   : nearest->x * side >= widest;

            if (isClear)
                continue;

            auto isDrowned = isInner ? nearest->x * side >= widest
                                     : farthest->x * side <= closest;

            auto southOfStretch = clipOutline(rest, {0.f, -1.f}, -from.y);
            auto stretch = clipOutline(
                clipOutline(rest, {0.f, 1.f}, from.y), {0.f, -1.f}, -to.y);
            rest = clipOutline(rest, {0.f, 1.f}, to.y);

            if (!southOfStretch.empty())
                addPiece(southOfStretch, ink, lift);

            if (!stretch.empty() && !isDrowned)
            {
                from.x *= side;
                to.x *= side;
                auto along = to - from;
                auto across = Vec2 {-along.y, along.x} * (within / length(along));
                auto dry = clipOutline(stretch, across, dot(across, from));

                if (!dry.empty())
                    addPiece(dry, ink, lift);
            }

            if (rest.empty())
                return;
        }

        addPiece(rest, ink, lift);
    }

    void addPiece(const GroundOutline& outline, const FieldsInk& ink, float lift)
    {
        if (!isNearRidge(outline))
        {
            addBent(outline, ink, lift);
            return;
        }

        splitEvenly(outline,
                    {1.f, 0.f},
                    [&](const GroundOutline& column)
                    {
                        splitEvenly(column,
                                    {0.f, 1.f},
                                    [&](const GroundOutline& cell)
                                    { addBent(cell, ink, lift); });
                    });
    }

    static bool isNearRidge(const GroundOutline& outline)
    {
        auto low = outline[0];
        auto high = outline[0];

        for (const auto& corner: outline)
        {
            low = min(low, corner);
            high = max(high, corner);
        }

        auto ridgeLow = FieldsLayout::ridgeMiddle - FieldsLayout::ridgeReach;
        auto ridgeHigh = FieldsLayout::ridgeMiddle + FieldsLayout::ridgeReach;
        return low.x < ridgeHigh.x && high.x > ridgeLow.x && low.y < ridgeHigh.y
               && high.y > ridgeLow.y;
    }

    static void splitEvenly(const GroundOutline& outline,
                            const Vec2& across,
                            const std::function<void(const GroundOutline&)>& use)
    {
        auto lowest = dot(across, outline[0]);
        auto highest = lowest;

        for (const auto& corner: outline)
        {
            lowest = std::min(lowest, dot(across, corner));
            highest = std::max(highest, dot(across, corner));
        }

        auto first = (int) std::floor(lowest / ridgeStep);
        auto last = (int) std::ceil(highest / ridgeStep);

        for (auto step = first; step < last; ++step)
        {
            auto part = clipOutline(outline, across, (float) (step + 1) * ridgeStep);
            part = part.empty()
                       ? part
                       : clipOutline(part, across * -1.f, (float) step * -ridgeStep);

            if (!part.empty())
                use(part);
        }
    }

    Vec3 normalAt(const Vec2& place) const
    {
        if (!layout.isOnRidge(place))
            return {0.f, 1.f, 0.f};

        constexpr auto reach = 0.5f;
        auto slopeX = layout.heightAt(place + Vec2 {reach, 0.f})
                      - layout.heightAt(place - Vec2 {reach, 0.f});
        auto slopeZ = layout.heightAt(place + Vec2 {0.f, reach})
                      - layout.heightAt(place - Vec2 {0.f, reach});
        return normalize(Vec3 {-slopeX, 2.f * reach, -slopeZ});
    }

    void addBent(const GroundOutline& outline, const FieldsInk& ink, float lift)
    {
        if (std::abs(outlineArea(outline)) < 1.e-4f)
            return;

        auto vertex = MeshVertex {};
        vertex.markDirection = {ink.marksAlong.x, 0.f, ink.marksAlong.y};
        vertex.tone = fieldsVertexTone(ink);
        vertex.mediumId = (std::uint32_t) ink.medium;
        vertex.objectId = ink.objectId;

        auto first = (std::uint32_t) mesh.vertices.size();
        auto markSide = Vec2 {-ink.marksAlong.y, ink.marksAlong.x};

        for (const auto& corner: outline)
        {
            vertex.position = {corner.x, layout.heightAt(corner) + lift, corner.y};
            vertex.normal = normalAt(corner);
            vertex.surface = {dot(corner, ink.marksAlong), dot(corner, markSide)};
            mesh.addVertex(vertex);
        }

        // z grows toward the viewer, so this way round is the front from above.
        auto facesUp = outlineArea(outline) < 0.f;

        for (auto corner = 2u; corner < (std::uint32_t) outline.size(); ++corner)
        {
            if (facesUp)
                mesh.addTriangle(first, first + corner - 1, first + corner);
            else
                mesh.addTriangle(first, first + corner, first + corner - 1);
        }
    }

    MeshData& mesh;
    const FieldsLayout& layout;
};

// A rectangle along the two roads, from the apex.
struct FieldPlot
{
    GroundOutline outline(float inset = 0.f) const
    {
        return {place(right + inset, left + inset),
                place(right + width - inset, left + inset),
                place(right + width - inset, left + depth - inset),
                place(right + inset, left + depth - inset)};
    }

    static Vec2 place(float right, float left)
    {
        return FieldsLayout::frontPlace(right, left);
    }

    float right = 0.f;
    float left = 0.f;
    float width = 0.f;
    float depth = 0.f;
};

class FieldsPlanter
{
public:
    explicit FieldsPlanter(MeshData& mesh)
        : sheet(mesh)
    {
    }

    void addAll()
    {
        auto reach = smallestField * (float) (1 << fieldDoublings);
        addQuarter({-reach, -reach, 2.f * reach, 2.f * reach}, fieldDoublings + 1);
        addFrontFields();
        addRoads();
    }

private:
    // Even on both sides of the middle, though the fields are cut by the roads' own
    // directions, which change places there.
    struct Draw
    {
        explicit Draw(const FieldPlot& plot)
            : middle(middleOf(plot.outline()))
            , x((int) std::lround(std::abs(middle.x)))
            , z((int) std::lround(middle.y))
        {
        }

        float operator()(int salt) const { return fieldsRandom(x, z, salt); }

        Vec2 middle;
        int x;
        int z;
    };

    void addQuarter(const FieldPlot& plot, int doublings)
    {
        auto front = smallestField * 2.f;
        auto isFront = plot.right >= -0.1f && plot.left >= -0.1f
                       && plot.right + plot.width <= front + 0.1f
                       && plot.left + plot.depth <= front + 0.1f;

        if (isFront)
            return;

        auto middle = plot.outline();
        auto distance = distanceFromEye(middleOf(middle));

        for (const auto& corner: middle)
            distance = std::min(distance, distanceFromEye(corner));

        // The eye may be over the middle of a large one.
        auto isOver = plot.width > 4.f * smallestField
                      && length(middleOf(middle)) < plot.width;

        // Broader still where they are only slivers, or they would be mere noise.
        auto widest = fieldShare * distance * (1.f + distance / 4000.f);

        if (doublings > 0 && (isOver || plot.width > widest))
        {
            auto half = plot.width * 0.5f;

            for (auto right: {0.f, half})
                for (auto left: {0.f, half})
                    addQuarter({plot.right + right, plot.left + left, half, half},
                               doublings - 1);

            return;
        }

        addDivided(plot);
    }

    // Some whole, some in two or three strips.
    void addDivided(const FieldPlot& plot)
    {
        auto draw = Draw {plot};

        if (length(draw.middle) - plot.width > FieldsLayout::skyRadius)
            return;

        auto share = draw(1);
        auto strips = share < 0.4f ? 1 : share < 0.8f ? 2 : 3;
        auto runsRight = (draw(2) < 0.5f) == (draw.middle.x > 0.f);
        auto part = plot;

        if (runsRight)
            part.depth /= (float) strips;
        else
            part.width /= (float) strips;

        for (auto strip = 0; strip < strips; ++strip)
        {
            addField(part, runsRight);
            part.left += runsRight ? part.depth : 0.f;
            part.right += runsRight ? 0.f : part.width;
        }
    }

    void addField(const FieldPlot& plot, bool runsRight)
    {
        auto draw = Draw {plot};
        auto depth = depthOf(draw.middle);

        // Day gives way field by field, where the birds are to be thickest.
        auto swing = draw.middle.x / depth;
        auto isNight = std::abs(swing) < 0.02f
                           ? draw(3) < 0.5f
                           : swing + (draw(4) - 0.5f) * 0.24f > 0.f;

        auto ink = isNight ? nightInk(draw, depth) : dayInk(draw, depth);

        // Before the roads meet, neither has won.
        if (depth < 190.f && std::abs(draw.middle.x) < 50.f)
            ink = {.value = fieldsGrey, .objectId = landObject};

        auto isRuledLevel = isNight || draw(5) < 0.35f;
        ink.marksAlong = isRuledLevel ? Vec2 {1.f, 0.f}
                         : runsRight  ? alongRight
                                      : alongLeft;
        addDitched(plot, ink);
    }

    // Tones that average what the study measures at this depth.
    static FieldsInk dayInk(const Draw& draw, float depth)
    {
        auto mean = 0.54f + 0.24f * smoothRamp(330.f, 900.f, depth);
        auto greys = 0.34f - 0.14f * smoothRamp(330.f, 900.f, depth);

        if (draw(6) < greys)
            return {.value = fieldsGrey, .objectId = landObject};

        auto rest = (mean - greys * fieldsGrey) / (1.f - greys);
        auto pales = (rest - 0.36f) / (0.88f - 0.36f);
        auto value = draw(7) < pales ? 0.88f : 0.36f;
        return {value, Medium::Woodcut, landObject};
    }

    static FieldsInk nightInk(const Draw& draw, float depth)
    {
        auto mean = 0.39f - 0.15f * smoothRamp(330.f, 900.f, depth);
        auto greys = 0.4f - 0.3f * smoothRamp(330.f, 900.f, depth);

        if (draw(6) < greys)
            return {.value = fieldsGrey, .objectId = landObject};

        auto rest = (mean - greys * fieldsGrey) / (1.f - greys);
        auto pales = (rest - 0.09f) / (0.34f - 0.09f);
        auto value = draw(7) < pales ? 0.34f : 0.09f;
        return {value, Medium::Woodcut, landObject};
    }

    void addDitched(const FieldPlot& plot, const FieldsInk& ink)
    {
        auto distance = distanceFromEye(middleOf(plot.outline()));

        // Any farther a ditch is less than a pixel and breaks up into dots.
        if (distance > 1800.f)
        {
            sheet.addLand(plot.outline(), ink);
            return;
        }

        auto most = std::min(plot.width, plot.depth) * 0.1f;
        auto half = std::min(most, ditchShare * distance);
        auto outer = plot.outline();
        auto inner = plot.outline(half);

        sheet.addLand(inner, ink);

        for (auto side = 0; side < 4; ++side)
        {
            auto next = (side + 1) % 4;
            sheet.addLand({outer[side], outer[next], inner[next], inner[side]},
                          {.value = fieldsBlack, .objectId = landObject});
        }
    }

    // The square fields the first of the birds' tiles lie among, light and dark like a
    // chessboard, and the very first plain grey. Behind them are the bare beds that
    // the tiles rise from.
    void addFrontFields()
    {
        for (auto right = 0; right < 3; ++right)
        {
            for (auto left = 0; left < 3; ++left)
            {
                auto plot = FieldPlot {};
                plot.right = FieldsLayout::rightBorders[right];
                plot.left = FieldsLayout::leftBorders[left];
                plot.width = FieldsLayout::rightBorders[right + 1] - plot.right;
                plot.depth = FieldsLayout::leftBorders[left + 1] - plot.left;

                addDitched(plot, {.value = fieldsGrey, .objectId = landObject});

                auto isBed = right > 0 && left > 0;

                if (right + left > 0 && !isBed)
                    addFurrows(plot, (right + left) % 2 == 0);
            }
        }
    }

    // Pale cuts rise to the right, black furrows fall.
    void addFurrows(const FieldPlot& plot, bool isLight)
    {
        auto depth = depthOf(middleOf(plot.outline()));
        auto pitch = (isLight ? 0.0075f : 0.0085f) * depth;
        auto width = pitch * (isLight ? 0.09f : 0.5f);
        auto ink = FieldsInk {.value = isLight ? fieldsPaper : fieldsBlack,
                              .objectId = landObject};

        auto breadth = isLight ? plot.depth : plot.width;
        auto run = isLight ? plot.width : plot.depth;
        auto count = std::max(1, (int) std::lround(breadth / pitch));
        auto step = breadth / (float) count;

        for (auto furrow = 0; furrow < count; ++furrow)
        {
            auto middle = ((float) furrow + 0.5f) * step;
            auto place = [&](float along, float aside)
            {
                return isLight ? FieldPlot::place(plot.right + along,
                                                  plot.left + middle + aside)
                               : FieldPlot::place(plot.right + middle + aside,
                                                  plot.left + along);
            };

            auto from = run * (0.03f + 0.05f * fieldsRandom(furrow, 3, count));
            auto to = run * (0.97f - 0.05f * fieldsRandom(furrow, 7, count));
            auto half = width * 0.5f;
            auto taper = std::min(run * 0.12f, 3.f);

            sheet.addLand({place(from, 0.f),
                           place(from + taper, -half),
                           place(to - taper, -half),
                           place(to, 0.f),
                           place(to - taper, half),
                           place(from + taper, half)},
                          ink,
                          markLift);
        }
    }

    void addRoads()
    {
        auto reach = FieldsLayout::rightBorders[3];
        auto top = FieldsLayout::roadTop;

        for (auto side: {-1.f, 1.f})
        {
            auto onSide = [&](const Vec2& place)
            { return Vec2 {place.x * side, place.y}; };

            addRoad({FieldsLayout::apex,
                     onSide(FieldPlot::place(reach, 0.f)),
                     onSide(top)},
                    FieldsLayout::roadWidth,
                    side);

            auto lane = Vector<Vec2> {onSide(top)};

            for (const auto& place: {fieldsPlan(56.f, -141.f),
                                     fieldsPlan(57.f, -154.f),
                                     fieldsPlan(43.f, -164.f),
                                     fieldsPlan(42.f, -172.f),
                                     fieldsPlan(26.f, -185.f)})
                lane.add(onSide(place));

            addRoad(lane, FieldsLayout::roadWidth * 0.6f, side);
        }
    }

    // Mitred, so that its pieces meet without lying over one another.
    void addRoad(const Vector<Vec2>& points, float width, float side)
    {
        auto count = points.size();
        auto edges = Vector<Vec2> {};

        for (auto index = 0; index < count; ++index)
        {
            auto into = normalize(points[index] - points[std::max(index - 1, 0)]
                                  + (index == 0 ? points[1] - points[0] : Vec2 {}));
            auto out = index + 1 < count
                           ? normalize(points[index + 1] - points[index])
                           : into;
            auto mean = normalize(into + out);
            auto reach = width * 0.5f / std::max(dot(mean, into), 0.5f);

            // Each road ends at the middle, where the other one starts.
            if (index == 0 && std::abs(points[0].x) < 0.01f)
            {
                auto half = width * 0.5f / diagonal;
                edges.add(points[0] + Vec2 {0.f, half});
                edges.add(points[0] - Vec2 {0.f, half});
                continue;
            }

            auto across = Vec2 {-mean.y, mean.x} * (reach * side);
            edges.add(points[index] + across);
            edges.add(points[index] - across);
        }

        auto ink = FieldsInk {.value = side < 0.f ? 0.86f : fieldsGrey,
                              .objectId = roadObject};

        for (auto index = 0; index + 1 < count; ++index)
            sheet.addLand({edges[2 * index],
                           edges[2 * index + 1],
                           edges[2 * index + 3],
                           edges[2 * index + 2]},
                          ink,
                          roadLift);
    }

    LandSheet sheet;
};

} // namespace

void addFieldsLand(MeshData& mesh)
{
    addFieldsRivers(mesh);
    FieldsPlanter {mesh}.addAll();
}
} // namespace MissingFigure
