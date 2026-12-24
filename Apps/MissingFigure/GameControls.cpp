#include "GameControls.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto radiansPerMousePoint = 0.0028f;
constexpr auto stickTurnSpeed = 2.6f;
constexpr auto stickDeadZone = 0.15f;
constexpr auto studyDistanceSpeed = 1.2f;

// Rescaled past the dead zone, so slow walking is still reachable.
Vec2 withDeadZone(const eacp::Graphics::Point& stick)
{
    auto value = Vec2 {stick.x, stick.y};
    auto reach = length(value);

    if (reach <= stickDeadZone)
        return {};

    auto scaled = std::fmin(1.f, (reach - stickDeadZone) / (1.f - stickDeadZone));
    return value * (scaled / reach);
}
} // namespace

FrameControls readControls(const eacp::Graphics::GameInputFrame& input,
                           bool isMouseCaptured,
                           float secondsSinceLastFrame)
{
    using namespace eacp::Graphics;

    auto axis = [&](uint16_t positive, uint16_t negative)
    {
        return (input.isDown(positive) ? 1.f : 0.f)
               - (input.isDown(negative) ? 1.f : 0.f);
    };

    auto result = FrameControls {};
    auto wasEitherPressed = [&](uint16_t first, uint16_t second)
    { return input.wasPressed(first) || input.wasPressed(second); };

    result.shouldPause = input.wasPressed(KeyCode::Escape);
    result.shouldToggleMap = input.wasPressed(KeyCode::M);
    result.shouldChoose = wasEitherPressed(KeyCode::Return, KeyCode::E);
    result.menuLines = (wasEitherPressed(KeyCode::DownArrow, KeyCode::S) ? 1 : 0)
                       - (wasEitherPressed(KeyCode::UpArrow, KeyCode::W) ? 1 : 0);
    result.player.move = {axis(KeyCode::D, KeyCode::A),
                          axis(KeyCode::W, KeyCode::S)};
    result.player.isStudying = input.isMouseDown(MouseButton::Right);
    result.player.shouldInteract = input.isDown(KeyCode::E);
    result.player.shouldRecentre = input.isDown(KeyCode::R);
    result.player.shouldRetreat = input.isDown(KeyCode::Delete);

    if (isMouseCaptured)
        result.look = Vec2 {input.mouseDelta().x, input.mouseDelta().y}
                      * -radiansPerMousePoint;

    for (const auto& pad: input.gamepads())
    {
        auto turn = withDeadZone(pad.rightStick());
        auto isStudying = pad.axis(GamepadAxis::LeftTrigger) > 0.5f;

        result.player.move += withDeadZone(pad.leftStick());
        result.player.isStudying |= isStudying;
        result.player.shouldInteract |= pad.isDown(GamepadButton::South);
        result.player.shouldRecentre |= pad.isDown(GamepadButton::RightStick);
        result.player.shouldRetreat |= pad.isDown(GamepadButton::East);

        result.shouldPause |= pad.wasPressed(GamepadButton::Start);
        result.shouldToggleMap |= pad.wasPressed(GamepadButton::Back);
        result.shouldChoose |= pad.wasPressed(GamepadButton::South);
        result.shouldGoBack |= pad.wasPressed(GamepadButton::East);
        result.menuLines += (pad.wasPressed(GamepadButton::DpadDown) ? 1 : 0)
                            - (pad.wasPressed(GamepadButton::DpadUp) ? 1 : 0);

        if (isStudying)
            result.distanceFactor *=
                std::exp(-turn.y * studyDistanceSpeed * secondsSinceLastFrame);

        auto tilt = isStudying ? 0.f : turn.y;
        result.look +=
            Vec2 {-turn.x, tilt} * (stickTurnSpeed * secondsSinceLastFrame);
    }

    return result;
}
} // namespace MissingFigure
