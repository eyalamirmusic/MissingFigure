#include "ValueShaders.h"

#include <cmath>

namespace MissingFigure
{
using namespace eacp::GPU;

namespace
{
constexpr auto occlusionReach = 0.4f;
constexpr auto occlusionTaps = 12;
constexpr auto occlusionStrength = 0.55f;

// What a cast shadow leaves of the light that would have arrived.
constexpr auto shadowFloor = 0.34f;
} // namespace

void CameraRays::set(const CameraView& camera, float aspect)
{
    auto halfHeight = std::tan(camera.verticalFov * 0.5f);

    eye = camera.frame.position;
    ahead = camera.frame.forward + camera.frame.up * camera.middleRise();
    toRightEdge = camera.frame.right() * (halfHeight * aspect);
    toTopEdge = camera.frame.up * halfHeight;
    planes = Vec2 {camera.nearPlane, camera.farPlane};
}

Float3 CameraRays::rayThrough(const Float2& clip) const
{
    return ahead + toRightEdge * clip.x() + toTopEdge * clip.y();
}

void CameraRays::visit(ShaderVisitor& visitor)
{
    visitor("eye", eye);
    visitor("ahead", ahead);
    visitor("toRightEdge", toRightEdge);
    visitor("toTopEdge", toTopEdge);
    visitor("planes", planes);
}

OcclusionShader::OcclusionShader()
{
    depth.sampling = {TextureFilter::Nearest, TextureAddressMode::Clamp};
    compile();
}

void OcclusionShader::reflectMembers(ShaderVisitor& visitor)
{
    rays.visit(visitor);
    visitor("surface", surface);
    visitor("depth", depth);
    visitor("surfaceSize", surfaceSize);
}

void OcclusionShader::define()
{
    auto clip = coverTarget();
    auto ownTexel = floor(texel());
    auto last = surfaceSize.xy() - 1.f;
    auto place = min(floor(texel() * surfaceSize.z()), last);

    auto ownDepth = load(depth, toInt(place), 0);
    auto open = var(1.f);
    auto distance = var(1000.f);

    auto look = [&]
    {
        auto ownDistance = distanceOfDepth(ownDepth, rays.planes);
        auto normal = unpackUnitVector(fetch(surface, place).xy());
        auto point = rays.rayThrough(clip) * ownDistance;

        // Metres on the surface to clip space, at this distance.
        auto reachX = occlusionReach / (ownDistance * length(rays.toRightEdge));
        auto reachY = occlusionReach / (ownDistance * length(rays.toTopEdge));

        auto pattern = ownTexel - floor(ownTexel * 0.25f) * 4.f;

        // Each of the sixteen texels of the pattern turns the taps its own way.
        auto order = fract((pattern.x() * 4.f + pattern.y()) * 0.4375f);
        auto blocked = var(0.f);

        for (auto tap = 0; tap < occlusionTaps; ++tap)
        {
            auto spread = sqrt((order + (float) tap) / (float) occlusionTaps);
            auto angle = (order + (float) tap * 1.618034f) * twoPi;
            auto tapClip =
                clip
                + float2(cos(angle) * spread * reachX, sin(angle) * spread * reachY);
            auto tapPlace = clamp(
                floor(float2(tapClip.x() * 0.5f + 0.5f, 0.5f - tapClip.y() * 0.5f)
                      * surfaceSize.xy()),
                float2(constant(0.f), 0.f),
                last);

            // The texel's own middle, so a plane never blocks itself.
            auto middle = (tapPlace + 0.5f) / surfaceSize.xy();
            auto middleClip = float2(middle.x() * 2.f - 1.f, 1.f - middle.y() * 2.f);
            auto tapDistance =
                distanceOfDepth(load(depth, toInt(tapPlace), 0), rays.planes);
            auto between = rays.rayThrough(middleClip) * tapDistance - point;

            auto away = length(between) + 1.e-5f;
            auto rises = dot(between, normal) / away;
            auto isNear =
                smoothstep(occlusionReach * 1.5f, occlusionReach * 0.5f, away);
            blocked += smoothstep(0.08f, 0.7f, rises) * isNear;
        }

        open = 1.f - blocked.get() * (1.f / (float) occlusionTaps);
        distance = ownDistance;
    };

    ifThen(ownDepth < 1.f, look);
    setFragment(float4(open, distance, 0.f, 1.f));
}

OcclusionBlurShader::OcclusionBlurShader()
{
    compile();
}

void OcclusionBlurShader::define()
{
    coverTarget();

    auto place = floor(texel());
    auto own = fetch(occlusion, place).xy();
    auto sum = var(0.f);
    auto weights = var(0.f);

    for (auto y = -2; y < 2; ++y)
    {
        for (auto x = -2; x < 2; ++x)
        {
            auto at = clamp(place + float2(constant((float) x), (float) y),
                            float2(constant(0.f), 0.f),
                            lastTexel);
            auto tap = fetch(occlusion, at).xy();
            auto gap = abs(tap.y() - own.y()) / own.y();
            auto weight = max(1.f - gap * 25.f, 1.e-3f);
            sum += tap.x() * weight;
            weights += weight;
        }
    }

    setFragment(float4(sum.get() / weights.get(), own.y(), 0.f, 1.f));
}

ValueShader::ValueShader()
{
    occlusion.sampling = {TextureFilter::Linear, TextureAddressMode::Clamp};
    compile();
}

void ValueShader::reflectMembers(ShaderVisitor& visitor)
{
    rays.visit(visitor);
    shadow.visit(visitor);
    visitor("surface", surface);
    visitor("depth", depth);
    visitor("occlusion", occlusion);
    visitor("towardLight", towardLight);
    visitor("besideLight", besideLight);
    visitor("shadowLevel", shadowLevel);
    visitor("shadowStrength", shadowStrength);
    visitor("glassLightViewProjection", glassShadow.lightViewProjection);
    visitor("glassShadowMap", glassShadow.map);
    visitor("glassShadowParameters", glassShadow.parameters);
    visitor("glassShade", glassShade);
    visitor("paperTone", paperTone);
}

void ValueShader::define()
{
    auto clip = coverTarget();
    auto place = floor(texel());
    auto ownDepth = load(depth, toInt(place), 0);
    auto filter = Blocks::declareShadowFilter(*this);
    auto value = var(paperTone);

    auto light = [&]
    {
        auto own = fetch(surface, place);
        auto normal = unpackUnitVector(own.xy());
        auto tone = own.z();
        auto isWoodcut = own.w() > mediumsFrom(Medium::Woodcut);

        auto point =
            rays.eye
            + rays.rayThrough(clip) * distanceOfDepth(ownDepth, rays.planes);
        auto facing = dot(normal, towardLight);

        // A surface turned away is in its own shadow, so the two never disagree
        // along the line where the light leaves a round form.
        auto cast = Blocks::sampleShadow(*this, shadow, filter, point, normal);
        auto throughGlass = var(1.f);
        auto shadeGlass = [&]
        {
            auto clear =
                Blocks::sampleShadow(*this, glassShadow, filter, point, normal);
            throughGlass = 1.f - (1.f - clear) * glassShade;
        };

        ifThen(glassShade > 0.f, shadeGlass);

        auto shadowed =
            min(cast, smoothstep(-0.05f, 0.35f, facing)) * throughGlass.get();
        auto reached = mix(1.f, shadowed, shadowStrength);

        auto wrapped = facing * 0.5f + 0.5f;
        auto direct =
            wrapped * (1.5f - wrapped * 0.5f) * mix(shadowFloor, 1.f, reached);
        auto bounce = max(facing * -1.f, 0.f) * 0.07f;
        auto beside = dot(normal, besideLight) * 0.09f;

        auto uv = float2(clip.x() * 0.5f + 0.5f, 0.5f - clip.y() * 0.5f);
        auto open = sample(occlusion, uv).x();
        auto contact = 1.f - (1.f - open) * occlusionStrength * 2.f;

        auto amount =
            shadowLevel
            + (1.f - shadowLevel) * clamp(direct + bounce + beside, 0.f, 1.f);
        auto modelled = clamp(tone * amount * clamp(contact, 0.35f, 1.f), 0.f, 1.f);

        // A block is black or it is cut: its middle tones pull apart.
        value = select(isWoodcut, smoothstep(0.12f, 0.8f, modelled), modelled);
    };

    ifThen(ownDepth < 1.f, light);
    setFragment(float4(value, value, value, 1.f));
}
} // namespace MissingFigure
