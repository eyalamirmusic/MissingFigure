#include <SoundEngine.h>

#include <NanoTest/NanoTest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <thread>
#include <vector>

using namespace nano;
using namespace MissingFigure::Audio;

namespace
{
constexpr auto audioTestRate = 48000;

struct RenderedAudio
{
    std::vector<float> left;
    std::vector<float> right;
};

RenderedAudio renderAudio(SoundEngine& engine, int frameCount, int blockSize = 256)
{
    auto audio = RenderedAudio {};
    audio.left.assign(static_cast<std::size_t>(frameCount), 9.0f);
    audio.right.assign(static_cast<std::size_t>(frameCount), 9.0f);

    for (auto start = 0; start < frameCount; start += blockSize)
    {
        auto channels = std::array<float*, 2> {audio.left.data() + start,
                                               audio.right.data() + start};
        engine.render(channels.data(), 2, std::min(blockSize, frameCount - start));
    }

    return audio;
}

float findPeak(const std::vector<float>& samples, std::size_t first = 0)
{
    auto peak = 0.0f;

    for (auto index = first; index < samples.size(); ++index)
    {
        if (!std::isfinite(samples[index]))
            return std::numeric_limits<float>::infinity();

        peak = std::max(peak, std::abs(samples[index]));
    }

    return peak;
}

double findEnergy(const std::vector<float>& samples)
{
    auto energy = 0.0;

    for (auto sample: samples)
        energy += static_cast<double>(sample) * static_cast<double>(sample);

    return energy;
}

SoundEvent createEvent(int kindIndex)
{
    auto event = SoundEvent {};
    event.kind = static_cast<SoundKind>(kindIndex % soundKindCount);
    return event;
}

float expectedSeconds(SoundKind kind)
{
    switch (kind)
    {
        case SoundKind::LizardFoot:
            return 0.10f;
        case SoundKind::FootstepStone:
        case SoundKind::FootstepPaper:
        case SoundKind::DoorLatch:
            return 0.28f;
        case SoundKind::CrockeryClink:
        case SoundKind::Cutlery:
        case SoundKind::PaperPress:
        case SoundKind::WingBeat:
            return 0.38f;
        case SoundKind::StoneSettle:
        case SoundKind::InkStroke:
            return 0.42f;
        case SoundKind::PageRustle:
        case SoundKind::PanelCreak:
            return 0.60f;
    }

    return 0.0f;
}

void triggerVariedEvents(SoundEngine& engine, int eventCount)
{
    for (auto index = 0; index < eventCount; ++index)
    {
        auto event = createEvent(index);
        event.pan = static_cast<float>(index % 5) * 0.5f - 1.0f;
        event.distance = static_cast<float>(index % 7);
        event.variation = static_cast<float>(index % 3) - 1.0f;
        engine.trigger(event);
    }
}
} // namespace

auto tSilentWithoutEvents = test("Audio/silentWithoutEvents") = []
{
    auto engine = SoundEngine(audioTestRate);
    auto audio = renderAudio(engine, audioTestRate);

    check(findPeak(audio.left) == 0.0f);
    check(findPeak(audio.right) == 0.0f);
};

auto tEveryKindSounds = test("Audio/everyKindIsAudibleAndEnds") = []
{
    for (auto kind = 0; kind < soundKindCount; ++kind)
    {
        for (auto variation: {-1.0f, 0.0f, 1.0f})
        {
            auto engine = SoundEngine(audioTestRate);
            auto event = createEvent(kind);
            event.variation = variation;
            engine.trigger(event);

            auto audio = renderAudio(engine, audioTestRate);
            auto end = static_cast<std::size_t>(expectedSeconds(event.kind)
                                                * audioTestRate);

            check(findPeak(audio.left) > 0.01f);
            check(findPeak(audio.left) < 0.5f);
            check(findPeak(audio.left, end) < 1.0e-5f);
            check(findPeak(audio.right, end) < 1.0e-5f);
        }
    }
};

auto tKindsWorkAtOtherRates = test("Audio/levelsHoldAcrossSampleRates") = []
{
    for (auto kind = 0; kind < soundKindCount; ++kind)
    {
        auto energies = std::array<double, 2> {};
        auto rates = std::array<int, 2> {44100, 96000};

        for (auto index = std::size_t {0}; index < rates.size(); ++index)
        {
            for (auto seed = 0u; seed < 8u; ++seed)
            {
                auto engine = SoundEngine(rates[index], seed);
                engine.trigger(createEvent(kind));
                auto audio = renderAudio(engine, rates[index]);
                energies[index] += findEnergy(audio.left) / rates[index];
            }
        }

        check(energies[0] < energies[1] * 2.5);
        check(energies[1] < energies[0] * 2.5);
    }
};

auto tFloodStaysInRange = test("Audio/floodStaysInRange") = []
{
    auto engine = SoundEngine(audioTestRate);
    engine.setWater(1.0f);
    engine.setRoom(1.0f);
    auto loudest = 0.0f;

    for (auto block = 0; block < 300; ++block)
    {
        for (auto index = 0; index < SoundEngine::queueCapacity; ++index)
        {
            auto event = createEvent(block + index);
            event.gain = 2.0f;
            engine.trigger(event);
        }

        auto audio = renderAudio(engine, 256);
        loudest = std::max({loudest, findPeak(audio.left), findPeak(audio.right)});
    }

    check(loudest > 0.7f);
    check(loudest <= 1.0f);
};

auto tSameSeedRepeats = test("Audio/sameSeedRepeatsExactly") = []
{
    auto first = SoundEngine(audioTestRate, 7);
    auto second = SoundEngine(audioTestRate, 7);
    auto other = SoundEngine(audioTestRate, 8);

    for (auto* engine: {&first, &second, &other})
    {
        engine->setWater(0.5f);
        triggerVariedEvents(*engine, 40);
    }

    auto firstAudio = renderAudio(first, 24000);
    auto secondAudio = renderAudio(second, 24000);
    auto otherAudio = renderAudio(other, 24000);

    check(firstAudio.left == secondAudio.left);
    check(firstAudio.right == secondAudio.right);
    check(firstAudio.left != otherAudio.left);
};

auto tBlockSizeIndependent = test("Audio/blockSizeDoesNotChangeOutput") = []
{
    auto reference = std::vector<float> {};

    for (auto blockSize: {256, 1, 37, 64, 1000, 24000})
    {
        auto engine = SoundEngine(audioTestRate);
        engine.setWater(0.7f);
        engine.setRoom(0.9f);
        triggerVariedEvents(engine, 30);
        auto audio = renderAudio(engine, 24000, blockSize);

        if (reference.empty())
            reference = audio.right;

        check(audio.right == reference);
    }
};

auto tPanFollowsDirection = test("Audio/panFollowsDirection") = []
{
    for (auto pan: {-1.0f, -0.4f, 0.4f, 1.0f})
    {
        auto engine = SoundEngine(audioTestRate);
        auto event = SoundEvent {};
        event.pan = pan;
        engine.trigger(event);
        auto audio = renderAudio(engine, 24000);

        auto isLeftLouder = findEnergy(audio.left) > findEnergy(audio.right);
        check(isLeftLouder == (pan < 0.0f));
    }
};

auto tPanKeepsPower = test("Audio/panKeepsPowerConstant") = []
{
    auto powerAt = [](float pan)
    {
        auto engine = SoundEngine(audioTestRate);
        engine.setRoom(0.0f);

        // Lets the room glide down to dry first.
        renderAudio(engine, audioTestRate * 4);

        auto event = SoundEvent {};
        event.pan = pan;
        engine.trigger(event);
        auto audio = renderAudio(engine, 24000);
        return findEnergy(audio.left) + findEnergy(audio.right);
    };

    auto centre = powerAt(0.0f);
    check(std::abs(powerAt(-1.0f) / centre - 1.0) < 0.001);
    check(std::abs(powerAt(0.6f) / centre - 1.0) < 0.001);
};

auto tDistanceLowersLevel = test("Audio/distanceLowersLevel") = []
{
    auto previous = std::numeric_limits<double>::max();

    for (auto distance: {0.0f, 2.0f, 6.0f, 20.0f})
    {
        auto engine = SoundEngine(audioTestRate);
        auto event = SoundEvent {};
        event.distance = distance;
        engine.trigger(event);
        auto energy = findEnergy(renderAudio(engine, 24000).left);

        check(energy > 0.0);
        check(energy < previous);
        previous = energy;
    }
};

auto tFullQueueDrops = test("Audio/fullQueueDropsNewEvents") = []
{
    auto engine = SoundEngine(audioTestRate);
    auto event = createEvent(0);

    for (auto index = 0; index < SoundEngine::queueCapacity; ++index)
        check(engine.trigger(event));

    check(!engine.trigger(event));
    check(!engine.trigger(event));

    renderAudio(engine, 1, 1);
    check(engine.trigger(event));
};

auto tQueueKeepsOrder = test("Audio/queueKeepsOrderAcrossThreads") = []
{
    constexpr auto elementCount = 100000;
    auto queue = EventQueue<int, 16> {};

    auto producer = std::thread(
        [&queue]
        {
            for (auto value = 0; value < elementCount;)
            {
                if (queue.push(value))
                    ++value;
                else
                    std::this_thread::yield();
            }
        });

    auto isOrdered = true;

    for (auto expected = 0; expected < elementCount;)
    {
        auto value = -1;

        if (queue.pop(value))
            isOrdered = isOrdered && value == expected++;
        else
            std::this_thread::yield();
    }

    producer.join();
    check(isOrdered);
};

auto tQuietEventsDoNotSteal = test("Audio/quietEventsDoNotStealLoudVoices") = []
{
    auto loudOnly = SoundEngine(audioTestRate);
    auto withQuiet = SoundEngine(audioTestRate);
    auto settle = SoundEvent {};
    settle.kind = SoundKind::StoneSettle;
    auto claw = SoundEvent {};
    claw.kind = SoundKind::LizardFoot;
    claw.gain = 0.1f;

    for (auto* engine: {&loudOnly, &withQuiet})
    {
        for (auto index = 0; index < SoundEngine::voiceCount; ++index)
            engine->trigger(settle);
    }

    for (auto index = 0; index < 20; ++index)
        withQuiet.trigger(claw);

    check(renderAudio(loudOnly, 24000).left == renderAudio(withQuiet, 24000).left);
};

auto tWaterFollowsAmount = test("Audio/waterRisesAndStops") = []
{
    auto engine = SoundEngine(audioTestRate);
    engine.setWater(1.0f);
    renderAudio(engine, audioTestRate * 2);
    auto flowing = renderAudio(engine, audioTestRate);
    auto level = std::sqrt(findEnergy(flowing.left) / audioTestRate);

    check(level > 0.003);
    check(level < 0.05);

    engine.setWater(0.0f);
    renderAudio(engine, audioTestRate * 6);
    check(findPeak(renderAudio(engine, audioTestRate).left) == 0.0f);
};

auto tBadInputsAreHarmless = test("Audio/invalidInputsAreHarmless") = []
{
    auto engine = SoundEngine(audioTestRate);
    auto invalid = std::numeric_limits<float>::quiet_NaN();
    engine.setWater(invalid);
    engine.setRoom(invalid);
    engine.trigger({SoundKind::Cutlery, invalid, 0.0f, 0.0f, 0.0f});
    engine.trigger({SoundKind::Cutlery, 1.0f, invalid, invalid, invalid});
    engine.trigger({SoundKind::Cutlery, 50.0f, 9.0f, -4.0f, 30.0f});
    engine.trigger(createEvent(0));

    auto audio = renderAudio(engine, 24000);
    check(findPeak(audio.left) <= 1.0f);
    check(findPeak(audio.right) <= 1.0f);
};

auto tChannelLayouts = test("Audio/monoAndExtraChannels") = []
{
    auto monoEngine = SoundEngine(audioTestRate);
    auto surroundEngine = SoundEngine(audioTestRate);
    monoEngine.trigger(createEvent(0));
    surroundEngine.trigger(createEvent(0));

    auto mono = std::vector<float>(4800, 9.0f);
    auto front = std::vector<float>(4800, 9.0f);
    auto rear = std::vector<float>(4800, 9.0f);
    auto monoChannels = std::array<float*, 1> {mono.data()};
    auto surroundChannels =
        std::array<float*, 3> {front.data(), nullptr, rear.data()};

    monoEngine.render(monoChannels.data(), 1, 4800);
    surroundEngine.render(surroundChannels.data(), 3, 4800);

    check(findPeak(mono) > 0.01f && findPeak(mono) <= 1.0f);
    check(findPeak(front) > 0.01f && findPeak(front) <= 1.0f);
    check(findPeak(rear) == 0.0f);
};
