#include "GlassShaders.h"

#include "MarkPatterns.h"
#include "SurfaceForm.h"
#include "SurfaceShaders.h"

namespace MissingFigure
{
using namespace eacp::GPU;

namespace
{
// What one wall lets through: of black glass, and of clear.
constexpr auto darkestWall = 0.2f;
constexpr auto clearWall = 0.985f;

constexpr auto grazingInk = 0.42f;
constexpr auto bendInk = 0.4f;
constexpr auto highlightStrength = 0.8f;

// A stripe on a round form; places and widths are in the normal's own units.
Float stripe(const Float& across, const Float& softness, float middle, float width)
{
    auto edge = max(softness, 0.03f);
    auto covered =
        clamp((width * 0.5f - abs(across - middle)) / edge + 0.5f, 0.f, 1.f);
    return covered * min(width / edge, 1.f);
}
} // namespace

GlassShader::GlassShader()
{
    compile();
}

Float GlassShader::highlight(const Float3& normal,
                             const Float3& position,
                             const Float3& towardEye)
{
    auto across = dot(normal, towardHighlight);
    auto along = dot(normal, besideHighlight);
    auto softness = abs(dfdx(across)) + abs(dfdy(across));

    // A flat pane is all one normal, and would be bare from side to side.
    auto turn = length(dfdx(normal)) + length(dfdy(normal));
    auto step = length(dfdx(position)) + length(dfdy(position));
    auto isRound = smoothstep(0.15f, 0.6f, turn / max(step, 1.e-7f));

    // The far wall, seen from its hollow side, shines less.
    auto swelling =
        dot(dfdx(normal), dfdx(position)) + dot(dfdy(normal), dfdy(position));
    auto strength = select(swelling > 0.f, 1.f, 0.6f);

    auto stripes = max(stripe(across, softness, 0.56f, 0.1f),
                       stripe(across, softness, 0.71f, 0.03f) * 0.7f);
    return stripes * strength * isRound * smoothstep(0.9f, 0.6f, abs(along))
           * smoothstep(0.f, 0.1f, dot(normal, towardEye));
}

void GlassShader::define()
{
    auto input = [this]<typename Value>(Value MeshVertex::* member)
    { return vertexInput<FormVertex, Value>(member); };

    auto place = input(&MeshVertex::position);
    auto worldPlace = model * float4(place, 1.f);
    setPosition(viewProjection * worldPlace);

    auto position = varying(worldPlace.xyz());
    auto normal =
        normalize(varying((model * float4(input(&MeshVertex::normal), 0.f)).xyz()));
    auto towardEye = normalize(eye - position);

    auto turnedAway = 1.f - abs(dot(normal, towardEye));
    auto bend = max(length(dfdx(normal)), length(dfdy(normal))) * texelsPerUnit;

    auto tone = varying(input(&MeshVertex::tone));
    auto wall = mix(darkestWall, clearWall, smoothstep(0.08f, 0.42f, tone))
                * (1.f - pow(max(turnedAway, 1.e-4f), 3.f) * grazingInk)
                * (1.f - smoothstep(0.2f, 0.8f, bend) * bendInk);

    auto marks = surfaceMarks(varying(place),
                              varying(input(&MeshVertex::markDirection)),
                              varying(input(&MeshVertex::surface)));
    auto drawn = lithographMarks(MarkPlace {marks.place,
                                            marks.turnX * texelsPerUnit,
                                            marks.turnY * texelsPerUnit},
                                 tone * 0.f + (float) Medium::Glass,
                                 tone * 0.f + FormVertex::widestBreadth,
                                 wall);

    auto bare = highlight(normal, position, towardEye) * highlightStrength;
    setFragment(float4(mix(wall, drawn, showsMarks), 1.f - bare, 1.f, 1.f));
}
} // namespace MissingFigure
