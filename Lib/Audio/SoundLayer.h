#pragma once

#include "BandpassFilter.h"
#include "RandomSource.h"

namespace MissingFigure::Audio
{

enum class Excitation
{
    // A single decaying mode of a struck object.
    Tone,

    // Filtered white noise: air, cloth, scuffs.
    Noise,

    // Sparse random impulses: paper fibres, grit.
    Crackle,

    // Slightly irregular periodic impulses: friction catching and releasing.
    StickSlip
};

enum class Contour
{
    // A quick attack, then a decay reaching silence after the duration.
    Strike,

    // Rises and falls smoothly over the duration.
    Swell
};

struct LayerDescription
{
    Excitation excitation = Excitation::Noise;
    Contour contour = Contour::Strike;
    float startSeconds = 0.0f;
    float attackSeconds = 0.0004f;
    float durationSeconds = 0.05f;
    float gain = 1.0f;
    float startFrequency = 1000.0f;
    float endFrequency = 1000.0f;
    float resonance = 0.8f;

    // Impulses per second, for Crackle and StickSlip.
    float impulseRate = 0.0f;
};

class SoundLayer
{
public:
    void start(const LayerDescription& description,
               float sampleRate,
               RandomSource random) noexcept;

    // Adds this layer to the buffer.
    void render(float* output, int frameCount) noexcept;

    bool isFinished() const noexcept { return age >= endSample; }
    int getRemainingFrames() const noexcept { return endSample - age; }

    // The gain still to be heard; a layer that is yet to sound counts in full.
    float getRemainingGain() const noexcept;

private:
    float nextSource() noexcept;
    float nextContour() noexcept;
    float nextStickSlip() noexcept;
    void retune() noexcept;

    LayerDescription layer;
    float rate = 48000.0f;
    RandomSource noise;
    BandpassFilter filter;

    int age = 0;
    int startSample = 0;
    int attackSamples = 1;
    int bodySamples = 1;
    int endSample = 0;

    float decay = 0.0f;
    float level = 0.0f;

    float toneCosine = 1.0f;
    float toneSine = 0.0f;
    float stepCosine = 1.0f;
    float stepSine = 0.0f;

    float sourceScale = 1.0f;
    float impulseProbability = 0.0f;
    float slipPhase = 0.0f;
    float slipStep = 0.0f;
    bool sweeps = false;
};

} // namespace MissingFigure::Audio
