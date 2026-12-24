#include "InkShaders.h"

#include "MarkPatterns.h"

#include <algorithm>
#include <array>

namespace MissingFigure
{
using namespace eacp::GPU;

namespace
{
constexpr auto edgeTaps = 8;

// Around a texel; opposite taps are half the ring apart.
constexpr auto edgeRing = std::to_array<std::array<float, 2>>({{1.f, 0.f},
                                                               {0.75f, 0.75f},
                                                               {0.f, 1.f},
                                                               {-0.75f, 0.75f},
                                                               {-1.f, 0.f},
                                                               {-0.75f, -0.75f},
                                                               {0.f, -1.f},
                                                               {0.75f, -0.75f}});

// Warm black to warm white, as the tone says.
Float3 printed(const Float& tone)
{
    return mix(float3(tone * 0.f + 0.052f, 0.048f, 0.045f),
               float3(tone * 0.f + 1.f, 0.985f, 0.945f),
               tone);
}
} // namespace

InkShader::InkShader()
{
    compile();
}

Float InkShader::edgeInk(const Float2& place,
                         const Float4& ownSurface,
                         const Float& ownDepth,
                         const Float& ownValue)
{
    auto ownObject = fetch(object, place).x();
    auto ownNormal = unpackUnitVector(ownSurface.xy());
    auto isPaper = ownDepth >= 1.f;
    auto reach = max(texelsPerUnit * 0.8f, 1.f);

    // One over the distance runs straight across a plane on the picture, so
    // only a bend in it is an edge, however steeply the plane is seen.
    auto nearness = [&](const Float& at)
    { return 1.f / distanceOfDepth(at, planes); };

    auto ownNearness = nearness(ownDepth);
    auto tapPlaces = Vector<Float2> {};
    auto tapNearness = Vector<Float> {};

    for (const auto& [x, y]: edgeRing)
    {
        auto offset = float2(floor(reach * x + 0.5f), floor(reach * y + 0.5f));
        auto at = clamp(place + offset, float2(constant(0.f), 0.f), lastTexel);
        tapPlaces.add(at);
        tapNearness.add(nearness(load(depth, toInt(at), 0)));
    }

    auto outline = var(0.f);
    auto fold = var(0.f);
    auto darkest = var(ownValue);

    for (auto tap = 0; tap < edgeTaps; ++tap)
    {
        const auto& at = tapPlaces[tap];
        auto tapSurface = fetch(surface, at);
        auto tapObject = fetch(object, at).x();
        auto tapValue = fetch(value, at).x();

        auto step = abs(tapNearness[tap] - ownNearness);
        auto otherStep =
            abs(tapNearness[(tap + edgeTaps / 2) % edgeTaps] - ownNearness);
        auto bend =
            abs(tapNearness[tap] + tapNearness[(tap + edgeTaps / 2) % edgeTaps]
                - ownNearness * 2.f)
            / max(ownNearness, tapNearness[tap]);
        auto isFar = select(step >= otherStep, smoothstep(0.012f, 0.03f, bend), 0.f);
        auto isOther = select(tapObject != ownObject, 1.f, 0.f);
        auto isEdge = max(isFar, isOther);

        auto turn = 1.f - dot(ownNormal, unpackUnitVector(tapSurface.xy()));
        auto isFold =
            select(isPaper || tapObject < 0.5f, 0.f, smoothstep(0.12f, 0.5f, turn));

        outline += isEdge;
        fold += isFold;
        darkest = min(darkest.get(), mix(1.f, tapValue, max(isEdge, isFold)));
    }

    // Straight through a texel's middle, an edge has half the ring beyond it.
    auto dark = smoothstep(0.82f, 0.3f, darkest.get());
    auto starts = mix(0.5f, 0.02f, dark);
    auto isFull = mix(1.1f, 0.42f, dark);
    auto covered = [&](const Float& taps)
    { return smoothstep(starts, isFull, taps * (2.f / (float) edgeTaps)); };

    return max(covered(outline.get()) * mix(0.2f, 0.95f, dark),
               covered(fold.get()) * mix(0.1f, 0.6f, dark));
}

Float InkShader::glassLine(const Float2& place, const Float& ownWalls)
{
    auto reach = max(texelsPerUnit * 1.5f, 1.f);
    auto ended = var(0.f);

    for (const auto& [x, y]: edgeRing)
    {
        auto offset = float2(floor(reach * x + 0.5f), floor(reach * y + 0.5f));
        auto at = clamp(place + offset, float2(constant(0.f), 0.f), lastTexel);
        auto walls = fetch(glass, at).w();

        // Where the glass itself ends counts for more than a wall within it.
        ended +=
            select(walls < 0.5f, 1.f, select(walls < ownWalls - 0.5f, 0.6f, 0.f));
    }

    return smoothstep(0.05f, 0.42f, ended.get() * (1.f / (float) edgeTaps))
           * mix(0.6f, 0.92f, smoothstep(2.f, 3.5f, ended.get()));
}

Float InkShader::throughGlass(const Float2& place,
                              const Float4& ownGlass,
                              const Float& tone,
                              const Float& ownValue)
{
    auto seen = mix(1.f, ownGlass.x(), showsTone);
    auto inked = mix(1.f, ownGlass.y(), showsTone);
    auto through = 1.f - (1.f - tone * seen) * inked;

    // A dark line would be lost on black, where the edge is left pale instead.
    auto line = glassLine(place, ownGlass.w()) * showsEdges;
    return mix(through, mix(0.45f, 0.06f, smoothstep(0.1f, 0.35f, ownValue)), line);
}

void InkShader::define()
{
    coverTarget();

    auto place = floor(texel());
    auto ownSurface = fetch(surface, place);
    auto ownDepth = load(depth, toInt(place), 0);
    auto ownValue = fetch(value, place).x();
    auto tone = var(ownValue);
    auto medium = mediumOf(ownSurface.w());
    auto breadth = breadthOf(ownSurface.w());

    auto drawMarks = [&]
    {
        auto turn = fetch(markTurn, place) * texelsPerUnit;
        auto marks = MarkPlace {fetch(markPlace, place).xy(), turn.xy(), turn.zw()};

        ifThen(
            medium > mediumsFrom(Medium::Woodcut),
            [&] { tone = woodcutMarks(marks, ownValue); },
            [&] { tone = lithographMarks(marks, medium, breadth, ownValue); });
    };

    ifThen(ownDepth < 1.f && showsMarks > 0.5f, drawMarks);

    auto shownTone = mix(1.f, tone.get(), showsTone);
    auto shownEdge = var(0.f);
    ifThen(showsEdges > 0.5f,
           [&] { shownEdge = edgeInk(place, ownSurface, ownDepth, ownValue); });

    auto shown = var(shownTone * (1.f - shownEdge.get()));

    auto drawGlass = [&]
    {
        auto ownGlass = fetch(glass, place);
        ifThen(ownGlass.w() > 0.5f,
               [&]
               { shown = throughGlass(place, ownGlass, shown.get(), ownValue); });
    };

    ifThen(showsGlass > 0.5f, drawGlass);

    setFragment(float4(printed(shown.get()), 1.f));
}

InspectShader::InspectShader()
{
    compile();
}

void InspectShader::define()
{
    coverTarget();

    auto place = floor(texel());
    auto own = fetch(surface, place);
    auto ownDepth = load(depth, toInt(place), 0);
    auto distance = distanceOfDepth(ownDepth, planes);

    auto normal = unpackUnitVector(own.xy()) * 0.5f + 0.5f;
    auto id = fetch(object, place).x() - 1.f;
    auto ids = float3(
        (id - floor(id / 256.f) * 256.f) / 255.f, mediumOf(own.w()) / 255.f, 0.f);
    auto metres = float3(floor(distance) / 255.f, fract(distance), 0.f);

    auto seen = select(shown == 0, normal, select(shown == 1, ids, metres));
    auto nothing = float3(ownDepth * 0.f, 0.f, 1.f);
    setFragment(float4(select(ownDepth < 1.f, seen, nothing), 1.f));
}

ResolveShader::ResolveShader()
{
    picture.sampling = {TextureFilter::Linear, TextureAddressMode::Clamp};
    compile();
}

void ResolveShader::define()
{
    auto clip = coverTarget();
    auto uv = float2(clip.x() * 0.5f + 0.5f, 0.5f - clip.y() * 0.5f);
    auto x = quarterPixel.x();
    auto y = quarterPixel.y();

    auto sum = sample(picture, uv + float2(x, y))
               + sample(picture, uv - float2(x, y))
               + sample(picture, uv + float2(x, y * -1.f))
               + sample(picture, uv - float2(x, y * -1.f));
    setFragment(float4(sum.xyz() * 0.25f, 1.f));
}
} // namespace MissingFigure
