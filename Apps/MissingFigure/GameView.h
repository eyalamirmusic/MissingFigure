#pragma once

#include "AudioOutput.h"
#include "GameControls.h"
#include "GamePicture.h"
#include "PauseMenu.h"

#include <World/FixedTimestep.h>

namespace MissingFigure
{
class GameView final : public GamePicture
{
public:
    explicit GameView(OwningPointer<Place> placeToShow);
    explicit GameView(OwningPointer<GameSession> sessionToShow);

    // All must outlive the view's last frame.
    void connect(eacp::Graphics::Window& windowToUse,
                 eacp::Graphics::GameInput& inputToUse,
                 AudioOutput& audioToUse);

    // Walks forward by itself, to listen or measure without touching a key.
    void setWalksByItself(bool shouldWalk) { walksByItself = shouldWalk; }

    void setReducedRoll(bool isReduced) { shownPlace().setReducedRoll(isReduced); }

    void update(eacp::Threads::FrameTime time) override;
    void resized() override;
    void mouseDown(const eacp::Graphics::MouseEvent& event) override;
    void mouseWheel(const eacp::Graphics::MouseEvent& event) override;

private:
    void prepare();
    void handleSession(const FrameControls& controls);
    void setPaused(bool shouldPause);
    void choose(PauseChoice choice);
    void playSounds(float secondsSinceLastFrame);

    PauseMenu menu;
    FixedTimestep timestep;
    eacp::Graphics::Window* window = nullptr;
    eacp::Graphics::GameInput* input = nullptr;
    AudioOutput* audio = nullptr;
    bool walksByItself = false;
    bool wasMouseCaptured = false;
};
} // namespace MissingFigure
