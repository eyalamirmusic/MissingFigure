#include "CourtObstacles.h"

#include "SceneParts.h"

#include <Figures/Curves.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
float part(const Vec3& vector, int axis)
{
    return axis == 0 ? vector.x : axis == 1 ? vector.y : vector.z;
}

void setPart(Vec3& vector, int axis, float value)
{
    (axis == 0 ? vector.x : axis == 1 ? vector.y : vector.z) = value;
}

float wedge(const Vec2& a, const Vec2& b)
{
    return a.x * b.y - a.y * b.x;
}

// One closed solid, cut along the planes its corners lie in; a cell is full when its
// middle is inside. A curve becomes a stair of cells.
class SolidCells
{
public:
    SolidCells(const MeshData& meshToUse, int firstIndex, int indexCount)
        : mesh(meshToUse)
        , first(firstIndex)
        , count(indexCount)
    {
        for (auto axis = 0; axis < 3; ++axis)
            findPlanes(axis);

        for (auto axis = 1; axis < 3; ++axis)
            if (planes[axis].size() > planes[along].size())
                along = axis;

        across = (along + 1) % 3;
        other = (along + 2) % 3;
    }

    void addTo(Vector<CameraObstacle>& obstacles)
    {
        fill();

        auto boxes = Vector<CameraObstacle> {};
        auto volume = 0.f;

        for (auto cell = 0; cell < full.size(); ++cell)
        {
            if (!full[cell])
                continue;

            auto box = takeBox(cell);
            volume += box.size.x * box.size.y * box.size.z;
            boxes.add(box);
        }

        // A slanting tube is nothing like its cells.
        if (volume > ownVolume() * 1.7f)
            return;

        // Nor do balusters matter to the camera.
        for (const auto& box: boxes)
            if (!box.isThin())
                obstacles.add(box);
    }

private:
    struct Hit
    {
        float at = 0.f;
        int step = 0;
    };

    const Vec3& corner(int index) const
    {
        return mesh.vertices[(int) mesh.indices[first + index]].position;
    }

    void findPlanes(int axis)
    {
        constexpr auto apart = 0.1f;

        auto values = Vector<float> {};

        for (auto index = 0; index < count; ++index)
            values.add(part(corner(index), axis));

        std::sort(values.begin(), values.end());

        auto& kept = planes[axis];
        kept.add(values.front());

        for (auto value: values)
            if (value > kept.back() + apart)
                kept.add(value);

        // Both faces of a thin wall stay where they are.
        if (kept.size() == 1)
            kept.add(values.back());
        else
            kept.back() = values.back();
    }

    int cells(int axis) const { return planes[axis].size() - 1; }

    int cellAt(int a, int b, int c) const
    {
        return (c * cells(across) + b) * cells(along) + a;
    }

    void fill()
    {
        full.resize(cells(0) * cells(1) * cells(2));

        for (auto c = 0; c < cells(other); ++c)
            for (auto b = 0; b < cells(across); ++b)
                fillColumn(b, c);
    }

    void fillColumn(int b, int c)
    {
        // Off the middle, where triangles meet.
        auto middle = Vec2 {mix(planes[across][b], planes[across][b + 1], 0.5137f),
                            mix(planes[other][c], planes[other][c + 1], 0.4891f)};
        auto hits = Vector<Hit> {};

        for (auto index = 0; index < count; index += 3)
        {
            auto flat = [&](int which)
            {
                const auto& point = corner(index + which);
                return Vec2 {part(point, across) - middle.x,
                             part(point, other) - middle.y};
            };

            auto w0 = wedge(flat(1), flat(2));
            auto w1 = wedge(flat(2), flat(0));
            auto w2 = wedge(flat(0), flat(1));
            auto isInside = (w0 > 0.f && w1 > 0.f && w2 > 0.f)
                            || (w0 < 0.f && w1 < 0.f && w2 < 0.f);

            if (!isInside)
                continue;

            auto area = w0 + w1 + w2;
            auto at = (part(corner(index), along) * w0
                       + part(corner(index + 1), along) * w1
                       + part(corner(index + 2), along) * w2)
                      / area;

            // Counter-clockwise seen from ahead is a face the column leaves by.
            hits.add({at, area > 0.f ? -1 : 1});
        }

        for (auto a = 0; a < cells(along); ++a)
        {
            auto here = (planes[along][a] + planes[along][a + 1]) * 0.5f;
            auto depth = 0;

            for (const auto& hit: hits)
                if (hit.at < here)
                    depth += hit.step;

            full[cellAt(a, b, c)] = depth > 0;
        }
    }

    // As far as it goes along, then across, then on.
    CameraObstacle takeBox(int cell)
    {
        auto a = cell % cells(along);
        auto b = cell / cells(along) % cells(across);
        auto c = cell / (cells(along) * cells(across));
        auto a1 = a;
        auto b1 = b;
        auto c1 = c;

        auto isFull = [&](int fromB, int toB, int fromC, int toC)
        {
            for (auto z = fromC; z <= toC; ++z)
                for (auto y = fromB; y <= toB; ++y)
                    for (auto x = a; x <= a1; ++x)
                        if (!full[cellAt(x, y, z)])
                            return false;

            return true;
        };

        while (a1 + 1 < cells(along) && full[cellAt(a1 + 1, b, c)])
            ++a1;

        while (b1 + 1 < cells(across) && isFull(b1 + 1, b1 + 1, c, c))
            ++b1;

        while (c1 + 1 < cells(other) && isFull(b, b1, c1 + 1, c1 + 1))
            ++c1;

        for (auto z = c; z <= c1; ++z)
            for (auto y = b; y <= b1; ++y)
                for (auto x = a; x <= a1; ++x)
                    full[cellAt(x, y, z)] = false;

        auto low = Vec3 {};
        auto high = Vec3 {};
        setPart(low, along, planes[along][a]);
        setPart(high, along, planes[along][a1 + 1]);
        setPart(low, across, planes[across][b]);
        setPart(high, across, planes[across][b1 + 1]);
        setPart(low, other, planes[other][c]);
        setPart(high, other, planes[other][c1 + 1]);

        return {Frame::at((low + high) * 0.5f), high - low};
    }

    float ownVolume() const
    {
        auto total = 0.f;
        const auto& origin = corner(0);

        for (auto index = 0; index < count; index += 3)
            total += dot(corner(index) - origin,
                         cross(corner(index + 1) - origin,
                               corner(index + 2) - origin));

        return std::abs(total) / 6.f;
    }

    const MeshData& mesh;
    int first;
    int count;

    Array<Vector<float>, 3> planes;
    int along = 0;
    int across = 1;
    int other = 2;
    Vector<char> full;
};

void addSolids(Vector<CameraObstacle>& obstacles, const CourtLayout& layout)
{
    for (const auto& solid: layout.solids)
        if (!isLeftOutOfCourt(solid.element))
            SolidCells {layout.mesh, solid.firstIndex, solid.indexCount}.addTo(
                obstacles);
}

// What the gardens stand on, a slab about as thick as a step.
void addGround(Vector<CameraObstacle>& obstacles, const RelativityGround& ground)
{
    constexpr auto thickness = 0.25f;

    auto low = ground.corners.front();
    auto high = low;

    for (const auto& corner: ground.corners)
        for (auto axis = 0; axis < 3; ++axis)
        {
            setPart(low, axis, std::min(part(low, axis), part(corner, axis)));
            setPart(high, axis, std::max(part(high, axis), part(corner, axis)));
        }

    auto up = courtUp(ground.gravity);
    auto size = high - low;

    for (auto axis = 0; axis < 3; ++axis)
        setPart(size,
                axis,
                part(size, axis) + std::abs(part(up, axis)) * thickness);

    obstacles.add({Frame::at((low + high - up * thickness) * 0.5f), size});
}

Vector<CameraObstacle> buildObstacles()
{
    auto obstacles = Vector<CameraObstacle> {};
    const auto& scene = relativityScene();

    addSolids(obstacles, courtLayout());
    addSolids(obstacles, rightwardGallery());

    for (const auto& blocker: scene.blockers)
        obstacles.add({blocker.centre, blocker.size});

    for (const auto& ground: scene.grounds)
        addGround(obstacles, ground);

    return obstacles;
}
} // namespace

const Vector<CameraObstacle>& courtObstacles()
{
    static const auto obstacles = buildObstacles();
    return obstacles;
}
} // namespace MissingFigure
