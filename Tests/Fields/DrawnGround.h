#pragma once

#include <Core/MeshData.h>

#include <algorithm>
#include <cmath>

namespace FieldsWalkChecks
{
using namespace MissingFigure;

constexpr auto none = -1.e6f;

// What is drawn, looked down on.
class DrawnGround
{
public:
    explicit DrawnGround(const MeshData& meshToRead)
        : mesh(meshToRead)
    {
        cells.resize(columns * rows);

        for (auto index = 0; index < mesh.indices.size(); index += 3)
        {
            auto low = Vec3 {1.e6f, 1.e6f, 1.e6f};
            auto high = -low;

            for (auto corner = 0; corner < 3; ++corner)
            {
                const auto& point = at(index + corner);
                low = {std::min(low.x, point.x), 0.f, std::min(low.z, point.z)};
                high = {std::max(high.x, point.x), 0.f, std::max(high.z, point.z)};
            }

            if (high.x < west || low.x > -west || high.z < north
                || low.z > north + (float) rows * cell)
                continue;

            for (auto row = rowOf(low.z); row <= rowOf(high.z); ++row)
                for (auto column = columnOf(low.x); column <= columnOf(high.x);
                     ++column)
                    cells[row * columns + column].add(index);
        }
    }

    // The highest surface here that is below `ceiling`, whichever way it faces.
    float below(const Vec3& point, float ceiling) const
    {
        auto highest = none;

        for (auto index: cells[rowOf(point.z) * columns + columnOf(point.x)])
        {
            const auto& a = at(index);
            const auto& b = at(index + 1);
            const auto& c = at(index + 2);

            auto side = [&](const Vec3& p, const Vec3& q)
            {
                return (q.x - p.x) * (point.z - p.z) - (q.z - p.z) * (point.x - p.x);
            };

            auto nearA = side(b, c);
            auto nearB = side(c, a);
            auto nearC = side(a, b);
            auto area = nearA + nearB + nearC;

            // On an edge counts as on both sides of it.
            auto least = -1.e-3f * area * area;

            if (std::abs(area) < 1.e-7f || nearA * area < least
                || nearB * area < least || nearC * area < least)
                continue;

            auto height = (a.y * nearA + b.y * nearB + c.y * nearC) / area;

            if (height < ceiling)
                highest = std::max(highest, height);
        }

        return highest;
    }

private:
    const Vec3& at(int index) const
    {
        return mesh.vertices[(int) mesh.indices[index]].position;
    }

    static int columnOf(float x)
    {
        return std::clamp((int) ((x - west) / cell), 0, columns - 1);
    }

    static int rowOf(float z)
    {
        return std::clamp((int) ((z - north) / cell), 0, rows - 1);
    }

    // All that is flown over.
    static constexpr auto cell = 4.f;
    static constexpr auto west = -200.f;
    static constexpr auto north = -408.f;
    static constexpr auto columns = 100;
    static constexpr auto rows = 168;

    const MeshData& mesh;
    Vector<Vector<int>> cells;
};
} // namespace FieldsWalkChecks
