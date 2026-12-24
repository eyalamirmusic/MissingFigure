#pragma once

#include <eacp/Graphics/Graphics.h>

#include <functional>

namespace MissingFigure
{
enum class PauseChoice
{
    Resume,
    ReturnToSafePlace,
    Quit
};

// A small sheet of paper over the picture, with three lines to choose from.
class PauseMenu final : public eacp::Graphics::View
{
public:
    PauseMenu();

    void open();
    void close() { setVisible(false); }
    bool isOpen() const { return isVisible(); }

    // Down is positive; past an end it comes round to the other.
    void move(int lines);
    void choose();

    void paint(eacp::Graphics::Context& context) override;
    void mouseMoved(const eacp::Graphics::MouseEvent& event) override;
    void mouseDown(const eacp::Graphics::MouseEvent& event) override;

    std::function<void(PauseChoice)> onChoose = [](PauseChoice) {};

    static constexpr float width = 380.f;
    static constexpr float height = 250.f;

private:
    int lineAt(const eacp::Graphics::Point& point) const;

    int chosen = 0;
};
} // namespace MissingFigure
