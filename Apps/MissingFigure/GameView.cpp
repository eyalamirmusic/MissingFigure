#include "GameView.h"

#include <eacp/Core/App/App.h>

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto distancePerWheelPoint = 0.01f;
}

GameView::GameView(OwningPointer<Place> placeToShow)
    : GamePicture(std::move(placeToShow))
{
    prepare();
}

GameView::GameView(OwningPointer<GameSession> sessionToShow)
    : GamePicture(std::move(sessionToShow))
{
    prepare();
}

void GameView::prepare()
{
    setHandlesMouseEvents(true);
    setContinuous(true);
    addSubview(menu);
    menu.onChoose = [this](PauseChoice choice) { this->choose(choice); };
}

void GameView::connect(eacp::Graphics::Window& windowToUse,
                       eacp::Graphics::GameInput& inputToUse,
                       AudioOutput& audioToUse)
{
    window = &windowToUse;
    input = &inputToUse;
    audio = &audioToUse;
}

void GameView::resized()
{
    auto bounds = getLocalBounds();
    menu.setBounds({std::round((bounds.w - PauseMenu::width) * 0.5f),
                    std::round((bounds.h - PauseMenu::height) * 0.5f),
                    PauseMenu::width,
                    PauseMenu::height});
}

void GameView::update(eacp::Threads::FrameTime time)
{
    if (window == nullptr || input == nullptr || audio == nullptr)
        return;

    auto seconds = (float) time.delta;
    auto controls =
        readControls(input->snapshot(), window->isMouseLocked(), seconds);

    if (walksByItself)
        controls.player.move = {0.f, 1.f};

    if (session() != nullptr)
    {
        handleSession(controls);
        session()->update(seconds);
    }
    else if (controls.shouldPause)
        window->setMouseLocked(false);

    // Time stands still too, so that the picture comes back as it was.
    if (session() == nullptr || !session()->isPaused())
    {
        shownPlace().look(controls.look);
        shownPlace().scaleDistance(controls.distanceFactor);

        auto steps = timestep.advance(time.delta);

        for (auto step = 0; step < steps; ++step)
            shownPlace().step(controls.player,
                              (float) FixedTimestep::secondsPerStep);
    }

    playSounds(seconds);
    showPlace(timestep.blend());
}

void GameView::handleSession(const FrameControls& controls)
{
    if (menu.isOpen())
    {
        if (controls.menuLines != 0)
            menu.move(controls.menuLines);

        if (controls.shouldPause || controls.shouldGoBack)
            setPaused(false);
        else if (controls.shouldChoose)
            menu.choose();

        return;
    }

    if (controls.shouldPause && !session()->isMapOpen())
    {
        setPaused(true);
        return;
    }

    // Escape puts the map away too.
    if (controls.shouldToggleMap || controls.shouldPause)
    {
        auto bounds = getLocalBounds();
        session()->toggleMap(bounds.w / std::fmax(bounds.h, 1.f), timestep.blend());
    }
}

void GameView::setPaused(bool shouldPause)
{
    session()->setPaused(shouldPause);

    if (shouldPause)
    {
        wasMouseCaptured = window->isMouseLocked();
        window->setMouseLocked(false);
        menu.open();
        return;
    }

    menu.close();

    if (wasMouseCaptured)
        window->setMouseLocked(true);
}

void GameView::choose(PauseChoice choice)
{
    if (choice == PauseChoice::Quit)
    {
        eacp::Apps::quit();
        return;
    }

    if (choice == PauseChoice::ReturnToSafePlace)
        session()->returnToSafePlace();

    setPaused(false);
}

void GameView::playSounds(float secondsSinceLastFrame)
{
    audio->update(secondsSinceLastFrame);
    audio->setAmbience(shownPlace().ambience());

    auto listener = shownPlace().listener(timestep.blend());

    for (const auto& sound: shownPlace().takeSounds())
        audio->play(heardFrom(listener, sound));
}

void GameView::mouseDown(const eacp::Graphics::MouseEvent&)
{
    if (window != nullptr && !menu.isOpen())
        window->setMouseLocked(true);
}

void GameView::mouseWheel(const eacp::Graphics::MouseEvent& event)
{
    shownPlace().scaleDistance(std::exp(-event.delta.y * distancePerWheelPoint));
}
} // namespace MissingFigure
