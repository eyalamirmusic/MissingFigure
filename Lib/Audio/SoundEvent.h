#pragma once

namespace MissingFigure::Audio
{

enum class SoundKind
{
    FootstepStone,
    FootstepPaper,
    LizardFoot,
    PageRustle,
    CrockeryClink,
    Cutlery,
    DoorLatch,
    PaperPress,
    PanelCreak,
    StoneSettle,
    WingBeat,
    InkStroke
};

inline constexpr int soundKindCount = 12;

struct SoundEvent
{
    SoundKind kind = SoundKind::FootstepStone;

    // 0 to 2, where 1 is the natural level of the sound.
    float gain = 1.0f;

    // -1 is left, 1 is right.
    float pan = 0.0f;

    // Metres from the listener.
    float distance = 0.0f;

    // -1 to 1: lower and slower to higher and quicker. Every trigger also gets
    // a small variation of its own, so 0 never repeats exactly.
    float variation = 0.0f;
};

} // namespace MissingFigure::Audio
