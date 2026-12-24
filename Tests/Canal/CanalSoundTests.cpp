#include <Canal/GardenBird.h>
#include <Canal/PlayableCanal.h>

#include <NanoTest/NanoTest.h>

using namespace nano;
using namespace MissingFigure;

namespace CanalSoundChecks
{
using Audio::SoundKind;

const Vec3 besideTheBird {3.5f, -0.79f, -7.4f};

Vector<WorldSound> flightSounds(GardenBird& bird, float rate)
{
    auto result = Vector<WorldSound> {};

    for (auto time = 0.f; time < GardenBird::flight + 2.f; time += 1.f / rate)
    {
        bird.step(besideTheBird, 1.f / rate);
        bird.addSounds(result);
    }

    return result;
}

int countOf(const Vector<WorldSound>& sounds, SoundKind kind)
{
    auto count = 0;

    for (const auto& sound: sounds)
        count += sound.kind == kind ? 1 : 0;

    return count;
}
} // namespace CanalSoundChecks

using namespace CanalSoundChecks;

auto tBirdHeard = test("Canal/theBirdIsHeardLeavingTheSameAtAnyRate") = []
{
    auto first = GardenBird {};
    auto expected = flightSounds(first, 60.f);
    check(expected.size() > 8);
    check(expected[0].kind == SoundKind::PageRustle);
    check(countOf(expected, SoundKind::PageRustle) == 1);
    check(countOf(expected, SoundKind::WingBeat) == expected.size() - 1);

    // From the wall, then ever further along its flight.
    check(distance(expected[0].position, canalLayout().birdFrame.position) < 1.f);
    check(distance(expected[expected.size() - 1].position, expected[0].position)
          > 10.f);

    for (auto rate: {7.f, 30.f, 144.f})
    {
        auto bird = GardenBird {};
        auto sounds = flightSounds(bird, rate);
        check(sounds.size() == expected.size());

        for (auto index = 0; index < sounds.size(); ++index)
        {
            check(sounds[index].kind == expected[index].kind);
            check(sounds[index].position == expected[index].position);
            check(sounds[index].gain == expected[index].gain);
            check(sounds[index].gain > 0.f && sounds[index].gain <= 1.f);
        }
    }
};

auto tBirdGoneSilent = test("Canal/aBirdThatLeftBeforeIsSilent") = []
{
    auto bird = GardenBird {};
    bird.setGone();
    check(flightSounds(bird, 30.f).empty());
};

auto tCanalViewHeard = test("Canal/theCanalByItselfHasTheSpansSounds") = []
{
    auto place = makePlayableCanal(false);
    place->solveByItself();
    auto sounds = Vector<WorldSound> {};

    for (auto step = 0; step < 150 * 60 && place->isSolving(); ++step)
    {
        place->step({}, 1.f / 60.f);

        for (const auto& sound: place->takeSounds())
            sounds.add(sound);
    }

    check(place->isSpanBuilt());
    check(countOf(sounds, SoundKind::PaperPress) == 2);
    check(countOf(sounds, SoundKind::PanelCreak) == 4);
    check(countOf(sounds, SoundKind::StoneSettle) == 5);
    check(countOf(sounds, SoundKind::WingBeat) == 0);
};
