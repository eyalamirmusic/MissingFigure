#pragma once

#include <algorithm>
#include <atomic>
#include <cmath>

namespace MissingFigure::Audio
{

// A 0 to 1 value set from any thread and glided towards on the audio thread.
class SmoothedControl
{
public:
    SmoothedControl(float initialValue,
                    float glideSeconds,
                    float sampleRate) noexcept
        : requested(initialValue)
        , target(initialValue)
        , current(initialValue)
        , coefficient(1.0f - std::exp(-1.0f / (glideSeconds * sampleRate)))
    {
    }

    void set(float value) noexcept
    {
        auto safeValue = std::isfinite(value) ? std::clamp(value, 0.0f, 1.0f) : 0.0f;
        requested.store(safeValue, std::memory_order_relaxed);
    }

    void beginBlock() noexcept
    {
        target = requested.load(std::memory_order_relaxed);
    }

    float next() noexcept
    {
        auto remaining = target - current;

        if (std::abs(remaining) < 1.0e-4f)
            current = target;
        else
            current += remaining * coefficient;

        return current;
    }

    bool isSilent() const noexcept { return current == 0.0f && target == 0.0f; }

private:
    std::atomic<float> requested;
    float target;
    float current;
    float coefficient;
};

} // namespace MissingFigure::Audio
