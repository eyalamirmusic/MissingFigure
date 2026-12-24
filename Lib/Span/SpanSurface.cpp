#include "SpanSurface.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
// Across which the sheet's cut goes from square at the ends to mitred at the creases.
constexpr auto squareEnd = 0.04f;
constexpr auto mitreStart = 0.1f;

float mix(float from, float to, float amount)
{
    return from + (to - from) * amount;
}

float eased(float value, float start, float end)
{
    auto amount = std::clamp((value - start) / (end - start), 0.f, 1.f);
    return amount * amount * (3.f - 2.f * amount);
}

Vec2 alongAngle(float angle)
{
    return {std::cos(angle), std::sin(angle)};
}

// To the left of the direction, which is out of the back face.
Vec2 outOfBack(float angle)
{
    return {-std::sin(angle), std::cos(angle)};
}
} // namespace

SpanSurface::SpanSurface(const SpanPlan& planToUse, const SpanPattern& patternToUse)
    : plan(planToUse)
    , pattern(patternToUse)
{
    leaningAngle = radians(85.f);

    for (auto degrees = 80; degrees >= 40; --degrees)
    {
        auto candidate = radians((float) degrees);

        if (overreach(candidate) > 1.e-3f)
            break;

        leaningAngle = candidate;
    }
}

SpanPose SpanSurface::poseAt(float progress) const
{
    return poseAt(progress, leaningAngle);
}

SpanPose SpanSurface::poseAt(float progress, float leaning) const
{
    if (progress >= 1.f)
        return {0.f, plan.rise > 0.f ? halfPi : -halfPi, 1.f, 1.f, 1.f};

    auto lean = mix(halfPi, leaning, eased(progress, 0.12f, 0.55f));
    auto risersFold = eased(progress, 0.4f, 0.7f);
    auto treadsFold = eased(progress, 0.46f, 0.88f);

    // Risers are upright first, so that treads only ever draw the far edge in.
    return {.treadAngle = mix(lean, 0.f, treadsFold),
            .riserAngle = mix(lean, plan.rise > 0.f ? halfPi : -halfPi, risersFold),
            .creaseInk = eased(progress, 0.f, 0.14f),
            .relief = eased(progress, 0.42f, 0.86f),
            .straightening = eased(progress, 0.86f, 1.f)};
}

float SpanSurface::overreach() const
{
    return overreach(leaningAngle);
}

float SpanSurface::overreach(float leaning) const
{
    constexpr auto samples = 200;
    auto furthest = 0.f;

    for (auto sample = 0; sample <= samples; ++sample)
    {
        auto pose = poseAt((float) sample / (float) samples, leaning);
        auto end = profileAt(plan.sheetLength(), 0.f, pose);
        auto middle = (end.above + end.below) * 0.5f;
        furthest = std::max(furthest, middle.x + SpanPlan::rollRadius - plan.reach);
    }

    return furthest;
}

bool SpanSurface::isRiser(float v) const
{
    auto tread = (int) std::floor((v - SpanPlan::endMargin) / plan.period());
    return tread >= 0 && tread < plan.treadCount - 1 && v > plan.treadEnd(tread);
}

float SpanSurface::angleAt(float v, const SpanPose& pose) const
{
    return isRiser(v) ? pose.riserAngle : pose.treadAngle;
}

float SpanSurface::softAngleAt(float v, const SpanPose& pose) const
{
    auto nearest =
        std::clamp((int) std::floor((v - SpanPlan::endMargin) / plan.period()),
                   0,
                   plan.treadCount - 1);

    for (auto tread: {nearest, nearest + 1})
    {
        if (tread > 0 && tread < plan.treadCount)
        {
            auto past = (v - plan.treadStart(tread)) / creaseSoftness;

            if (std::abs(past) < 1.f)
                return mix(pose.riserAngle, pose.treadAngle, eased(past, -1.f, 1.f));
        }

        if (tread < plan.treadCount - 1)
        {
            auto past = (v - plan.treadEnd(tread)) / creaseSoftness;

            if (std::abs(past) < 1.f)
                return mix(pose.treadAngle, pose.riserAngle, eased(past, -1.f, 1.f));
        }
    }

    return angleAt(v, pose);
}

float SpanSurface::depthAt(float v) const
{
    auto end = plan.sheetLength();
    return mix(
        SpanPlan::thickness, 2.f * SpanPlan::rollRadius, eased(v, end - 0.26f, end));
}

SpanSurface::Profile
    SpanSurface::profileAt(float v, float relief, const SpanPose& pose) const
{
    auto pastMargin = v - SpanPlan::endMargin;
    auto tread = std::clamp(
        (int) std::floor(pastMargin / plan.period()), 0, plan.treadCount - 1);
    auto within = pastMargin - (float) tread * plan.period();

    auto onRisers = (float) tread * plan.riserLength();

    if (tread < plan.treadCount - 1)
        onRisers += std::max(0.f, within - plan.run);

    auto above = alongAngle(pose.treadAngle) * (v - onRisers)
                 + alongAngle(pose.riserAngle) * onRisers;

    // One direction for the whole pleated sheet, half way between treads and risers,
    // keeps every crease mitred and stops the underside from ever meeting itself.
    auto half = (pose.riserAngle - pose.treadAngle) * 0.5f;
    auto toEnd = plan.sheetLength() - v;
    auto firstMitre = plan.treadStart(0) + mitreStart;
    auto lastMitre =
        plan.sheetLength() - plan.treadStart(plan.treadCount - 1) - mitreStart;
    auto mitre =
        eased(v, squareEnd, firstMitre) * eased(toEnd, squareEnd, lastMitre);
    auto fromTread = half * mitre;
    auto towardFront = -outOfBack(pose.treadAngle + fromTread);
    auto depth = depthAt(v) / std::cos(fromTread) + relief * pose.relief;

    return {above, towardFront, above + towardFront * depth};
}

Vec3 SpanSurface::toPanel(float u, const Vec2& profile) const
{
    return {u - plan.width * 0.5f, profile.y, -profile.x};
}

Vec3 SpanSurface::pointAbove(const Vec2& sheet, const SpanPose& pose) const
{
    return toPanel(sheet.x, profileAt(sheet.y, 0.f, pose).above);
}

Vec3 SpanSurface::pointBelow(const Vec2& sheet,
                             float relief,
                             const SpanPose& pose) const
{
    return toPanel(sheet.x, profileAt(sheet.y, relief, pose).below);
}

Vec3 SpanSurface::pointOnRoll(float u, float turn, const SpanPose& pose) const
{
    auto end = profileAt(plan.sheetLength(), 0.f, pose);
    auto middle = (end.above + end.below) * 0.5f;
    auto out = outOfBack(pose.treadAngle) * std::cos(turn * pi)
               + alongAngle(pose.treadAngle) * std::sin(turn * pi);
    return toPanel(u, middle + out * SpanPlan::rollRadius);
}

Frame SpanSurface::frameAt(SheetFace face, float u, float v, float progress) const
{
    auto pose = poseAt(progress);
    auto direction = [](const Vec2& profile)
    { return Vec3 {0.f, profile.y, -profile.x}; };

    auto local = Frame {};

    if (face == SheetFace::Roll)
    {
        auto angle = pose.treadAngle - v / SpanPlan::rollRadius;
        local = {pointOnRoll(u, v / rollLength(), pose),
                 direction(outOfBack(angle)),
                 direction(alongAngle(angle))};
    }
    else if (face == SheetFace::Back)
    {
        auto angle = softAngleAt(v, pose);
        local = {pointAbove({u, v}, pose),
                 direction(outOfBack(angle)),
                 direction(alongAngle(angle))};
    }
    else
    {
        auto angle = softAngleAt(v, pose);
        auto relief = pose.relief > 0.f ? pattern.reliefAt({u, v}) : 0.f;
        local = {pointBelow({u, v}, relief, pose),
                 -direction(outOfBack(angle)),
                 -direction(alongAngle(angle))};
    }

    return plan.frame * local;
}

float SpanSurface::rollLength() const
{
    return pi * SpanPlan::rollRadius;
}

float SpanSurface::pathLength() const
{
    return 2.f * plan.sheetLength() + rollLength();
}

float SpanSurface::toPath(SheetFace face, float v) const
{
    if (face == SheetFace::Back)
        return v;

    if (face == SheetFace::Roll)
        return plan.sheetLength() + v;

    return pathLength() - v;
}

Frame SpanSurface::frameAlong(float u, float path, float progress) const
{
    auto sheet = plan.sheetLength();

    if (path <= sheet)
        return frameAt(SheetFace::Back, u, path, progress);

    if (path <= sheet + rollLength())
        return frameAt(SheetFace::Roll, u, path - sheet, progress);

    return frameAt(SheetFace::Front, u, pathLength() - path, progress);
}
} // namespace MissingFigure
