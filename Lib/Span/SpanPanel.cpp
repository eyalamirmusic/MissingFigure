#include "SpanPanel.h"

#include "SheetTriangulation.h"

#include <Core/MeshShapes.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace MissingFigure
{
namespace
{
constexpr auto blackTone = 0.09f;
constexpr auto birdTone = 0.97f;
constexpr auto inkTone = 0.05f;
constexpr auto ironTone = 0.3f;
constexpr auto inkLift = 0.0015f;
constexpr auto rollSegments = 10;

constexpr auto sheetId = SpanPanel::firstObjectId;
constexpr auto hardwareId = SpanPanel::firstObjectId + 1;
constexpr auto firstTileId = SpanPanel::firstObjectId + 2;

constexpr auto hingeRadius = 0.02f;
constexpr auto hingeDrop = SpanPlan::thickness + hingeRadius;
constexpr auto strutFoot = 0.95f;

constexpr auto noTile = -1;

float distanceToOutlines(const Vector<Vector<Vec2>>& outlines, const Vec2& point)
{
    auto nearest = 1.f;

    for (const auto& outline: outlines)
        for (const auto& corner: outline)
            nearest = std::min(nearest, distance(corner, point));

    return nearest;
}
} // namespace

std::uint32_t SpanPanel::SheetPart::add(const SheetVertex& vertex)
{
    vertices.add(vertex);
    return (std::uint32_t) vertices.size() - 1;
}

void SpanPanel::SheetPart::addTriangle(std::uint32_t a,
                                       std::uint32_t b,
                                       std::uint32_t c)
{
    indices.add(a);
    indices.add(b);
    indices.add(c);
}

// Triangulates the sheet a tread and a riser at a time and gives it its faces, its
// edges and the walls of the opening.
class SpanPanel::Builder
{
public:
    explicit Builder(SpanPanel& panelToUse)
        : panel(panelToUse)
        , plan(panelToUse.spanPlan)
        , pattern(panelToUse.spanPattern)
        , missing(tileIndex(pattern.missingTile()))
    {
        addStrip(0.f, plan.treadStart(0), {}, {0});

        for (auto row = 0; row < pattern.rowCount(); ++row)
            addStrip(plan.treadStart(row),
                     plan.treadStart(row + 1),
                     {plan.treadEnd(row)},
                     {row, row + 1});

        addStrip(plan.treadStart(pattern.rowCount()),
                 plan.sheetLength(),
                 {},
                 {pattern.rowCount()});

        addRollEnds();
    }

private:
    struct Strip
    {
        float start = 0.f;
        float end = 0.f;
        float crease = 0.f;
        SheetTriangulation mesh;
        Vector<float> relief;
        Vector<int> owners;
    };

    int tileIndex(const SpanTile& tile) const
    {
        return tile.row * pattern.columnCount() + tile.column;
    }

    void addStrip(float start,
                  float end,
                  const Vector<float>& creases,
                  const Vector<int>& rows)
    {
        auto outlines = Vector<Vector<Vec2>> {};
        auto tiles = Vector<int> {};

        for (auto row: rows)
        {
            for (auto column = 0; column < pattern.columnCount(); ++column)
            {
                outlines.add(pattern.outline({row, column}));
                tiles.add(row < pattern.rowCount() ? tileIndex({row, column})
                                                   : noTile);
            }
        }

        auto spacing = [&](const Vec2& point)
        {
            if (point.x < pattern.leftEdge() - 0.02f
                || point.x > pattern.rightEdge() + 0.02f)
                return 0.06f;

            for (const auto& outline: outlines)
                if (isInside(outline, point))
                    return 0.045f;

            return distanceToOutlines(outlines, point) < 0.035f ? 0.015f : 0.03f;
        };

        auto strip = Strip {.start = start,
                            .end = end,
                            .crease = creases.empty() ? end : creases[0]};

        strip.mesh = triangulate(
            {{0.f, start}, {plan.width, end}, outlines, creases, spacing});

        for (const auto& point: strip.mesh.points)
            strip.relief.add(pattern.reliefAt(point));

        for (const auto& triangle: strip.mesh.triangles)
        {
            auto middle = middleOf(strip, triangle);
            auto owner = noTile;

            for (auto index = 0; index < outlines.size(); ++index)
                if (tiles[index] != noTile && isInside(outlines[index], middle))
                    owner = tiles[index];

            strip.owners.add(owner);
        }

        addFaces(strip);
        addEdges(strip);
    }

    static Vec2 middleOf(const Strip& strip, const SheetTriangle& triangle)
    {
        const auto& points = strip.mesh.points;
        return (points[triangle.a] + points[triangle.b] + points[triangle.c]) / 3.f;
    }

    SheetVertex vertexAt(const Strip& strip, Layer layer, int point, int owner) const
    {
        auto isLizard = owner != noTile;
        return {.layer = layer,
                .sheet = strip.mesh.points[point],
                .relief = strip.relief[point],
                .tone = isLizard ? blackTone : birdTone,
                .objectId = isLizard ? firstTileId + (std::uint32_t) owner : sheetId,
                .medium = isLizard ? Medium::Scales : Medium::Paper};
    }

    void addFaces(const Strip& strip)
    {
        // Points are shared only within one band and one figure, so creases and
        // outlines stay sharp.
        auto known = std::map<std::tuple<int, int, bool, Layer>, std::uint32_t> {};

        for (auto index = 0; index < strip.mesh.triangles.size(); ++index)
        {
            const auto& triangle = strip.mesh.triangles[index];
            auto owner = strip.owners[index];
            auto isRiser = middleOf(strip, triangle).y > strip.crease;
            auto& part = owner == missing ? panel.impression : panel.sheet;

            auto vertex = [&](int point, Layer layer)
            {
                auto key = std::tuple {point, owner, isRiser, layer};
                auto found = known.find(key);

                if (found != known.end())
                    return found->second;

                auto added = part.add(vertexAt(strip, layer, point, owner));
                known[key] = added;
                return added;
            };

            const auto& [a, b, c] = triangle;
            part.addTriangle(vertex(a, Layer::Above),
                             vertex(b, Layer::Above),
                             vertex(c, Layer::Above));
            part.addTriangle(vertex(a, Layer::Below),
                             vertex(c, Layer::Below),
                             vertex(b, Layer::Below));
        }
    }

    void addEdges(const Strip& strip)
    {
        auto ownerOfEdge = std::map<std::pair<int, int>, int> {};

        for (auto index = 0; index < strip.mesh.triangles.size(); ++index)
        {
            const auto& [a, b, c] = strip.mesh.triangles[index];
            ownerOfEdge[{a, b}] = strip.owners[index];
            ownerOfEdge[{b, c}] = strip.owners[index];
            ownerOfEdge[{c, a}] = strip.owners[index];
        }

        for (const auto& [edge, owner]: ownerOfEdge)
        {
            auto [a, b] = edge;
            auto twin = ownerOfEdge.find({b, a});

            if (twin != ownerOfEdge.end())
            {
                if (owner != missing && twin->second == missing)
                    addWall(panel.openingWalls, strip, a, b);

                continue;
            }

            auto isSeam = [&](float level)
            {
                return std::abs(strip.mesh.points[a].y - level) < 1.e-5f
                       && std::abs(strip.mesh.points[b].y - level) < 1.e-5f;
            };

            if (isSeam(plan.sheetLength()))
                addRoll(strip, a, b);
            else if (isSeam(0.f) || (!isSeam(strip.start) && !isSeam(strip.end)))
                addWall(panel.sheet, strip, a, b);
        }
    }

    // Outside is to the right of the edge.
    void addWall(SheetPart& part, const Strip& strip, int a, int b) const
    {
        auto aboveA = part.add(vertexAt(strip, Layer::Above, a, noTile));
        auto aboveB = part.add(vertexAt(strip, Layer::Above, b, noTile));
        auto belowA = part.add(vertexAt(strip, Layer::Below, a, noTile));
        auto belowB = part.add(vertexAt(strip, Layer::Below, b, noTile));
        part.addTriangle(aboveB, aboveA, belowA);
        part.addTriangle(aboveB, belowA, belowB);
    }

    std::uint32_t addRollVertex(float u, int segment) const
    {
        return panel.sheet.add({.layer = Layer::Roll,
                                .sheet = {u, plan.sheetLength()},
                                .lift = (float) segment / (float) rollSegments,
                                .tone = birdTone,
                                .objectId = sheetId});
    }

    void addRoll(const Strip& strip, int a, int b)
    {
        auto column = [&](int point)
        {
            auto u = strip.mesh.points[point].x;

            if (!rollColumns.contains(u))
            {
                auto first = addRollVertex(u, 0);

                for (auto segment = 1; segment <= rollSegments; ++segment)
                    addRollVertex(u, segment);

                rollColumns[u] = first;
            }

            return rollColumns[u];
        };

        auto firstA = column(a);
        auto firstB = column(b);

        for (auto segment = 0u; segment < (std::uint32_t) rollSegments; ++segment)
        {
            panel.sheet.addTriangle(
                firstB + segment, firstA + segment, firstA + segment + 1);
            panel.sheet.addTriangle(
                firstB + segment, firstA + segment + 1, firstB + segment + 1);
        }
    }

    void addRollEnds()
    {
        for (auto side: {0.f, plan.width})
        {
            auto first = addRollVertex(side, 0);

            for (auto segment = 1; segment <= rollSegments; ++segment)
                addRollVertex(side, segment);

            for (auto segment = 1u; segment < (std::uint32_t) rollSegments;
                 ++segment)
            {
                if (side == 0.f)
                    panel.sheet.addTriangle(
                        first, first + segment, first + segment + 1);
                else
                    panel.sheet.addTriangle(
                        first, first + segment + 1, first + segment);
            }
        }
    }

    SpanPanel& panel;
    const SpanPlan& plan;
    const SpanPattern& pattern;
    int missing = 0;
    std::map<float, std::uint32_t> rollColumns;
};

SpanPanel::SpanPanel(const SpanPlan& planToUse)
    : spanPlan(planToUse)
    , spanPattern(planToUse)
    , spanSurface(planToUse, spanPattern)
{
    Builder {*this};

    for (const auto& line: spanPattern.inkLines())
    {
        auto& posed = ink.create();
        posed.line = line;

        for (const auto& point: line.points)
            posed.relief.add(spanPattern.reliefAt(point));
    }
}

Frame SpanPanel::frameAt(SheetFace face, float u, float v, float fold) const
{
    return spanSurface.frameAt(face, u, v, fold);
}

TilePose SpanPanel::opening() const
{
    return spanPattern.tilePose(spanPattern.missingTile());
}

SpanRegistration SpanPanel::registration(SheetFace face,
                                         const Vec2& position,
                                         float heading) const
{
    auto target = opening();
    auto result = SpanRegistration {};
    result.positionError = distance(position, target.position);
    result.headingError = std::abs(std::remainder(heading - target.heading, twoPi));
    result.handednessMatches = face == SheetFace::Back;

    // Full within a quarter of the tolerance, so the last of it closes by itself.
    auto agreement = [](float error, float tolerance)
    { return std::clamp((3.f - error / tolerance) / 2.75f, 0.f, 1.f); };

    result.closeness =
        face == SheetFace::Roll
            ? 0.f
            : agreement(result.positionError, SpanRegistration::positionTolerance)
                  * agreement(result.headingError,
                              SpanRegistration::headingTolerance);

    if (!result.handednessMatches)
        result.closeness *= SpanRegistration::closestMirrored;

    result.fits = result.handednessMatches
                  && result.positionError <= SpanRegistration::positionTolerance
                  && result.headingError <= SpanRegistration::headingTolerance;
    return result;
}

Vec3 SpanPanel::positionOf(const SheetVertex& vertex, const SpanPose& pose) const
{
    if (vertex.layer == Layer::Roll)
        return spanSurface.pointOnRoll(vertex.sheet.x, vertex.lift, pose);

    if (vertex.layer == Layer::Above)
        return spanSurface.pointAbove(vertex.sheet, pose);

    return spanSurface.pointBelow(vertex.sheet, vertex.relief, pose);
}

void SpanPanel::appendPosed(MeshData& mesh,
                            const SheetPart& part,
                            const SpanPose& pose) const
{
    auto first = mesh.vertices.size();

    for (const auto& vertex: part.vertices)
        mesh.addVertex({.position = positionOf(vertex, pose),
                        .surface = vertex.sheet,
                        .tone = vertex.tone,
                        .mediumId = (std::uint32_t) vertex.medium,
                        .objectId = vertex.objectId});

    for (auto index = 0; index < part.indices.size(); index += 3)
    {
        auto a = (std::uint32_t) first + part.indices[index];
        auto b = (std::uint32_t) first + part.indices[index + 1];
        auto c = (std::uint32_t) first + part.indices[index + 2];
        auto normal = cross(mesh.vertices[b].position - mesh.vertices[a].position,
                            mesh.vertices[c].position - mesh.vertices[a].position);

        for (auto corner: {a, b, c})
            mesh.vertices[corner].normal += normal;

        mesh.addTriangle(a, b, c);
    }

    for (auto index = first; index < mesh.vertices.size(); ++index)
    {
        auto& vertex = mesh.vertices[index];
        auto across = Vec3 {1.f, 0.f, 0.f};
        vertex.normal = normalize(vertex.normal);
        across = across - vertex.normal * dot(across, vertex.normal);
        vertex.markDirection = lengthSquared(across) > 1.e-4f
                                   ? normalize(across)
                                   : anyPerpendicular(vertex.normal);
    }
}

MeshData SpanPanel::sheetMesh(float fold, bool isImpressed) const
{
    auto mesh = MeshData {};
    auto pose = spanSurface.poseAt(fold);
    appendPosed(mesh, sheet, pose);
    appendPosed(mesh, isImpressed ? impression : openingWalls, pose);
    return mesh;
}

void SpanPanel::addInk(MeshData& mesh, const SpanPose& pose, bool isImpressed) const
{
    for (const auto& [line, relief]: ink)
    {
        auto isMissing = line.kind == InkKind::LizardMark
                         && line.tile == spanPattern.missingTile();

        if (isMissing && !isImpressed)
            continue;

        auto tone = line.kind == InkKind::LizardMark ? birdTone : inkTone;
        auto count = line.points.size();

        for (auto isAbove: {true, false})
        {
            auto points = line.points;

            if (isAbove && !line.straightened.empty())
                for (auto index = 0; index < count; ++index)
                    points[index] = lerp(
                        points[index], line.straightened[index], pose.straightening);

            auto place = [&](const Vec2& point, float pointRelief)
            {
                return isAbove ? spanSurface.pointAbove(point, pose)
                               : spanSurface.pointBelow(point, pointRelief, pose);
            };

            auto first = (std::uint32_t) mesh.vertices.size();

            for (auto index = 0; index < count; ++index)
            {
                auto before = points[std::max(index - 1, 0)];
                auto after = points[std::min(index + 1, count - 1)];
                auto along = after - before;
                along = along / std::max(length(along), 1.e-6f);
                auto left = Vec2 {-along.y, along.x};

                auto width = line.width;

                if (line.kind == InkKind::Crease)
                {
                    auto position = (float) index / (float) count;
                    width += 0.006f
                             * std::clamp((pose.creaseInk * 1.1f - position) * 10.f,
                                          0.f,
                                          1.f);
                }

                auto middle = place(points[index], relief[index]);
                auto out =
                    cross(place(points[index] + Vec2 {0.002f, 0.f}, relief[index])
                              - middle,
                          place(points[index] + Vec2 {0.f, 0.002f}, relief[index])
                              - middle);
                out = normalize(isAbove ? out : -out);

                for (auto side: {-0.5f, 0.5f})
                {
                    auto sheetPoint = points[index] + left * (side * width);
                    mesh.addVertex({.position = place(sheetPoint, relief[index])
                                                + out * inkLift,
                                    .normal = out,
                                    .markDirection = {1.f, 0.f, 0.f},
                                    .surface = sheetPoint,
                                    .tone = tone,
                                    .mediumId = (std::uint32_t) Medium::Paper,
                                    .objectId = sheetId});
                }
            }

            for (auto piece = 0u; piece + 1 < (std::uint32_t) count; ++piece)
            {
                auto right = first + piece * 2;

                if (isAbove)
                {
                    mesh.addTriangle(right, right + 2, right + 1);
                    mesh.addTriangle(right + 1, right + 2, right + 3);
                }
                else
                {
                    mesh.addTriangle(right, right + 1, right + 2);
                    mesh.addTriangle(right + 1, right + 3, right + 2);
                }
            }
        }
    }
}

void SpanPanel::addHinge(MeshData& mesh, float fold) const
{
    constexpr auto knuckles = 9;
    auto iron = SurfaceStyle {
        .tone = ironTone, .medium = Medium::Stone, .objectId = hardwareId};
    auto length = spanPlan.width / (float) knuckles;

    for (auto knuckle = 0; knuckle < knuckles; ++knuckle)
    {
        auto from = -spanPlan.width * 0.5f + length * (float) knuckle;
        auto radius = knuckle % 2 == 0 ? hingeRadius : hingeRadius * 0.8f;
        addTube(mesh,
                {{from + 0.003f, -hingeDrop, -hingeRadius},
                 {from + length - 0.003f, -hingeDrop, -hingeRadius}},
                radius,
                14,
                iron);
    }

    // A strap from the hinge up each margin of the front face.
    for (auto side:
         {0.5f * SpanPattern::margin, spanPlan.width - 0.5f * SpanPattern::margin})
    {
        auto strap = 0.34f;
        auto world = frameAt(SheetFace::Front, side, strap * 0.5f, fold);
        auto local = spanPlan.frame.inverse() * world;
        addBox(mesh,
               local.movedTo(local.pointAlong(0.f, 0.003f, 0.f)),
               {0.05f, 0.01f, strap},
               iron);
    }
}

void SpanPanel::addStruts(MeshData& mesh, const SpanPose& pose) const
{
    auto iron = SurfaceStyle {
        .tone = ironTone, .medium = Medium::Stone, .objectId = hardwareId};
    auto tread = std::max(1, spanPlan.treadCount / 3);
    auto held = (spanPlan.treadStart(tread) + spanPlan.treadEnd(tread)) * 0.5f;

    for (auto side:
         {0.5f * SpanPattern::margin, spanPlan.width - 0.5f * SpanPattern::margin})
    {
        auto foot = Vec3 {side - spanPlan.width * 0.5f, -strutFoot, -0.05f};
        auto head = spanSurface.pointBelow({side, held}, 0.f, pose);
        auto along = normalize(head - foot);

        // The sleeve is fixed in length and the rod slides out of it.
        addTube(mesh, {foot, foot + along * 0.8f}, 0.026f, 14, iron);
        addTube(mesh, {foot + along * 0.4f, head}, 0.017f, 14, iron);
        addBox(mesh,
               Frame::at(foot + Vec3 {0.f, 0.f, 0.025f}),
               {0.12f, 0.2f, 0.05f},
               iron);
        addTube(mesh,
                {head - Vec3 {0.045f, 0.f, 0.f}, head + Vec3 {0.045f, 0.f, 0.f}},
                0.022f,
                14,
                iron);
    }
}

MeshData SpanPanel::detailMesh(float fold, bool isImpressed) const
{
    auto mesh = MeshData {};
    auto pose = spanSurface.poseAt(fold);
    addInk(mesh, pose, isImpressed);
    addHinge(mesh, fold);
    addStruts(mesh, pose);
    return mesh;
}

Vector<SpanWalkSurface> SpanPanel::treads() const
{
    auto result = Vector<SpanWalkSurface> {};

    for (auto tread = 0; tread < spanPlan.treadCount; ++tread)
    {
        auto isLast = tread == spanPlan.treadCount - 1;
        auto start = tread == 0 ? 0.f : spanPlan.treadStart(tread);
        auto end = spanPlan.treadEnd(tread) + (isLast ? SpanPlan::endMargin : 0.f);
        auto frame = frameAt(
            SheetFace::Back, spanPlan.width * 0.5f, (start + end) * 0.5f, 1.f);
        auto depth = end - start;

        // The rolled edge closes on the far landing.
        if (isLast)
        {
            depth += SpanPlan::rollRadius;
            frame.position += frame.forward * (SpanPlan::rollRadius * 0.5f);
        }

        result.add(
            {"span.tread." + std::to_string(tread), frame, spanPlan.width, depth});
    }

    return result;
}

SpanWalkSurface SpanPanel::undersideLanding() const
{
    constexpr auto headroom = 2.15f;
    constexpr auto depth = 1.2f;

    auto middle =
        Vec3 {0.f, spanPlan.climb - headroom, -spanPlan.reach + depth * 0.5f};
    return {
        "span.underside", spanPlan.frame * Frame::at(middle), spanPlan.width, depth};
}

Vector<SpanWalkSurface> SpanPanel::margins(float fold) const
{
    auto result = Vector<SpanWalkSurface> {};
    auto margin = SpanPattern::margin;

    auto addBand =
        [&](const std::string& id, float from, float to, float u, SheetFace face)
    {
        result.add(
            {id, frameAt(face, u, (from + to) * 0.5f, fold), margin, to - from});
    };

    for (auto face: {SheetFace::Back, SheetFace::Front})
    {
        auto faceName = std::string {face == SheetFace::Back ? "back." : "front."};

        for (auto isLeft: {true, false})
        {
            auto u = isLeft ? margin * 0.5f : spanPlan.width - margin * 0.5f;
            auto prefix = "span.margin." + faceName + (isLeft ? "left." : "right.");

            for (auto tread = 0; tread < spanPlan.treadCount; ++tread)
            {
                auto number = std::to_string(tread);
                auto isLast = tread == spanPlan.treadCount - 1;
                auto start = tread == 0 ? 0.f : spanPlan.treadStart(tread);
                auto end = spanPlan.treadEnd(tread);
                addBand(prefix + "tread." + number,
                        start,
                        end + (isLast ? SpanPlan::endMargin : 0.f),
                        u,
                        face);

                if (!isLast)
                    addBand(prefix + "riser." + number,
                            end,
                            spanPlan.treadStart(tread + 1),
                            u,
                            face);
            }
        }
    }

    result.add({"span.margin.top",
                frameAt(SheetFace::Roll,
                        spanPlan.width * 0.5f,
                        spanSurface.rollLength() * 0.5f,
                        fold),
                spanPlan.width,
                spanSurface.rollLength()});
    return result;
}
} // namespace MissingFigure
