#include "SurfaceShaders.h"

#include "SurfaceForm.h"

namespace MissingFigure
{
using namespace eacp::GPU;

namespace
{
// Metres in from a side that its light reaches.
constexpr auto sideLightReach = 2.2f;

struct FaceForm
{
    Float2 low;
    Float2 high;
    Float4 sideLight;
    Float wander;
    Float averageDrift;
};

// The broad tone a hand gives a plane, as a share of its own: fixed to the surface,
// and zero on average over the face.
Float modelling(const FaceForm& form, const Float2& place, const Int& seed)
{
    auto size = max(form.high - form.low, 1.e-3f);
    auto reach = min(size, sideLightReach);
    auto average = reach / (size * 3.f);

    auto lightFrom = [&](const Float2& distance)
    {
        auto falloff = clamp(1.f - distance / reach, 0.f, 1.f);
        return falloff * falloff - average;
    };

    auto sides = dot(form.sideLight.xy(), lightFrom(place - form.low))
                 + dot(form.sideLight.zw(), lightFrom(form.high - place));

    auto drift = form.averageDrift * -1.f;

    for (const auto& octave: faceDrift)
        drift =
            drift
            + latticeNoise(place * (1.f / octave.cell), seed + octave.seedOffset).x()
                  * octave.share;

    return sides + drift * form.wander;
}
} // namespace

CasterShader::CasterShader()
{
    compile();
}

void CasterShader::define()
{
    auto position = vertexInput<FormVertex, Vec3>(&FormVertex::position);
    setPosition(lightViewProjection * (model * float4(position, 1.f)));
    setFragment(float4(constant(0.f), 0.f, 0.f, 1.f));
}

SurfaceShader::SurfaceShader()
{
    compile();
}

void SurfaceShader::define()
{
    auto input = [this]<typename Value>(Value MeshVertex::* member)
    { return vertexInput<FormVertex, Value>(member); };

    auto position = input(&MeshVertex::position);
    auto normal = input(&MeshVertex::normal);
    auto markDirection = input(&MeshVertex::markDirection);
    auto surface = input(&MeshVertex::surface);
    auto tone = input(&MeshVertex::tone);
    auto medium = varying(input(&MeshVertex::mediumId));
    auto object = varying(input(&MeshVertex::objectId));

    // The same all over a face.
    auto flat = Interpolation {.type = InterpolationType::Flat};
    auto extent = varying(vertexInput(&FormVertex::extent), flat);
    auto sideLight = varying(vertexInput(&FormVertex::sideLight), flat);
    auto breadth = varying(vertexInput(&FormVertex::breadth), flat);
    auto wander = varying(vertexInput(&FormVertex::wander), flat);
    auto averageDrift = varying(vertexInput(&FormVertex::averageDrift), flat);

    setPosition(viewProjection * (model * float4(position, 1.f)));

    // Placements are rigid, so the model matrix turns normals too.
    auto worldNormal = normalize(varying((model * float4(normal, 0.f)).xyz()));

    auto across = varying(surface);
    auto marks = surfaceMarks(varying(position), varying(markDirection), across);

    auto form = FaceForm {extent.xy(), extent.zw(), sideLight, wander, averageDrift};
    auto modelled = varying(tone) * (1.f + modelling(form, across, toInt(object)));

    setFragment(float4(packUnitVector(worldNormal),
                       modelled,
                       packMedium(toFloat(medium), breadth)));
    setFragment(1, marks.place);
    setFragment(2, float4(marks.turnX, marks.turnY));

    // 0 stays for bare paper.
    setFragment(3, toFloat(object) + 1.f);
}

SurfaceMarks surfaceMarks(const Float3& place,
                          const Float3& markDirection,
                          const Float2& surface)
{
    auto turnX = dfdx(surface);
    auto turnY = dfdy(surface);

    // Which surface axis the marks run along. Each is a gradient on the picture;
    // measured with the surface's own metric, their angles are those on the form.
    auto stepX = dfdx(place);
    auto stepY = dfdy(place);
    auto metricX = dot(stepY, stepY);
    auto metricY = dot(stepX, stepX);
    auto metricXY = dot(stepX, stepY) * -1.f;

    auto inner = [&](const Float2& a, const Float2& b)
    {
        return a.x() * b.x() * metricX + a.y() * b.y() * metricY
               + (a.x() * b.y() + a.y() * b.x()) * metricXY;
    };

    auto alongMarks = float2(dot(stepX, markDirection), dot(stepY, markDirection));
    auto axisX = float2(turnX.x(), turnY.x());
    auto axisY = float2(turnX.y(), turnY.y());
    auto runX = inner(alongMarks, axisX);
    auto runY = inner(alongMarks, axisY);

    // Clearly along y, so that rounding on a grazing plane never decides.
    auto isTurned =
        runY * runY * inner(axisX, axisX) > runX * runX * inner(axisY, axisY) * 4.f;

    return {select(isTurned, surface.yx(), surface),
            select(isTurned, turnX.yx(), turnX),
            select(isTurned, turnY.yx(), turnY)};
}
} // namespace MissingFigure
