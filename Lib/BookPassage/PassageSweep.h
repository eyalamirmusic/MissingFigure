#pragma once

#include <Core/MeshData.h>

#include <functional>

namespace MissingFigure
{
// How the marks of a side are measured across the sweep.
enum class SweepMarks
{
    Upward,
    Inward,
    RoundTheOutline
};

// Where a vertex belongs, for asking its tone.
struct SweepPlace
{
    int station = 0;

    // The stretch from station `band` to the next.
    int band = 0;
    int side = 0;
    bool isAtSideEnd = false;
};

// A closed outline carried along frames, x to their right and y up, counter-clockwise
// seen from behind. Both ends are closed flat.
struct Sweep
{
    Vector<Frame> frames;

    // One for each frame, all with equally many corners.
    Vector<Vector<Vec2>> outlines;

    std::function<float(const SweepPlace&)> toneAt;
    std::function<float(bool isLast)> endToneAt;
    std::function<Medium(int band, int side)> mediumAt;
    std::function<SweepMarks(int side)> marksOf;

    // Bands of a side stay one face while this stays the same.
    std::function<int(int band, int side)> faceOf;

    std::uint32_t objectId = 0;

    // Sides that meet at less than this are shaded as one.
    float creaseAngle = radians(30.f);
};

void addSweep(MeshData& mesh, const Sweep& sweep);
} // namespace MissingFigure
