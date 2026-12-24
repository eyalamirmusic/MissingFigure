#pragma once

#include "EventQueue.h"
#include "SoundEvent.h"
#include "StoneRoom.h"
#include "Voice.h"
#include "WaterBed.h"

#include <array>
#include <cstdint>

namespace MissingFigure::Audio
{

class SoundEngine
{
public:
    static constexpr int queueCapacity = 64;
    static constexpr int voiceCount = 24;

    explicit SoundEngine(double sampleRate, std::uint32_t seed = 1961);

    SoundEngine(const SoundEngine&) = delete;
    SoundEngine& operator=(const SoundEngine&) = delete;

    // Call from one thread only. The sound starts with the next rendered block.
    // Returns false when the queue is full and the event was dropped.
    bool trigger(const SoundEvent& event) noexcept;

    // 0 is off, 1 is right beside the stream. Callable from any thread.
    void setWater(float amount) noexcept;

    // 0 is dry, 1 is a hall. Callable from any thread.
    void setRoom(float size) noexcept;

    // Real-time safe. Overwrites every channel: one channel gets a mono mix, and
    // channels past the second are silent.
    void render(float* const* channels, int channelCount, int frameCount) noexcept;

private:
    void startQueuedEvents() noexcept;
    void startVoice(const SoundEvent& event) noexcept;
    void addStolenVoiceFades(int frameCount) noexcept;
    void writeMix(float* const* channels,
                  int channelCount,
                  int firstFrame,
                  int frameCount) const noexcept;

    float rate;
    RandomSource random;
    EventQueue<SoundEvent, queueCapacity> events;

    std::array<Voice, voiceCount> voices;
    Voice incoming;

    // Where stolen voices stopped, faded out so stealing never clicks.
    MixFrame stolenFade;
    float stolenFadeCoefficient;

    WaterBed water;
    StoneRoom room;
    MixBuffer mix;
};

} // namespace MissingFigure::Audio
