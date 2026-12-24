#include "PauseMenu.h"

#include <eacp/Graphics/Primitives/TextMetrics.h>

#include <algorithm>
#include <array>

namespace MissingFigure
{
using namespace eacp::Graphics;

namespace
{
constexpr auto lineCount = 3;
constexpr auto firstLine = 34.f;
constexpr auto lineHeight = 48.f;

constexpr auto ink = Color {0.06f, 0.06f, 0.06f};
constexpr auto paper = Color {0.97f, 0.97f, 0.96f};

const std::array<std::string, lineCount> lines {
    "Resume", "Return to the last safe place", "Quit"};

const Font& lineFont()
{
    static const auto font =
        Font {FontOptions {}.withName("Georgia").withSize(21.f)};
    return font;
}

const Font& hintFont()
{
    static const auto font =
        Font {FontOptions {}.withName("Georgia").withSize(12.f)};
    return font;
}
} // namespace

PauseMenu::PauseMenu()
{
    setHandlesMouseEvents(true);
    setVisible(false);
}

void PauseMenu::open()
{
    chosen = 0;
    setVisible(true);
    repaint();
}

void PauseMenu::move(int by)
{
    chosen = ((chosen + by) % lineCount + lineCount) % lineCount;
    repaint();
}

void PauseMenu::choose()
{
    onChoose((PauseChoice) chosen);
}

int PauseMenu::lineAt(const Point& point) const
{
    if (point.y < firstLine || point.y >= firstLine + lineHeight * (float) lineCount)
        return -1;

    return std::min((int) ((point.y - firstLine) / lineHeight), lineCount - 1);
}

void PauseMenu::mouseMoved(const MouseEvent& event)
{
    auto line = lineAt(event.pos);

    if (line < 0 || line == chosen)
        return;

    chosen = line;
    repaint();
}

void PauseMenu::mouseDown(const MouseEvent& event)
{
    auto line = lineAt(event.pos);

    if (line < 0)
        return;

    chosen = line;
    choose();
}

void PauseMenu::paint(Context& context)
{
    context.setColor(paper);
    context.fillRect({0.f, 0.f, width, height});

    // A heavy rule and a thin one inside it, as round a print.
    context.setColor(ink);
    context.setLineWidth(3.f);
    context.strokeRect({5.f, 5.f, width - 10.f, height - 10.f});
    context.setLineWidth(1.f);
    context.strokeRect({11.f, 11.f, width - 22.f, height - 22.f});

    for (auto index = 0; index < lineCount; ++index)
    {
        const auto& text = lines[(size_t) index];
        auto wide = TextMetrics::measureWidth(text, lineFont());
        auto left = (width - wide) * 0.5f;
        auto base = firstLine + lineHeight * (float) index + 31.f;
        context.drawText(text, {left, base}, lineFont());

        if (index == chosen)
        {
            context.setLineWidth(2.f);
            context.drawLine({left, base + 7.f}, {left + wide, base + 7.f});
        }
    }

    auto hint =
        std::string {"M  the print      R  recentre      right button  study"};
    auto wide = TextMetrics::measureWidth(hint, hintFont());
    context.drawText(hint, {(width - wide) * 0.5f, height - 26.f}, hintFont());
}
} // namespace MissingFigure
