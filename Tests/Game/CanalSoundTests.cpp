#include <Audio/SoundEngine.h>
#include <Canal/PlayableCanal.h>
#include <Game/GameSession.h>

#include <NanoTest/NanoTest.h>
#include <eacp/Core/Utils/Files.h>
#include <eacp/Core/Utils/TemporaryFile.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace nano;
using namespace MissingFigure;

namespace CanalSoundChecks
{
using Audio::SoundKind;

struct Folder
{
    Folder() { eacp::Files::createDirectories(folder.path()); }

    GameOptions options() const { return {.save = folder.path() / "canal.json"}; }

    void begin(const std::string& place,
               const RouteStop& stop,
               const WorldChanges& changes = {}) const
    {
        auto record = JourneyRecord {};
        record.changes = changes;
        record.stand = {
            place, {stop.patch, stop.position, {0.f, 1.f}}, PlayerForm::Person};
        record.safeStand = record.stand;
        check(saveJourney(Journey {worldGraph(), record}, *options().save));
    }

    void beginOnTowpath() const
    {
        begin("canal.towpath", canalStop("towpath.west", {-6.5f, 0.f, 5.f}));
    }

    eacp::TemporaryFile folder;
};

// What only the span and the bird sound like, among all that is heard at the canal.
bool isOfTheStory(SoundKind kind)
{
    switch (kind)
    {
        case SoundKind::PageRustle:
        case SoundKind::PaperPress:
        case SoundKind::PanelCreak:
        case SoundKind::StoneSettle:
        case SoundKind::WingBeat:
        case SoundKind::InkStroke:
            return true;
        default:
            return false;
    }
}

struct Heard
{
    WorldSound sound;
    float time = 0.f;
};

// Plays a game and listens to it, as the app does.
struct Listening
{
    Listening(const GameOptions& options, float rateToUse)
        : game(options)
        , rate(rateToUse)
    {
    }

    void step(const PlayerInput& input = {})
    {
        game.step(input, 1.f / rate);
        time += 1.f / rate;

        for (const auto& sound: game.takeSounds())
        {
            if (!isOfTheStory(sound.kind))
                continue;

            heard.add({sound, time});
            engine.trigger(heardFrom(game.listener(1.f), sound));
        }

        render();
    }

    void wait(float seconds)
    {
        for (auto end = time + seconds; time < end;)
            step();
    }

    void render()
    {
        auto left = std::vector<float>((std::size_t) (sampleRate / rate));
        auto right = left;
        float* channels[] = {left.data(), right.data()};
        engine.render(channels, 2, (int) left.size());
        lastPeak = 0.f;

        for (const auto& channel: {left, right})
            for (auto sample: channel)
            {
                isFinite = isFinite && std::isfinite(sample);
                lastPeak = std::max(lastPeak, std::abs(sample));
            }

        peak = std::max(peak, lastPeak);
    }

    // Until `phase` is reached, or with none until the walk is over.
    bool solve(std::optional<BridgePhase> phase = {})
    {
        auto walk = CanalPuzzleWalk {};

        for (auto end = time + 150.f; time < end;)
        {
            if (phase ? game.missingSpan()->phase() == *phase : walk.isDone())
                return true;

            step(walk.next(game.player(), *game.missingSpan(), 1.f / rate));
        }

        return false;
    }

    bool walkTo(const RouteStop& stop)
    {
        auto walk = GuidedWalk {{stop}};

        for (auto end = time + 90.f; time < end;)
        {
            auto move = walk.move(game.player());

            if (walk.isDone())
                return true;

            step({.move = move});
        }

        return false;
    }

    static constexpr float sampleRate = 48000.f;

    GameSession game;
    float rate;
    float time = 0.f;
    Vector<Heard> heard;
    Audio::SoundEngine engine {sampleRate};
    float peak = 0.f;
    float lastPeak = 0.f;
    bool isFinite = true;
};

Vector<SoundKind> kindsOf(const Vector<Heard>& heard)
{
    auto result = Vector<SoundKind> {};

    for (const auto& each: heard)
        result.add(each.sound.kind);

    return result;
}

// The attempt from the front, lying in at the back, the print, the ink, the hinge, the
// treads and the landing.
Vector<SoundKind> wholePuzzle(bool isReduced)
{
    using enum SoundKind;

    if (isReduced)
        return {PaperPress,
                PageRustle,
                PaperPress,
                InkStroke,
                PanelCreak,
                StoneSettle,
                StoneSettle};

    return {PaperPress,
            PageRustle,
            PaperPress,
            InkStroke,
            InkStroke,
            InkStroke,
            PanelCreak,
            PanelCreak,
            PanelCreak,
            PanelCreak,
            StoneSettle,
            StoneSettle,
            StoneSettle,
            StoneSettle,
            StoneSettle};
}

void checkPuzzle(float rate, bool isReduced)
{
    auto folder = Folder {};
    folder.beginOnTowpath();

    {
        auto playing = Listening {folder.options(), rate};
        playing.game.setReducedRoll(isReduced);
        check(playing.solve());
        playing.wait(2.f);

        const auto& heard = playing.heard;
        check(kindsOf(heard) == wholePuzzle(isReduced));

        if (heard.size() < 4)
            return;

        const auto& attempt = heard[0];
        const auto& layingIn = heard[1];
        const auto& print = heard[2];
        const auto& landing = heard[heard.size() - 1];
        auto fold = isReduced ? SpanMechanism::reducedFoldSeconds
                              : SpanMechanism::foldSeconds;

        check(attempt.sound.gain < print.sound.gain * 0.5f);
        check(print.time > attempt.time + 1.f);
        check(std::abs(print.time - layingIn.time - SpanMechanism::pressSeconds)
              < 0.1f);
        check(std::abs(landing.time - print.time - fold) < 0.1f);

        // Each where it happens: in the opening, and across the water.
        auto hole = canalSpanPanel().opening().position;
        auto opening =
            canalSpanPanel().frameAt(SheetFace::Back, hole.x, hole.y, 0.f);
        check(distance(attempt.sound.position, opening.position) < 0.15f);
        check(distance(print.sound.position, opening.position) < 0.15f);
        check(distance(landing.sound.position, {0.f, 1.36f, -3.2f}) < 0.3f);

        std::printf("  at %.0f Hz the loudest is %.3f\n", rate, playing.peak);
        check(playing.isFinite);
        check(playing.peak > 0.01f);
        check(playing.peak < 0.4f);
        check(playing.lastPeak < 1.e-4f);
        check(playing.game.save());
    }

    auto again = Listening {folder.options(), rate};
    check(again.game.missingSpan() == nullptr);
    again.wait(10.f);
    check(again.heard.empty());
    check(again.peak == 0.f);
}

RouteStop besideTheBird()
{
    return canalStop("under.garden", {3.5f, -0.79f, -7.4f});
}

Vector<SoundKind> checkBird(float rate)
{
    auto folder = Folder {};
    folder.begin("canal.underside",
                 canalStop("under.garden", {-1.f, -0.79f, -6.5f}),
                 {spanBuiltChange});
    auto kinds = Vector<SoundKind> {};

    {
        auto playing = Listening {folder.options(), rate};
        playing.wait(1.f);
        check(playing.heard.empty());

        check(playing.walkTo(besideTheBird()));
        playing.wait(GardenBird::flight + 1.f);
        kinds = kindsOf(playing.heard);
        check(playing.isFinite);
        check(playing.peak > 0.01f);
        check(playing.peak < 0.4f);
    }

    auto again = Listening {folder.options(), rate};
    check(again.game.journey().hasChange(birdFlownChange));
    again.wait(5.f);
    check(again.heard.empty());
    return kinds;
}
} // namespace CanalSoundChecks

using namespace CanalSoundChecks;

auto soundPuzzle30 =
    test("Game/missingSpanIsHeardOnceAt30") = [] { checkPuzzle(30.f, false); };

auto soundPuzzle144 =
    test("Game/missingSpanIsHeardOnceAt144") = [] { checkPuzzle(144.f, false); };

auto soundPuzzleReduced = test("Game/shortFoldHasFewerSounds") = []
{
    checkPuzzle(30.f, true);
    checkPuzzle(144.f, true);
};

auto soundBird = test("Game/birdIsHeardLeavingOnce") = []
{
    auto kinds = checkBird(30.f);
    check(kinds.size() > 8);
    check(std::count(kinds.begin(), kinds.end(), SoundKind::PageRustle) == 1);
    check(std::count(kinds.begin(), kinds.end(), SoundKind::WingBeat)
          == kinds.size() - 1);
    check(checkBird(144.f) == kinds);
};

auto soundReloadedFold = test("Game/reloadingDuringTheFoldIsSilent") = []
{
    auto folder = Folder {};
    folder.beginOnTowpath();

    {
        auto playing = Listening {folder.options(), 60.f};
        check(playing.solve(BridgePhase::Folding));
        playing.wait(2.f);
        check(playing.game.missingSpan()->isCarrying());
    }

    auto again = Listening {folder.options(), 60.f};
    again.wait(10.f);
    check(again.heard.empty());
};

auto soundReloadedAttempt = test("Game/reloadingInTheNotchIsNoNewAttempt") = []
{
    auto folder = Folder {};
    folder.beginOnTowpath();

    {
        auto playing = Listening {folder.options(), 60.f};
        check(playing.solve(BridgePhase::Mismatched));
        playing.wait(1.5f);
        check(playing.heard.size() == 1);
        check(playing.game.missingSpan()->phase() == BridgePhase::Mismatched);
        check(playing.game.save());
    }

    auto again = Listening {folder.options(), 60.f};
    again.wait(3.f);
    check(again.game.missingSpan()->phase() == BridgePhase::Mismatched);
    check(again.heard.empty());
};
