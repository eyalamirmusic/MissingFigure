#include "PaperStrip.h"

#include "DeskSite.h"

#include <Reptiles/DeskSurface.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto stripId = std::uint32_t {950};
constexpr auto stripTone = 0.8f;

// Metres, down from the walked ground.
constexpr auto topDepth = 0.006f;
constexpr auto paperThickness = 0.03f;

constexpr auto curveBands = 6;

struct Outline
{
    Vector<Vec2> corners;
    Vec2 low {1.e6f, 1.e6f};
    Vec2 high {-1.e6f, -1.e6f};
    bool isCurved = false;
};

Outline outlineOf(const SurfacePatch& patch)
{
    auto result = Outline {};

    for (auto edge = 0; edge < patch.edgeCount(-1); ++edge)
    {
        const auto& corner = patch.edges[edge].from;
        result.corners.add(corner);
        result.low = {std::min(result.low.x, corner.x),
                      std::min(result.low.y, corner.y)};
        result.high = {std::max(result.high.x, corner.x),
                       std::max(result.high.y, corner.y)};
        result.isCurved = result.isCurved || !patch.isStraight(patch.edges[edge]);
    }

    return result;
}

MeshVertex vertexAt(const Vec3& position,
                    const Vec3& normal,
                    const Vec3& along,
                    const Vec2& surface)
{
    return {.position = position,
            .normal = normal,
            .markDirection = along,
            .surface = surface,
            .tone = stripTone,
            .mediumId = (std::uint32_t) Medium::Paper,
            .objectId = stripId};
}

// One convex piece, folded along its own lines only, with both sides and its rim.
void addPiece(MeshData& mesh, const SurfacePatch& patch, const Vector<Vec2>& corners)
{
    auto count = corners.size();

    auto addFace = [&](float depth, float side)
    {
        auto first = std::uint32_t {};

        for (auto index = 0; index < count; ++index)
        {
            auto axes = patch.axesAt(corners[index]);
            auto vertex = mesh.addVertex(vertexAt(axes.pointAlong(0.f, -depth, 0.f),
                                                  axes.up * side,
                                                  axes.right(),
                                                  corners[index]));

            if (index == 0)
                first = vertex;
        }

        for (auto index = 1; index + 1 < count; ++index)
        {
            auto one = first + (std::uint32_t) index;

            if (side > 0.f)
                mesh.addTriangle(first, one, one + 1);
            else
                mesh.addTriangle(first, one + 1, one);
        }
    };

    addFace(topDepth, 1.f);
    addFace(topDepth + paperThickness, -1.f);

    for (auto index = 0; index < count; ++index)
    {
        const auto& from = corners[index];
        const auto& to = corners[(index + 1) % count];
        auto one = patch.axesAt(from);
        auto other = patch.axesAt(to);
        auto along = other.position - one.position;

        if (length(along) < 1.e-4f)
            continue;

        along = normalize(along);
        auto outward = normalize(cross(along, one.up));
        auto width = length(to - from);
        constexpr auto bottom = topDepth + paperThickness;

        auto a = mesh.addVertex(
            vertexAt(one.pointAlong(0.f, -bottom, 0.f), outward, along, {}));
        auto b = mesh.addVertex(vertexAt(
            other.pointAlong(0.f, -bottom, 0.f), outward, along, {width, 0.f}));
        auto c = mesh.addVertex(vertexAt(other.pointAlong(0.f, -topDepth, 0.f),
                                         outward,
                                         along,
                                         {width, paperThickness}));
        auto d = mesh.addVertex(vertexAt(one.pointAlong(0.f, -topDepth, 0.f),
                                         outward,
                                         along,
                                         {0.f, paperThickness}));
        mesh.addTriangle(a, b, c);
        mesh.addTriangle(a, c, d);
    }
}
} // namespace

bool isOverAir(const SurfacePatch& patch)
{
    // Feet reach a little; in desk units.
    constexpr auto footReach = 0.045f;
    constexpr auto samples = 6;

    auto outline = outlineOf(patch);

    for (auto across = 0; across <= samples; ++across)
        for (auto along = 0; along <= samples; ++along)
        {
            auto size = outline.high - outline.low;
            auto point =
                outline.low
                + Vec2 {size.x * (float) across, size.y * (float) along}
                      * (1.f / (float) samples);

            if (!patch.isInside(point, 0.f))
                continue;

            auto place = siteToDesk(patch.axesAt(point)).position;

            if (deskSurface().reach(place).distance > footReach)
                return true;
        }

    return false;
}

void addPaperStrip(MeshData& mesh,
                   const SurfaceNetwork& network,
                   const Vector<RouteStop>& round)
{
    auto done = Vector<std::string> {};

    for (const auto& stop: round)
    {
        const auto& patch = network.patch(network.find(stop.patch));

        if (done.contains(stop.patch) || !isOverAir(patch))
            continue;

        done.add(stop.patch);
        auto outline = outlineOf(patch);

        if (!outline.isCurved)
        {
            addPiece(mesh, patch, outline.corners);
            continue;
        }

        for (auto band = 0; band < curveBands; ++band)
        {
            auto height = (outline.high.y - outline.low.y) / (float) curveBands;
            auto low = outline.low.y + height * (float) band;
            auto high = low + height;
            addPiece(mesh,
                     patch,
                     {{outline.low.x, low},
                      {outline.high.x, low},
                      {outline.high.x, high},
                      {outline.low.x, high}});
        }
    }
}
} // namespace MissingFigure
