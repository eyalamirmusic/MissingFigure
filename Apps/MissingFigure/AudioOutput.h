#pragma once

#include <Audio/SmoothedControl.h>
#include <Audio/SoundEngine.h>
#include <Core/Maths.h>
#include <World/WorldSound.h>

#include <MakeASound/MakeASound.h>

#include <atomic>

namespace MissingFigure
{
struct AudioSettings
{
    // 0 to 1.
    float volume = 0.8f;
    bool isMuted = false;
};

// Plays the game through the default output, and stays silent when there is none.
// Every call belongs to the main thread.
class AudioOutput
{
public:
    explicit AudioOutput(const AudioSettings& settingsToUse);
    ~AudioOutput();

    AudioOutput(const AudioOutput&) = delete;
    AudioOutput& operator=(const AudioOutput&) = delete;

    // Once per drawn frame: opens the device again after it was lost.
    void update(float secondsSinceLastFrame);

    void play(const Audio::SoundEvent& event);
    void setAmbience(const Ambience& ambienceToUse);
    void setSettings(const AudioSettings& settingsToUse);
    const AudioSettings& getSettings() const { return settings; }

    struct Activity
    {
        int callbackCount = 0;
        float peak = 0.f;
        int sampleRate = 0;
    };

    // What was rendered since the last call, after the volume.
    Activity takeActivity();

private:
    // Everything made for one sample rate.
    struct Playback
    {
        Playback(int sampleRateToUse, float volumeToUse);

        int sampleRate;
        Audio::SoundEngine engine;
        Audio::SmoothedControl volume;
    };

    bool open();
    void close();
    bool wasStreamLost();
    void render(MakeASound::AudioCallbackInfo& info) noexcept;
    float audibleVolume() const;

    AudioSettings settings;
    Ambience ambience;

    // Replaced only while no callback can run.
    OwningPointer<Playback> playback;

    std::atomic<bool> hasWrongSampleRate {false};
    std::atomic<int> callbackCount {0};
    std::atomic<float> peak {0.f};

    int reopenAttemptsLeft = 0;
    float secondsUntilReopen = 0.f;

    MakeASound::DeviceManager devices;
};
} // namespace MissingFigure
