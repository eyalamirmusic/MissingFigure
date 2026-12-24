#include "AudioOutput.h"

#include <eacp/Core/Utils/Logging.h>

#include <algorithm>
#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto volumeGlideSeconds = 0.02f;
constexpr auto reopenAttempts = 5;
constexpr auto secondsBetweenReopens = 1.f;
} // namespace

AudioOutput::Playback::Playback(int sampleRateToUse, float volumeToUse)
    : sampleRate(sampleRateToUse)
    , engine((double) sampleRateToUse)
    , volume(volumeToUse, volumeGlideSeconds, (float) sampleRateToUse)
{
}

AudioOutput::AudioOutput(const AudioSettings& settingsToUse)
    : settings(settingsToUse)
{
    // A device that comes back may run at another rate, which needs a new engine.
    devices.setAutoRecover(false);
    open();
}

AudioOutput::~AudioOutput()
{
    close();
}

bool AudioOutput::open()
{
    close();

    auto config = devices.getDefaultOutputConfig();
    auto error = MakeASound::Error::NO_DEVICES_FOUND;

    if (config.output.has_value() && config.sampleRate > 0)
    {
        playback = makeOwned<Playback>(config.sampleRate, audibleVolume());
        setAmbience(ambience);

        error = devices.start(
            config, [this](MakeASound::AudioCallbackInfo& info) { render(info); });
    }

    if (error == MakeASound::Error::NoError)
        return true;

    LOG_ONCE("Playing without sound: ", MakeASound::getErrorMessage(error));
    close();
    return false;
}

void AudioOutput::close()
{
    devices.stop();
    playback.reset();
    hasWrongSampleRate = false;
}

bool AudioOutput::wasStreamLost()
{
    using MakeASound::DeviceNotification;

    auto wasLost = hasWrongSampleRate.exchange(false);

    for (auto notification: devices.drainNotifications())
        wasLost =
            wasLost || notification == DeviceNotification::Stopped
            || notification == DeviceNotification::InterruptionEndedShouldResume;

    return wasLost;
}

void AudioOutput::update(float secondsSinceLastFrame)
{
    if (wasStreamLost())
    {
        reopenAttemptsLeft = reopenAttempts;
        secondsUntilReopen = 0.f;
    }

    if (reopenAttemptsLeft == 0)
        return;

    secondsUntilReopen -= secondsSinceLastFrame;

    if (secondsUntilReopen > 0.f)
        return;

    secondsUntilReopen = secondsBetweenReopens;
    reopenAttemptsLeft = open() ? 0 : reopenAttemptsLeft - 1;
}

void AudioOutput::play(const Audio::SoundEvent& event)
{
    if (playback != nullptr)
        playback->engine.trigger(event);
}

void AudioOutput::setAmbience(const Ambience& ambienceToUse)
{
    ambience = ambienceToUse;

    if (playback == nullptr)
        return;

    playback->engine.setWater(ambience.water);
    playback->engine.setRoom(ambience.room);
}

void AudioOutput::setSettings(const AudioSettings& settingsToUse)
{
    settings = settingsToUse;

    if (playback != nullptr)
        playback->volume.set(audibleVolume());
}

float AudioOutput::audibleVolume() const
{
    return settings.isMuted ? 0.f : std::clamp(settings.volume, 0.f, 1.f);
}

AudioOutput::Activity AudioOutput::takeActivity()
{
    return {.callbackCount = callbackCount.exchange(0),
            .peak = peak.exchange(0.f),
            .sampleRate = playback != nullptr ? playback->sampleRate : 0};
}

// The audio thread: no locks and no allocation. The channels arrive cleared.
void AudioOutput::render(MakeASound::AudioCallbackInfo& info) noexcept
{
    if (info.sampleRate != playback->sampleRate)
    {
        hasWrongSampleRate = true;
        return;
    }

    playback->engine.render(info.outputChannels, info.numOutputs, info.numSamples);
    playback->volume.beginBlock();

    auto loudest = peak.load(std::memory_order_relaxed);

    for (auto frame = 0; frame < info.numSamples; ++frame)
    {
        auto gain = playback->volume.next();

        for (auto channel = 0; channel < info.numOutputs; ++channel)
        {
            auto& sample = info.outputChannels[channel][frame];
            sample *= gain;
            loudest = std::max(loudest, std::abs(sample));
        }
    }

    peak.store(loudest, std::memory_order_relaxed);
    callbackCount.fetch_add(1, std::memory_order_relaxed);
}
} // namespace MissingFigure
