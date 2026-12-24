#include "PlayerMark.h"

#include <Figures/Curves.h>

#include <cmath>

namespace MissingFigure
{
namespace
{
// As addTube lays out six sides: a ring of seven for each point, then its two ends.
constexpr auto ringVertices = 7;
constexpr auto endVertices = 12;
} // namespace

PlayerMark::PlayerMark(const MeshData& person, int startToUse)
    : start(startToUse)
{
    for (auto vertex = start; vertex < person.vertices.size(); ++vertex)
        rest.vertices.add(person.vertices[vertex]);

    for (auto index: person.indices)
        if ((int) index >= start)
            rest.indices.add(index - (std::uint32_t) start);

    auto next = 0;
    auto ring = 0;

    for (auto ringsOfTube: {2, 3, 3})
    {
        if (next >= rest.vertices.size())
            break;

        auto middles = Array<Vec3, 3> {};

        for (auto own = 0; own < ringsOfTube; ++own)
            for (auto side = 0; side < ringVertices; ++side)
            {
                middles[own] +=
                    rest.vertices[next++].position / (float) ringVertices;
                rings.add(ring + own);
            }

        for (auto end = 0; end < endVertices; ++end)
        {
            auto place = rest.vertices[next++].position;
            auto isLast = distance(place, middles[ringsOfTube - 1])
                          < distance(place, middles[0]);
            rings.add(isLast ? ring + ringsOfTube - 1 : ring);
        }

        ring += ringsOfTube;
    }
}

void PlayerMark::addTo(MeshData& mesh) const
{
    mesh.append(rest);
}

void PlayerMark::place(const FormSkinSource& source,
                       const FormSkin& skin,
                       float stage,
                       MeshData& mesh,
                       int first) const
{
    if (rings.empty())
        return;

    const auto& fork = skin.fork();
    auto over = easeBetween(0.3f, 0.95f, stage);

    // Once the scales carry the fork themselves, this one goes in under them.
    auto sunk = easeBetween(0.9f, 1.f, stage);

    auto middles = Array<Vec3, ringCount> {};
    auto counts = Array<int, ringCount> {};
    middles.fill({});
    counts.fill(0);

    for (auto index = 0; index < rings.size(); ++index)
    {
        middles[rings[index]] += source.person.vertices[start + index].position;
        ++counts[rings[index]];
    }

    const int bound[ringCount] = {fork.stem,
                                  fork.parting,
                                  fork.parting,
                                  fork.branches[0][0],
                                  fork.branches[0][1],
                                  fork.parting,
                                  fork.branches[1][0],
                                  fork.branches[1][1]};

    auto placed = Array<Vec3, ringCount> {};

    for (auto ring = 0; ring < ringCount; ++ring)
    {
        middles[ring] = middles[ring] / (float) counts[ring];
        auto out = skin.forkNormalAt(bound[ring]);
        auto onSkin =
            skin.pointAtLizardVertex(bound[ring]) + out * (0.001f - 0.006f * sunk);

        // Straight across would cut under the round of the wrist.
        placed[ring] = lerp(middles[ring] * source.personScale, onSkin, over)
                       + out * (0.004f * std::sin(pi * over) * (1.f - sunk));
    }

    for (auto index = 0; index < rings.size(); ++index)
    {
        auto ring = rings[index];
        auto& vertex = mesh.vertices[first + index];
        vertex = source.person.vertices[start + index];
        vertex.position = placed[ring]
                          + (vertex.position - middles[ring])
                                * (source.personScale * (1.f - sunk));
    }
}
} // namespace MissingFigure
