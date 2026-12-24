#include "LizardEmergence.h"

#include <algorithm>

namespace MissingFigure
{
namespace
{
// How much of the body, snout to tail, is between flat and solid at once.
constexpr auto waveLength = 0.7f;

float waveAt(float progress, float along)
{
    return std::clamp(
        (progress * (1.f + waveLength) - along) / waveLength, 0.f, 1.f);
}

template <typename Amount>
LizardEmergence fromAmountAlong(Amount amount)
{
    auto result = LizardEmergence {};
    auto last = (float) (LizardEmergence::stationCount - 1);

    for (auto index = 0; index < LizardEmergence::stationCount; ++index)
        result.stations[index] = amount((float) index / last);

    for (auto limb: {LizardLimb::LeftFore, LizardLimb::RightFore})
        result.setLimb(limb, amount(lizardShoulderStation));

    for (auto limb: {LizardLimb::LeftHind, LizardLimb::RightHind})
        result.setLimb(limb, amount(lizardHipStation));

    return result;
}
} // namespace

LizardEmergence LizardEmergence::uniform(float amount)
{
    return fromAmountAlong([=](float) { return amount; });
}

LizardEmergence LizardEmergence::risingHeadFirst(float progress)
{
    return fromAmountAlong([=](float along) { return waveAt(progress, along); });
}

LizardEmergence LizardEmergence::sinkingHeadFirst(float progress)
{
    return fromAmountAlong([=](float along)
                           { return 1.f - waveAt(progress, along); });
}

float LizardEmergence::at(float along) const
{
    auto position = std::clamp(along, 0.f, 1.f) * (float) (stationCount - 1);
    auto index = std::min((int) position, stationCount - 2);
    auto amount = position - (float) index;
    return stations[index] + (stations[index + 1] - stations[index]) * amount;
}
} // namespace MissingFigure
