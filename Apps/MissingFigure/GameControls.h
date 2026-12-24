#pragma once

#include <World/Place.h>

#include <eacp/Graphics/Graphics.h>

namespace MissingFigure
{
// One drawn frame's worth of intentions, from the keyboard, mouse and gamepads.
struct FrameControls
{
    PlayerInput player;
    Vec2 look;
    float distanceFactor = 1.f;

    // Each true only in the frame it is pressed. Escape or Menu, and M or View.
    bool shouldPause = false;
    bool shouldToggleMap = false;

    // For a menu, down positive.
    int menuLines = 0;
    bool shouldChoose = false;
    bool shouldGoBack = false;
};

FrameControls readControls(const eacp::Graphics::GameInputFrame& input,
                           bool isMouseCaptured,
                           float secondsSinceLastFrame);
} // namespace MissingFigure
