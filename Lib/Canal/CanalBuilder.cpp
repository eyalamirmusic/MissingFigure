#include "CanalBuilder.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto landId = 999u;
constexpr auto firstCanalId = 1000u;
constexpr auto canalIdCount = 12000u;
constexpr auto shortestStone = 0.12f;

// 0 to 1, the same for the same stone every time.
float stoneChance(int first, int second)
{
    auto bits =
        (std::uint32_t) first * 374761393u + (std::uint32_t) second * 668265263u;
    bits = (bits ^ (bits >> 13)) * 1274126177u;
    return (float) ((bits ^ (bits >> 16)) & 0xffffu) / 65535.f;
}

// A stretch of a course between two openings; its ends may slant.
struct CourseRun
{
    Vec2 atFoot;
    Vec2 atTop;
};

void cutOpening(Vector<CourseRun>& runs, float centre, float footHalf, float topHalf)
{
    auto kept = Vector<CourseRun> {};

    for (const auto& run: runs)
    {
        auto isBeside =
            centre + footHalf <= run.atFoot.x || centre - footHalf >= run.atFoot.y;

        if (isBeside)
        {
            kept.add(run);
            continue;
        }

        auto left = CourseRun {{run.atFoot.x, centre - footHalf},
                               {run.atTop.x, centre - topHalf}};
        auto right = CourseRun {{centre + footHalf, run.atFoot.y},
                                {centre + topHalf, run.atTop.y}};

        if (left.atFoot.y - left.atFoot.x > 1.e-3f)
            kept.add(left);

        if (right.atFoot.y - right.atFoot.x > 1.e-3f)
            kept.add(right);
    }

    runs = kept;
}

// Courses as near the wished height as fit between the heights that must be kept.
Vector<float> courseHeights(const CanalPlan::Range& y,
                            float wished,
                            const Vector<WallOpening>& openings)
{
    auto fixed = Vector<float> {y.from, y.to};

    for (const auto& opening: openings)
    {
        fixed.add(std::clamp(opening.foot, y.from, y.to));

        if (!opening.isRound)
            fixed.add(std::clamp(opening.top, y.from, y.to));
    }

    std::sort(fixed.begin(), fixed.end());
    auto result = Vector<float> {y.from};

    for (auto height: fixed)
    {
        auto from = result.back();
        auto rise = height - from;

        if (rise < 1.e-3f)
            continue;

        auto count = std::max(1, (int) std::lround(rise / wished));

        for (auto course = 1; course <= count; ++course)
            result.add(from + rise * (float) course / (float) count);
    }

    return result;
}

float signedVolumeOf(const Vector<Vector<Vec3>>& rings)
{
    auto volume = 0.f;
    auto origin = rings[0][0];
    auto count = rings[0].size();

    auto addFace = [&](const Vec3& a, const Vec3& b, const Vec3& c)
    { volume += dot(a - origin, cross(b - origin, c - origin)); };

    for (auto ring = 0; ring + 1 < rings.size(); ++ring)
    {
        for (auto side = 0; side < count; ++side)
        {
            auto next = (side + 1) % count;
            addFace(rings[ring][side], rings[ring][next], rings[ring + 1][next]);
            addFace(rings[ring][side], rings[ring + 1][next], rings[ring + 1][side]);
        }
    }

    return volume;
}

void addFacet(MeshData& mesh, const Vector<Vec3>& corners, const SurfaceStyle& style)
{
    auto distinct = Vector<Vec3> {};

    for (const auto& corner: corners)
        if (!distinct.contains(corner))
            distinct.add(corner);

    if (distinct.size() < 3)
        return;

    auto normal = Vec3 {};

    for (auto i = 1; i + 1 < distinct.size(); ++i)
        normal += cross(distinct[i] - distinct[0], distinct[i + 1] - distinct[0]);

    normal = normalize(normal);
    auto level = cross({0.f, 1.f, 0.f}, normal);
    auto along =
        lengthSquared(level) > 1.e-4f ? normalize(level) : Vec3 {1.f, 0.f, 0.f};
    along = normalize(along - normal * dot(along, normal));
    addPolygon(mesh, distinct, {{}, along, cross(normal, along), {}}, style);
}
} // namespace

float WallOpening::halfWidthAt(float y) const
{
    if (y >= top)
        return 0.f;

    auto above = isRound ? y - (top - halfWidth) : 0.f;
    return above <= 0.f ? halfWidth
                        : std::sqrt(halfWidth * halfWidth - above * above);
}

Vector<float> canalSteps(float from, float to, float step)
{
    auto count = std::max(1, (int) std::ceil((to - from) / step - 1.e-3f));
    auto result = Vector<float> {};

    for (auto i = 0; i <= count; ++i)
        result.add(from + (to - from) * (float) i / (float) count);

    return result;
}

SurfaceStyle CanalBuilder::styleFor(const CanalFinish& finish)
{
    auto ownId = firstCanalId + solidCount++ % canalIdCount;
    return {.tone = finish.tone,
            .medium = finish.medium,
            .objectId = finish.isLand ? landId : ownId};
}

void CanalBuilder::inFrame(const Frame& newFrame, const std::function<void()>& build)
{
    auto outer = frame;
    frame = newFrame;
    build();
    frame = outer;
}

void CanalBuilder::addBlock(const Range& x,
                            const Range& y,
                            const Range& d,
                            const CanalFinish& finish)
{
    addPrism({{x.from, y.from}, {x.to, y.from}, {x.to, y.to}, {x.from, y.to}},
             d,
             finish);
}

void CanalBuilder::addPrism(const Vector<Vec2>& outline,
                            const Range& d,
                            const CanalFinish& finish)
{
    auto corners = Vector<Vec2> {};

    for (const auto& corner: outline)
        if (corners.empty()
            || (distance(corner, corners.back()) > 1.e-4f
                && distance(corner, corners.front()) > 1.e-4f))
            corners.add(corner);

    if (corners.size() < 3)
        return;

    auto style = styleFor(finish);
    auto right = frame.right();
    auto up = frame.up;
    auto forward = frame.forward;
    auto front = Vector<Vec3> {};
    auto back = Vector<Vec3> {};

    for (auto i = 0; i < corners.size(); ++i)
    {
        const auto& mirrored = corners[corners.size() - 1 - i];
        front.add(point(corners[i].x, corners[i].y, d.from));
        back.add(point(mirrored.x, mirrored.y, d.to));
    }

    addPolygon(mesh, front, {{}, right, up, {}}, style);
    addPolygon(mesh, back, {{}, -right, up, {}}, style);

    for (auto i = 0; i < corners.size(); ++i)
    {
        const auto& a = corners[i];
        const auto& b = corners[(i + 1) % corners.size()];
        auto side = normalize(b - a);
        addPolygon(mesh,
                   {point(a.x, a.y, d.to),
                    point(b.x, b.y, d.to),
                    point(b.x, b.y, d.from),
                    point(a.x, a.y, d.from)},
                   {{}, right * side.x + up * side.y, -forward, {}},
                   style);
    }
}

void CanalBuilder::addStones(const Range& x,
                             const Range& y,
                             const Range& d,
                             const StoneBond& bond,
                             const Vector<WallOpening>& openings)
{
    auto heights = courseHeights(y, bond.courseHeight, openings);

    for (auto course = 0; course + 1 < heights.size(); ++course)
    {
        auto foot = heights[course];
        auto top = heights[course + 1];
        auto runs = Vector<CourseRun> {{{x.from, x.to}, {x.from, x.to}}};

        for (const auto& opening: openings)
            if (foot > opening.foot - 1.e-3f && foot < opening.top - 1.e-3f)
                cutOpening(runs,
                           opening.centre,
                           opening.halfWidthAt(foot),
                           opening.isRound ? opening.halfWidthAt(top)
                                           : opening.halfWidth);

        auto shift = course % 2 == 0 ? 0.f : 0.5f;

        for (const auto& run: runs)
        {
            auto left = Vec2 {run.atFoot.x, run.atTop.x};
            auto innermost = std::max(left.x, left.y) + shortestStone;
            auto outermost = std::min(run.atFoot.y, run.atTop.y) - shortestStone;
            auto joint =
                (int) std::ceil(innermost / bond.stoneLength - shift - 0.5f);

            auto addStone = [&](const Vec2& right)
            {
                auto chance =
                    stoneChance(course * 53 + (int) (y.from * 100.f), joint);
                addPrism(
                    {{left.x, foot}, {right.x, foot}, {right.y, top}, {left.y, top}},
                    d,
                    {bond.tone + (chance * 2.f - 1.f) * bond.variation});
                left = right;
            };

            for (;; ++joint)
            {
                auto wander = (stoneChance(course, joint) - 0.5f) * 0.3f;
                auto at = ((float) joint + shift + wander) * bond.stoneLength;

                if (at < innermost)
                    continue;

                if (at > outermost)
                    break;

                addStone({at, at});
            }

            addStone({run.atFoot.y, run.atTop.y});
        }
    }
}

void CanalBuilder::addPaving(const Range& x,
                             const Range& d,
                             float top,
                             const StoneBond& bond,
                             float thickness)
{
    auto laid = Frame {point(0.f, top, 0.f), frame.forward, -frame.up};
    inFrame(laid, [&] { addStones(x, d, {0.f, thickness}, bond); });
}

void CanalBuilder::addArchRing(const WallOpening& opening,
                               const Range& d,
                               float breadth,
                               const CanalFinish& finish,
                               int stoneCount)
{
    constexpr auto proud = 0.03f;
    auto depth = Range {d.from - proud, d.to + proud};
    auto spring = opening.top - opening.halfWidth;
    auto inner = opening.halfWidth;
    auto outer = inner + breadth;

    auto rows = canalSteps(opening.foot, spring, 0.42f);

    for (auto row = 0; row + 1 < rows.size(); ++row)
    {
        auto y = Range {rows[row], rows[row + 1]};
        auto centre = opening.centre;
        addBlock({centre - outer, centre - inner}, y, depth, finish);
        addBlock({centre + inner, centre + outer}, y, depth, finish);
    }

    for (auto stone = 0; stone < stoneCount; ++stone)
    {
        auto on = [&](int joint, float radius)
        {
            auto angle = pi * (float) joint / (float) stoneCount;
            return Vec2 {opening.centre + std::cos(angle) * radius,
                         spring + std::sin(angle) * radius};
        };

        addPrism({on(stone, inner),
                  on(stone, outer),
                  on(stone + 1, outer),
                  on(stone + 1, inner)},
                 depth,
                 finish);
    }
}

void CanalBuilder::addStair(const Frame& foot,
                            const StairFlight& flight,
                            const CanalFinish& finish)
{
    addStairFlight(mesh, frame * foot, flight, styleFor(finish));
}

void CanalBuilder::addTube(const Vector<Vec3>& points,
                           float radius,
                           const CanalFinish& finish,
                           int sides)
{
    auto placed = Vector<Vec3> {};

    for (const auto& corner: points)
        placed.add(frame.pointToWorld(corner));

    MissingFigure::addTube(mesh, placed, radius, sides, styleFor(finish));
}

void CanalBuilder::addRail(const Vector<Vec3>& feet, float height)
{
    auto iron = CanalFinish {0.22f};
    auto rail = Vector<Vec3> {};

    for (const auto& foot: feet)
    {
        rail.add(foot + Vec3 {0.f, height, 0.f});
        addTube({foot - Vec3 {0.f, 0.03f, 0.f}, rail.back()}, 0.016f, iron);
    }

    addTube(rail, 0.024f, iron);

    for (auto& corner: rail)
        corner.y -= height * 0.5f;

    addTube(rail, 0.012f, iron);
}

void CanalBuilder::addRing(const Vec3& centre,
                           const Vec3& axis,
                           float radius,
                           float thickness)
{
    auto across = anyPerpendicular(axis);
    auto other = cross(axis, across);
    auto points = Vector<Vec3> {};

    for (auto i = 0; i <= 14; ++i)
    {
        auto angle = twoPi * (float) i / 14.f - halfPi;
        points.add(centre
                   + (across * std::cos(angle) + other * std::sin(angle)) * radius);
    }

    // The ends run into each other rather than meet, so each keeps its cap.
    points.back() += (points[1] - points[0]) * 0.1f;
    addTube(points, thickness, {0.2f});
}

void CanalBuilder::addBall(const Vec3& centre,
                           const Vec3& radii,
                           const CanalFinish& finish)
{
    constexpr auto rows = 8;
    constexpr auto columns = 12;
    auto style = styleFor(finish);
    auto first = (std::uint32_t) mesh.vertices.size();

    for (auto row = 0; row <= rows; ++row)
    {
        for (auto column = 0; column <= columns; ++column)
        {
            auto fall = pi * (float) row / (float) rows;
            auto turn = twoPi * (float) (column % columns) / (float) columns;

            // Exactly on the pole, so that the top and bottom close.
            auto ring = row == 0 || row == rows ? 0.f : std::sin(fall);
            auto way =
                Vec3 {std::cos(turn) * ring, std::cos(fall), std::sin(turn) * ring};
            auto normal = normalize(
                Vec3 {way.x / radii.x, way.y / radii.y, way.z / radii.z});

            auto vertex = MeshVertex {};
            vertex.position = frame.pointToWorld(
                centre + Vec3 {way.x * radii.x, way.y * radii.y, way.z * radii.z});
            vertex.normal = frame.directionToWorld(normal);
            vertex.markDirection = frame.directionToWorld(
                {-std::sin(turn), 0.f, std::cos(turn)});
            vertex.surface = {turn * radii.x, fall * radii.y};
            vertex.tone = style.tone;
            vertex.mediumId = (std::uint32_t) style.medium;
            vertex.objectId = style.objectId;
            mesh.addVertex(vertex);
        }
    }

    for (auto row = 0; row < rows; ++row)
    {
        for (auto column = 0; column < columns; ++column)
        {
            auto a = first + (std::uint32_t) (row * (columns + 1) + column);
            auto b = a + columns + 1;

            if (row > 0)
                mesh.addTriangle(a, a + 1, b + 1);

            if (row < rows - 1)
                mesh.addTriangle(a, b + 1, b);
        }
    }
}

void CanalBuilder::addLeaves(const Vector<LeafMass>& masses,
                             const CanalFinish& finish)
{
    constexpr auto rows = 8;
    constexpr auto columns = 11;
    auto style = styleFor(finish);

    for (const auto& mass: masses)
    {
        auto placeAt = [&](int row, int column)
        {
            auto fall = pi * (float) row / (float) rows;
            auto turn = twoPi * (float) (column % columns) / (float) columns;
            auto ring = row == 0 || row == rows ? 0.f : std::sin(fall);
            auto lobes = 0.17f * std::sin(turn * 3.f + fall * 2.3f + mass.seed)
                         + 0.12f * std::sin(turn * 4.f - fall * 5.f + mass.seed * 2.7f);
            auto reach = 1.f + lobes * ring;
            return mass.centre
                   + Vec3 {std::cos(turn) * ring * reach * mass.radii.x,
                           std::cos(fall) * mass.radii.y,
                           std::sin(turn) * ring * reach * mass.radii.z};
        };

        auto first = (std::uint32_t) mesh.vertices.size();

        for (auto row = 0; row <= rows; ++row)
        {
            for (auto column = 0; column <= columns; ++column)
            {
                auto around =
                    placeAt(row, column + 1) - placeAt(row, column + columns - 1);
                auto down = placeAt(std::min(row + 1, rows), column)
                            - placeAt(std::max(row - 1, 0), column);
                auto normal = row == 0      ? Vec3 {0.f, 1.f, 0.f}
                              : row == rows ? Vec3 {0.f, -1.f, 0.f}
                                            : normalize(cross(around, down));

                // Up the crown, leaning one way and the other.
                auto lean = std::sin(mass.seed + (float) (row + column * 2));
                auto stroke = Vec3 {0.3f * lean, 1.f, 0.3f * std::cos(mass.seed)};

                if (row == 0 || row == rows)
                    stroke = {1.f, 0.f, 0.f};

                stroke = normalize(stroke - normal * dot(stroke, normal));

                auto vertex = MeshVertex {};
                vertex.position = frame.pointToWorld(placeAt(row, column));
                vertex.normal = frame.directionToWorld(normal);
                vertex.markDirection = frame.directionToWorld(stroke);
                vertex.surface = {
                    pi * (float) (rows - row) / (float) rows * mass.radii.y,
                    twoPi * (float) column / (float) columns * mass.radii.x};
                vertex.tone = style.tone;
                vertex.mediumId = (std::uint32_t) style.medium;
                vertex.objectId = style.objectId;
                mesh.addVertex(vertex);
            }
        }

        for (auto row = 0; row < rows; ++row)
        {
            for (auto column = 0; column < columns; ++column)
            {
                auto a = first + (std::uint32_t) (row * (columns + 1) + column);
                auto b = a + columns + 1;

                if (row > 0)
                    mesh.addTriangle(a, a + 1, b + 1);

                if (row < rows - 1)
                    mesh.addTriangle(a, b + 1, b);
            }
        }
    }
}

void CanalBuilder::addLoft(const Vector<Vector<Vec3>>& rings,
                           const CanalFinish& finish)
{
    auto style = styleFor(finish);
    auto placed = rings;
    auto count = rings[0].size();

    for (auto& ring: placed)
    {
        for (auto& corner: ring)
            corner = frame.pointToWorld(corner);
    }

    if (signedVolumeOf(placed) < 0.f)
        for (auto& ring: placed)
            std::reverse(ring.begin(), ring.end());

    for (auto ring = 0; ring + 1 < placed.size(); ++ring)
    {
        for (auto side = 0; side < count; ++side)
        {
            auto next = (side + 1) % count;
            const auto& near = placed[ring];
            const auto& far = placed[ring + 1];

            // As two triangles, since the four corners need not be in one plane.
            addFacet(mesh, {near[side], near[next], far[next]}, style);
            addFacet(mesh, {near[side], far[next], far[side]}, style);
        }
    }

    for (auto side = 0; side + 1 < count / 2; ++side)
    {
        const auto& start = placed.front();
        const auto& end = placed.back();
        auto a = side;
        auto b = side + 1;
        auto c = count - 2 - side;
        auto d = count - 1 - side;

        addFacet(mesh, {start[d], start[c], start[b], start[a]}, style);
        addFacet(mesh, {end[a], end[b], end[c], end[d]}, style);
    }
}

void CanalBuilder::addRelief(const StarOutline& outline,
                             float back,
                             float rim,
                             float bulge,
                             const CanalFinish& finish)
{
    struct Level
    {
        float reach = 1.f;
        float height = 0.f;
    };

    auto levels = Vector<Level> {
        {1.f, rim}, {0.82f, rim + (bulge - rim) * 0.5f}, {0.45f, bulge * 0.94f}};

    auto style = styleFor(finish);
    auto count = outline.corners.size();
    auto first = mesh.vertices.size();

    auto addAt = [&](const Vec2& place, float height)
    {
        auto vertex = MeshVertex {};
        vertex.position = point(place.x, place.y, back - height);
        vertex.markDirection = frame.up;
        vertex.surface = place;
        vertex.tone = style.tone;
        vertex.mediumId = (std::uint32_t) style.medium;
        vertex.objectId = style.objectId;
        return mesh.addVertex(vertex);
    };

    for (const auto& level: levels)
        for (const auto& corner: outline.corners)
            addAt(outline.middle + (corner - outline.middle) * level.reach,
                  level.height);

    auto middle = addAt(outline.middle, bulge);
    auto firstIndex = mesh.indices.size();
    auto vertexAt = [&](int level, int corner)
    { return (std::uint32_t) (first + level * count + corner % count); };

    for (auto corner = 0; corner < count; ++corner)
    {
        for (auto level = 0; level + 1 < levels.size(); ++level)
        {
            auto a = vertexAt(level, corner);
            auto b = vertexAt(level, corner + 1);
            auto c = vertexAt(level + 1, corner + 1);
            auto d = vertexAt(level + 1, corner);
            mesh.addTriangle(a, b, c);
            mesh.addTriangle(a, c, d);
        }

        mesh.addTriangle(vertexAt(levels.size() - 1, corner),
                         vertexAt(levels.size() - 1, corner + 1),
                         middle);
    }

    // Smooth over the front.
    for (auto index = firstIndex; index < mesh.indices.size(); index += 3)
    {
        auto& a = mesh.vertices[(int) mesh.indices[index]];
        auto& b = mesh.vertices[(int) mesh.indices[index + 1]];
        auto& c = mesh.vertices[(int) mesh.indices[index + 2]];
        auto normal = cross(b.position - a.position, c.position - a.position);
        a.normal += normal;
        b.normal += normal;
        c.normal += normal;
    }

    for (auto index = first; index < mesh.vertices.size(); ++index)
    {
        auto& vertex = mesh.vertices[index];
        vertex.normal = normalize(vertex.normal);
        auto along = vertex.markDirection
                     - vertex.normal * dot(vertex.markDirection, vertex.normal);
        vertex.markDirection = normalize(along);
    }

    for (auto corner = 0; corner < count; ++corner)
    {
        const auto& a = outline.corners[corner];
        const auto& b = outline.corners[(corner + 1) % count];
        addFacet(mesh,
                 {point(a.x, a.y, back),
                  point(b.x, b.y, back),
                  point(b.x, b.y, back - rim),
                  point(a.x, a.y, back - rim)},
                 style);
        addFacet(mesh,
                 {point(b.x, b.y, back),
                  point(a.x, a.y, back),
                  point(outline.middle.x, outline.middle.y, back)},
                 style);
    }
}

void CanalBuilder::addSheet(const Sheet& sheet)
{
    auto style = styleFor({1.f, sheet.medium});
    auto columns = sheet.xs.size();
    auto rows = sheet.ds.size();
    auto first = mesh.vertices.size();

    for (auto d: sheet.ds)
    {
        for (auto x: sheet.xs)
        {
            constexpr auto nudge = 0.01f;
            auto slopeX =
                (sheet.heightAt(x + nudge, d) - sheet.heightAt(x - nudge, d))
                / (nudge * 2.f);
            auto slopeD =
                (sheet.heightAt(x, d + nudge) - sheet.heightAt(x, d - nudge))
                / (nudge * 2.f);
            auto marks = sheet.marksAt(x, d);
            auto normal = normalize(frame.up - frame.right() * slopeX
                                    - frame.forward * slopeD);
            auto along = frame.right() * marks.x + frame.forward * marks.y;

            auto vertex = MeshVertex {};
            vertex.position = point(x, sheet.heightAt(x, d), d);
            vertex.normal = normal;
            vertex.markDirection = normalize(along - normal * dot(along, normal));
            vertex.surface = {x, d};
            vertex.tone = sheet.toneAt(x, d);
            vertex.mediumId = (std::uint32_t) style.medium;
            vertex.objectId = style.objectId;
            mesh.addVertex(vertex);
        }
    }

    auto topAt = [&](int column, int row)
    { return mesh.vertices[first + row * columns + column].position; };
    auto bottomAt = [&](int column, int row)
    { return point(sheet.xs[column], sheet.bottom, sheet.ds[row]); };

    style.tone = sheet.toneAt(sheet.xs[0], sheet.ds[0]);

    for (auto row = 0; row + 1 < rows; ++row)
    {
        for (auto column = 0; column + 1 < columns; ++column)
        {
            auto a = (std::uint32_t) (first + row * columns + column);
            auto b = a + (std::uint32_t) columns;
            mesh.addTriangle(a, a + 1, b + 1);
            mesh.addTriangle(a, b + 1, b);
            addFacet(mesh,
                     {bottomAt(column, row + 1),
                      bottomAt(column + 1, row + 1),
                      bottomAt(column + 1, row),
                      bottomAt(column, row)},
                     style);
        }
    }

    auto addSide = [&](int columnA, int rowA, int columnB, int rowB)
    {
        addFacet(mesh,
                 {bottomAt(columnA, rowA),
                  bottomAt(columnB, rowB),
                  topAt(columnB, rowB),
                  topAt(columnA, rowA)},
                 style);
    };

    for (auto column = 0; column + 1 < columns; ++column)
    {
        addSide(column, 0, column + 1, 0);
        addSide(column + 1, rows - 1, column, rows - 1);
    }

    for (auto row = 0; row + 1 < rows; ++row)
    {
        addSide(columns - 1, row, columns - 1, row + 1);
        addSide(0, row + 1, 0, row);
    }
}
} // namespace MissingFigure
