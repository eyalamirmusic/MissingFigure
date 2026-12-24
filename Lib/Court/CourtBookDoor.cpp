#include "CourtParts.h"

namespace MissingFigure
{
namespace
{
constexpr auto low = bookDoorMiddle - bookDoorHalfWidth;
constexpr auto high = bookDoorMiddle + bookDoorHalfWidth;
constexpr auto head = readerFloor + bookDoorHeight;

void addSurround(CourtBuilder& builder)
{
    constexpr auto courses = 5;
    constexpr auto wall = 10.f;
    constexpr auto proud = wall - 0.2f;
    constexpr auto within = wall + 0.2f;
    constexpr auto course = bookDoorHeight / (float) courses;

    builder.beginElement("book door stones");

    for (auto index = 0; index < courses; ++index)
    {
        auto isLong = index % 2 == 0;
        auto width = isLong ? 0.55f : 0.38f;
        auto tones = FaceTones {.all = isLong ? 0.84f : 0.74f};
        auto foot = readerFloor + course * (float) index;

        builder.addBox(
            {proud, foot, low - width}, {within, foot + course, low}, tones);
        builder.addBox(
            {proud, foot, high}, {within, foot + course, high + width}, tones);
    }

    builder.addBox({proud, head, low - 0.55f},
                   {within, head + 0.75f, high + 0.55f},
                   {.all = 0.8f});

    // On from where the reader's floor ends.
    builder.beginElement("book door sill");
    builder.addBox({within, readerFloor - 0.25f, low - 0.05f},
                   {bookDoorFace + 0.25f, readerFloor, high + 0.05f},
                   {.all = 0.74f});
}

// It all lies in what a passage set on the door cuts away, so that attaching one
// opens it.
void addLeaf(CourtBuilder& builder)
{
    constexpr auto boards = 7;
    constexpr auto gap = 0.03f;
    constexpr auto foot = readerFloor + 0.02f;
    constexpr auto top = head - 0.05f;
    constexpr auto board = (bookDoorHalfWidth - gap) * 2.f / (float) boards;

    builder.beginElement("book door");
    builder.addBox({bookDoorFace + 0.07f, foot, low + gap},
                   {bookDoorFace + 0.17f, top, high - gap},
                   {.all = 0.4f});

    for (auto index = 0; index < boards; index += 2)
    {
        auto from = low + gap + board * (float) index;
        builder.addBox({bookDoorFace + 0.03f, foot, from},
                       {bookDoorFace + 0.08f, top, from + board},
                       {.all = 0.5f});
    }

    for (auto share: {0.18f, 0.78f})
    {
        auto y = readerFloor + bookDoorHeight * share;
        builder.addBox({bookDoorFace - 0.03f, y, low + gap + 0.1f},
                       {bookDoorFace + 0.04f, y + 0.22f, high - gap - 0.4f},
                       {.all = 0.2f});
    }
}

// Behind the dark wall, round the passage beyond the door.
void addHouse(CourtBuilder& builder)
{
    constexpr auto roof = 27.f;

    auto plan = [](float beyond)
    { return rectangle({16.9f, -21.2f - beyond}, {28.6f + beyond, 0.1f + beyond}); };

    builder.beginElement("book house");
    builder.addExtrusion(CourtAxis::Y,
                         courtFooting,
                         roof,
                         plan(0.f),
                         {.all = 0.6f, .right = 0.76f, .up = 0.8f, .front = 0.83f});
    builder.addExtrusion(
        CourtAxis::Y, roof, roof + 0.7f, plan(0.4f), {.all = 0.8f, .down = 0.4f});
}
} // namespace

void addBookDoor(CourtBuilder& builder)
{
    addSurround(builder);
    addLeaf(builder);
    addHouse(builder);
}
} // namespace MissingFigure
