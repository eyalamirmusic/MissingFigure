#pragma once

#include "SoundRecipes.h"

#include <array>

namespace MissingFigure::Audio
{

inline constexpr int maxMixFrames = 64;

struct MixFrame
{
    float left = 0.0f;
    float right = 0.0f;
    float room = 0.0f;
};

struct MixBuffer
{
    void clear() noexcept
    {
        left.fill(0.0f);
        right.fill(0.0f);
        room.fill(0.0f);
    }

    std::array<float, maxMixFrames> left {};
    std::array<float, maxMixFrames> right {};
    std::array<float, maxMixFrames> room {};
};

class Voice
{
public:
    void start(const SoundEvent& event,
               float sampleRate,
               RandomSource& random) noexcept;

    // Adds up to maxMixFrames frames to the mix.
    void render(MixBuffer& mix, int frameCount) noexcept;

    bool isActive() const noexcept { return remainingFrames > 0; }

    // An estimate of how loud the rest of this voice will be.
    float getLoudness() const noexcept;

    MixFrame getLastFrame() const noexcept { return lastFrame; }

private:
    std::array<SoundLayer, SoundRecipe::maxLayers> layers;
    int layerCount = 0;
    int remainingFrames = 0;

    float trim = 1.0f;
    float nominalLevel = 0.0f;
    float totalLayerGain = 1.0f;
    float leftGain = 0.0f;
    float rightGain = 0.0f;
    float roomGain = 0.0f;

    // Distance dulls a sound a little as well as lowering it.
    float airCoefficient = 1.0f;
    float airState = 0.0f;

    MixFrame lastFrame;
};

} // namespace MissingFigure::Audio
