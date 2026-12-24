#include "SpanPlan.h"

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto smallestRun = 0.25f;
constexpr auto largestRun = 0.42f;
constexpr auto preferredRun = 0.30f;
constexpr auto preferredRise = 0.17f;
constexpr auto smallestWidth = 1.5f;
constexpr auto unevenAllowed = 0.01f;

struct StepChoice
{
    int riserCount = 0;
    float run = 0.f;
    float rise = 0.f;
};

std::optional<StepChoice> chooseSteps(float treadLength, float climb)
{
    auto best = std::optional<StepChoice> {};
    auto bestCost = 0.f;

    for (auto riserCount = 2; riserCount <= 40; ++riserCount)
    {
        auto choice = StepChoice {riserCount,
                                  treadLength / (float) (riserCount + 1),
                                  climb / (float) riserCount};
        auto height = std::abs(choice.rise);

        if (height < SpanPlan::smallestRise || height > SpanPlan::largestRise
            || choice.run < smallestRun || choice.run > largestRun)
            continue;

        auto cost = std::abs(height - preferredRise) / preferredRise
                    + std::abs(choice.run - preferredRun) / preferredRun;

        if (best && cost >= bestCost)
            continue;

        best = choice;
        bestCost = cost;
    }

    return best;
}
} // namespace

std::optional<SpanPlan> SpanPlan::between(const LandingEdge& nearEdge,
                                          const LandingEdge& farEdge)
{
    auto up = Vec3 {0.f, 1.f, 0.f};
    auto nearAcross = nearEdge.right - nearEdge.left;
    auto farAcross = farEdge.right - farEdge.left;
    auto across = normalize(nearAcross);
    auto forward = cross(up, across);

    if (std::abs(nearAcross.y) > unevenAllowed
        || std::abs(farAcross.y) > unevenAllowed
        || std::abs(dot(farAcross, forward)) > unevenAllowed
        || dot(farAcross, across) <= 0.f)
        return {};

    auto plan = SpanPlan {};
    auto middle = (nearEdge.left + nearEdge.right) * 0.5f;
    auto toFar = (farEdge.left + farEdge.right) * 0.5f - middle;
    auto aside = std::abs(dot(toFar, across));

    plan.frame = {middle, up, forward};
    plan.width = std::min(length(nearAcross), length(farAcross) - 2.f * aside);
    plan.reach = dot(toFar, forward);
    plan.climb = toFar.y;

    if (plan.width < smallestWidth)
        return {};

    auto steps = chooseSteps(plan.reach - 2.f * endMargin - rollRadius, plan.climb);

    if (!steps)
        return {};

    plan.treadCount = steps->riserCount + 1;
    plan.run = steps->run;
    plan.rise = steps->rise;
    return plan;
}

float SpanPlan::riserLength() const
{
    return std::abs(rise);
}

float SpanPlan::treadStart(int tread) const
{
    return endMargin + (float) tread * period();
}

float SpanPlan::sheetLength() const
{
    return treadEnd(treadCount - 1) + endMargin;
}
} // namespace MissingFigure
