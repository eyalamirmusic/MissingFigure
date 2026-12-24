#include "PassageParts.h"
#include "PassageSweep.h"

#include <cmath>

namespace MissingFigure
{
namespace
{
constexpr auto stationSpacing = passageLength / 125.f;

SweepMarks marksOfSide(int piece, int side)
{
    switch (sideKind(piece, side))
    {
        case SideKind::Tread:
        case SideKind::Under:
            return SweepMarks::Inward;

        case SideKind::Front:
        case SideKind::Back:
            return SweepMarks::Upward;

        case SideKind::Round:
            break;
    }

    return SweepMarks::RoundTheOutline;
}

std::string nameOf(int piece)
{
    switch (pieceKind(piece))
    {
        case PieceKind::LowerBoard:
            return "lower board";

        case PieceKind::UpperBoard:
            return "upper board";

        case PieceKind::Binding:
            return "binding";

        case PieceKind::Pages:
            break;
    }

    return "pages " + std::to_string(piece - 1);
}

// The newel's front half is round on the plan, and stands before the flight.
struct NewelNose
{
    static constexpr auto stepCount = 7;

    explicit NewelNose(const PieceOutline& outline)
    {
        near = outline[0].x;
        far = near;

        for (const auto& corner: outline)
        {
            near = std::min(near, corner.x);
            far = std::max(far, corner.x);
        }
    }

    float angleAt(int step) const
    {
        return radians(84.f) * (1.f - (float) step / (float) stepCount);
    }

    float alongAt(int step) const
    {
        return -std::sin(angleAt(step)) * (far - near) * 0.5f;
    }

    PieceOutline narrowed(PieceOutline outline, int step) const
    {
        auto middle = (near + far) * 0.5f;

        for (auto& corner: outline)
            corner.x = middle + (corner.x - middle) * std::cos(angleAt(step));

        return outline;
    }

    float near = 0.f;
    float far = 0.f;
};

void addPiece(BookPassage& passage, int piece)
{
    auto alongs = Vector<float> {};
    auto sweep = Sweep {};

    if (pieceKind(piece) == PieceKind::Binding)
    {
        auto outline = pieceOutline(piece, 0.f);
        auto nose = NewelNose {outline};

        for (auto step = 0; step < NewelNose::stepCount; ++step)
        {
            alongs.add(nose.alongAt(step));
            sweep.outlines.add(nose.narrowed(outline, step));
        }
    }

    for (auto along: passageStations(0.f, passageLength, stationSpacing))
    {
        alongs.add(along);
        sweep.outlines.add(pieceOutline(piece, along));
    }

    if (auto overrun = pieceOverrun(piece); overrun > 0.f)
    {
        alongs.add(passageLength + overrun);
        sweep.outlines.add(pieceOutline(piece, passageLength));
    }

    for (auto along: alongs)
        sweep.frames.add(passageSection(along));

    sweep.toneAt = [&](const SweepPlace& place)
    {
        return sideTone(piece, place.side, place.isAtSideEnd, alongs[place.station]);
    };
    sweep.endToneAt = [&](bool isLast)
    { return endTone(piece, isLast ? passageLength : 0.f); };
    sweep.mediumAt = [&](int band, int) { return pieceMedium(piece, alongs[band]); };
    sweep.marksOf = [&](int side) { return marksOfSide(piece, side); };
    sweep.faceOf = [](int, int) { return 0; };
    sweep.objectId = passageBookId;

    auto first = passage.mesh.indices.size();
    addSweep(passage.mesh, sweep);
    passage.solids.add(
        {nameOf(piece), first, passage.mesh.indices.size() - first});
}
} // namespace

Vector<float> passageStations(float from, float to, float spacing)
{
    auto result = Vector<float> {};
    auto count = (int) std::ceil((to - from) / spacing - 0.01f);

    for (auto step = 0; step <= count; ++step)
        result.add(mixed(from, to, (float) step / (float) count));

    return result;
}

void addPassageStack(BookPassage& passage)
{
    for (auto piece = 0; piece < passagePieceCount; ++piece)
        addPiece(passage, piece);
}
} // namespace MissingFigure
