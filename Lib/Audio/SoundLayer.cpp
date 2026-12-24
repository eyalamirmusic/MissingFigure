#include "SoundLayer.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace MissingFigure::Audio
{

namespace
{
constexpr auto strikeFloor = 0.001f;
constexpr auto samplesPerRetune = 16;
constexpr auto calibrationRate = 48000.0f;

int layerSecondsToSamples(float seconds, float sampleRate) noexcept
{
    return static_cast<int>(std::lround(std::max(seconds, 0.0f) * sampleRate));
}
} // namespace

void SoundLayer::start(const LayerDescription& description,
                       float sampleRate,
                       RandomSource random) noexcept
{
    layer = description;
    rate = sampleRate;
    noise = random;

    age = 0;
    startSample = layerSecondsToSamples(layer.startSeconds, rate);
    attackSamples = std::max(1, layerSecondsToSamples(layer.attackSeconds, rate));
    bodySamples = std::max(1, layerSecondsToSamples(layer.durationSeconds, rate));

    if (layer.contour == Contour::Swell)
        attackSamples = 0;

    endSample = startSample + attackSamples + bodySamples;
    decay = std::exp(std::log(strikeFloor) / static_cast<float>(bodySamples));
    level = 0.0f;

    auto frequency = std::min(layer.startFrequency, rate * 0.45f);
    auto angle = 2.0f * std::numbers::pi_v<float> * frequency / rate;
    toneCosine = 1.0f;
    toneSine = 0.0f;
    stepCosine = std::cos(angle);
    stepSine = std::sin(angle);

    // Keeps the level through the filter the same at every sample rate.
    auto isWhite = layer.excitation == Excitation::Noise;
    auto rateRatio = rate / calibrationRate;
    sourceScale = isWhite ? std::sqrt(rateRatio) : rateRatio;

    impulseProbability = layer.impulseRate / rate;
    slipPhase = 1.0f;
    slipStep = impulseProbability;

    sweeps = layer.startFrequency != layer.endFrequency;
    filter.reset();
    filter.tune(layer.startFrequency, layer.resonance, rate);
}

void SoundLayer::render(float* output, int frameCount) noexcept
{
    auto silentFrames = std::clamp(startSample - age, 0, frameCount);
    auto audibleFrames = std::min(frameCount, endSample - age);
    age += silentFrames;

    for (auto frame = silentFrames; frame < audibleFrames; ++frame)
    {
        if (sweeps && (age - startSample) % samplesPerRetune == 0)
            retune();

        output[frame] += nextSource() * nextContour() * layer.gain;
        ++age;
    }
}

float SoundLayer::getRemainingGain() const noexcept
{
    if (isFinished())
        return 0.0f;

    auto position = age - startSample;

    if (layer.contour == Contour::Strike)
        return position < attackSamples ? layer.gain : layer.gain * level;

    return position * 2 < bodySamples ? layer.gain : layer.gain * level;
}

void SoundLayer::retune() noexcept
{
    auto progress =
        static_cast<float>(age - startSample) / static_cast<float>(bodySamples);
    auto frequency = std::lerp(
        layer.startFrequency, layer.endFrequency, std::min(progress, 1.0f));
    filter.tune(frequency, layer.resonance, rate);
}

float SoundLayer::nextSource() noexcept
{
    switch (layer.excitation)
    {
        case Excitation::Tone:
        {
            auto cosine = toneCosine * stepCosine - toneSine * stepSine;
            toneSine = toneSine * stepCosine + toneCosine * stepSine;
            toneCosine = cosine;
            return toneSine;
        }

        case Excitation::Noise:
            return filter.process(noise.nextBipolar() * sourceScale);

        case Excitation::Crackle:
        {
            auto isImpulse = noise.nextUnit() < impulseProbability;
            auto impulse = isImpulse ? noise.nextBipolar() * sourceScale : 0.0f;
            return filter.process(impulse);
        }

        case Excitation::StickSlip:
            return filter.process(nextStickSlip());
    }

    return 0.0f;
}

float SoundLayer::nextStickSlip() noexcept
{
    slipPhase += slipStep;

    if (slipPhase < 1.0f)
        return 0.0f;

    slipPhase -= 1.0f;
    slipStep = impulseProbability * noise.nextBetween(0.8f, 1.25f);
    return noise.nextBetween(0.5f, 1.0f) * sourceScale;
}

float SoundLayer::nextContour() noexcept
{
    auto position = age - startSample;

    if (layer.contour == Contour::Swell)
    {
        auto progress =
            static_cast<float>(position) / static_cast<float>(bodySamples);
        auto arch = 4.0f * progress * (1.0f - progress);
        level = arch * arch;
        return level;
    }

    if (position < attackSamples)
    {
        level = 1.0f;
        return static_cast<float>(position + 1) / static_cast<float>(attackSamples);
    }

    level *= decay;
    return std::max(0.0f, (level - strikeFloor) / (1.0f - strikeFloor));
}

} // namespace MissingFigure::Audio
