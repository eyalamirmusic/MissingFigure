#pragma once

#include "SoundEvent.h"
#include "SoundLayer.h"

#include <array>

namespace MissingFigure::Audio
{

struct SoundRecipe
{
    static constexpr int maxLayers = 12;

    void add(const LayerDescription& layer) noexcept
    {
        if (layerCount < maxLayers)
            layers[static_cast<std::size_t>(layerCount++)] = layer;
    }

    std::array<LayerDescription, maxLayers> layers {};
    int layerCount = 0;

    // Scales the summed layers so the sound peaks near nominalPeak.
    float trim = 1.0f;
    float nominalPeak = 0.1f;
};

SoundRecipe createSoundRecipe(SoundKind kind,
                              float variation,
                              RandomSource& random) noexcept;

} // namespace MissingFigure::Audio
