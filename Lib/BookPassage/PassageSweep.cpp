#include "PassageSweep.h"

#include <Desk/PlanShapes.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
class SweepBuilder
{
public:
    SweepBuilder(MeshData& meshToFill, const Sweep& sweepToAdd)
        : mesh(meshToFill)
        , sweep(sweepToAdd)
        , stationCount(sweepToAdd.frames.size())
        , sideCount(sweepToAdd.outlines[0].size())
        , creaseCosine(std::cos(sweepToAdd.creaseAngle))
    {
        place();
        measure();
    }

    void addSides()
    {
        for (auto side = 0; side < sideCount; ++side)
        {
            auto start = 0;

            for (auto band = 1; band <= stationCount - 1; ++band)
                if (band == stationCount - 1 || !isSameFace(band - 1, band, side))
                {
                    addFace(side, start, band);
                    start = band;
                }
        }
    }

    void addEnd(bool isLast)
    {
        auto station = isLast ? stationCount - 1 : 0;
        const auto& outline = sweep.outlines[station];
        const auto& frame = sweep.frames[station];
        auto first = (std::uint32_t) mesh.vertices.size();

        for (const auto& corner: outline)
            mesh.addVertex(
                {.position = frame.pointAlong(corner.x, corner.y, 0.f),
                 .normal = isLast ? frame.forward : -frame.forward,
                 .markDirection = frame.right(),
                 .surface = corner,
                 .tone = sweep.endToneAt(isLast),
                 .mediumId = (std::uint32_t) sweep.mediumAt(
                     isLast ? stationCount - 2 : 0, 0),
                 .objectId = sweep.objectId});

        auto triangles = triangulate(outline);

        for (auto index = 0; index + 2 < triangles.size(); index += 3)
        {
            auto a = first + (std::uint32_t) triangles[index];
            auto b = first + (std::uint32_t) triangles[index + 1];
            auto c = first + (std::uint32_t) triangles[index + 2];

            if (isLast)
                std::swap(b, c);

            mesh.addTriangle(a, b, c);
        }
    }

private:
    int indexOf(int station, int corner) const
    {
        return station * sideCount + (corner + sideCount) % sideCount;
    }

    bool isSameFace(int band, int other, int side) const
    {
        return sweep.mediumAt(band, side) == sweep.mediumAt(other, side)
               && sweep.faceOf(band, side) == sweep.faceOf(other, side);
    }

    void place()
    {
        for (auto station = 0; station < stationCount; ++station)
            for (const auto& corner: sweep.outlines[station])
                positions.add(
                    sweep.frames[station].pointAlong(corner.x, corner.y, 0.f));
    }

    // How far along each corner's own line, and round the outline.
    void measure()
    {
        travelled.resize(positions.size(), 0.f);
        round.resize(positions.size(), 0.f);

        for (auto station = 0; station < stationCount; ++station)
            for (auto corner = 0; corner < sideCount; ++corner)
            {
                auto index = indexOf(station, corner);

                if (station > 0)
                {
                    auto before = index - sideCount;
                    travelled[index] =
                        travelled[before]
                        + length(positions[index] - positions[before]);
                }

                if (corner > 0)
                    round[index] =
                        round[index - 1]
                        + length(positions[index] - positions[index - 1]);
            }
    }

    Vec3 alongAt(int station, int corner) const
    {
        auto before = std::max(station - 1, 0);
        auto after = std::min(station + 1, stationCount - 1);
        return normalize(positions[indexOf(after, corner)]
                         - positions[indexOf(before, corner)]);
    }

    Vec3 sideNormal(int station, int side, int corner) const
    {
        auto across = positions[indexOf(station, side + 1)]
                      - positions[indexOf(station, side)];
        return normalize(cross(alongAt(station, corner), across));
    }

    Vec3 normalAt(int station, int side, bool isAtEnd) const
    {
        auto corner = side + (isAtEnd ? 1 : 0);
        auto neighbour = (side + (isAtEnd ? 1 : sideCount - 1)) % sideCount;
        auto own = sideNormal(station, side, corner);
        auto other = sideNormal(station, neighbour, corner);
        return dot(own, other) > creaseCosine ? normalize(own + other) : own;
    }

    float measuredAcross(int station, int side, bool isAtEnd) const
    {
        const auto& corner =
            sweep.outlines[station][(side + (isAtEnd ? 1 : 0)) % sideCount];

        switch (sweep.marksOf(side))
        {
            case SweepMarks::Upward:
                return corner.y;

            case SweepMarks::Inward:
                return corner.x;

            case SweepMarks::RoundTheOutline:
                break;
        }

        return round[indexOf(station, side)]
               + (isAtEnd ? length(positions[indexOf(station, side + 1)]
                                   - positions[indexOf(station, side)])
                          : 0.f);
    }

    void addFace(int side, int fromStation, int toStation)
    {
        auto first = (std::uint32_t) mesh.vertices.size();
        auto medium = sweep.mediumAt(fromStation, side);

        for (auto station = fromStation; station <= toStation; ++station)
            for (auto isAtEnd: {false, true})
            {
                auto corner = side + (isAtEnd ? 1 : 0);
                auto index = indexOf(station, corner);
                auto normal = normalAt(station, side, isAtEnd);
                auto along = alongAt(station, corner);
                auto band = std::min(station, toStation - 1);

                mesh.addVertex(
                    {.position = positions[index],
                     .normal = normal,
                     .markDirection = normalize(along - normal * dot(along, normal)),
                     .surface = {travelled[index],
                                 measuredAcross(station, side, isAtEnd)},
                     .tone = sweep.toneAt({station, band, side, isAtEnd}),
                     .mediumId = (std::uint32_t) medium,
                     .objectId = sweep.objectId});
            }

        for (auto band = 0; band < toStation - fromStation; ++band)
        {
            auto near = first + (std::uint32_t) band * 2;
            mesh.addTriangle(near, near + 2, near + 3);
            mesh.addTriangle(near, near + 3, near + 1);
        }
    }

    MeshData& mesh;
    const Sweep& sweep;
    int stationCount;
    int sideCount;
    float creaseCosine;

    Vector<Vec3> positions;
    Vector<float> travelled;
    Vector<float> round;
};
} // namespace

void addSweep(MeshData& mesh, const Sweep& sweep)
{
    auto builder = SweepBuilder {mesh, sweep};
    builder.addSides();
    builder.addEnd(false);
    builder.addEnd(true);
}
} // namespace MissingFigure
