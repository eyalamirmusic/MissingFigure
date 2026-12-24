#include "GameView.h"

#include <Places/PlaceRegistry.h>

#include <eacp/Core/App/Args.h>
#include <eacp/Core/Core.h>

namespace
{
struct GameOptions
{
    // Null for the game itself.
    const MissingFigure::NamedView* view = nullptr;
    MissingFigure::GameOptions game;
    MissingFigure::AudioSettings audio;
    bool logsAudio = false;
    bool walksByItself = false;
    bool hasReducedRoll = false;
};

GameOptions& gameOptions()
{
    static auto options = GameOptions {};
    return options;
}

MissingFigure::GameView openView()
{
    using namespace MissingFigure;

    if (gameOptions().view != nullptr)
        return GameView {gameOptions().view->open()};

    return GameView {
        OwningPointer<GameSession> {new GameSession {gameOptions().game}}};
}

struct MissingFigureApp
{
    MissingFigureApp()
    {
        view.connect(window, input, audio);
        view.setWalksByItself(gameOptions().walksByItself);
        view.setReducedRoll(gameOptions().hasReducedRoll);
        view.focus();
    }

    void logAudio()
    {
        if (!gameOptions().logsAudio)
            return;

        auto activity = audio.takeActivity();
        eacp::LOG("Audio: ",
                  activity.callbackCount,
                  " callbacks at ",
                  activity.sampleRate,
                  " Hz, peak ",
                  activity.peak);
    }

    MissingFigure::AudioOutput audio {gameOptions().audio};
    MissingFigure::GameView view = openView();
    eacp::Graphics::Window window {
        view, {.title = "The Missing Figure", .width = 1280, .height = 720}};
    eacp::Graphics::GameInput input {window};
    eacp::Threads::Timer audioLogTimer {[this] { logAudio(); }, 1};
};

void listViews()
{
    for (const auto& view: MissingFigure::namedViews())
        eacp::Console::print(view.name + "  " + view.description);
}
} // namespace

int main(int argc, char* argv[])
{
    auto& options = gameOptions();
    auto viewName = std::string {};
    auto savePath = MissingFigure::defaultSavePath().str();
    auto isUnsaved = false;
    auto shouldList = false;
    auto parser = eacp::Args::Parser {"MissingFigure", "The Missing Figure."};

    parser.flag("--new-game", options.game.isNewGame, "Begin the journey again");
    parser.option("--save", savePath, "The file the journey is kept in");
    parser.flag("--no-save", isUnsaved, "Neither read nor write a journey");
    parser.option("--view", viewName, "A single named view to open, without saving");
    parser.flag("--list", shouldList, "List the views and exit");
    parser.option("--volume", options.audio.volume, "The master volume, 0 to 1")
        .atLeast(0.f)
        .atMost(1.f);
    parser.flag("--mute", options.audio.isMuted, "Start without sound");
    parser.flag("--log-audio", options.logsAudio, "Log the sound every second");
    parser.flag("--walk", options.walksByItself, "Walk forward without a key");
    parser.flag("--reduced-roll",
                options.hasReducedRoll,
                "Turn the horizon slowly as gravity changes");

    if (auto exitCode = parser.exitCodeFor(parser.parse(argc, argv)))
        return *exitCode;

    if (shouldList)
    {
        listViews();
        return 0;
    }

    if (!viewName.empty())
    {
        options.view = MissingFigure::findNamedView(viewName);

        if (options.view == nullptr)
            return parser.fail("no view named '" + viewName + "'; see --list");
    }

    if (!isUnsaved && !savePath.empty())
        options.game.save = eacp::FilePath {savePath};

    return eacp::Apps::run<MissingFigureApp>(argc, argv);
}
