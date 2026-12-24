#pragma once

#include "FormSkin.h"

namespace MissingFigure
{
// The small fork on the player's left cuff, on its way to being the fork in the
// scales of the left forefoot. It stays dark and stays on the skin all the while:
// its two arms swing wide and round to part toward the toes.
class PlayerMark
{
public:
    // The mark's own vertices are those of `person` after the first `start`, which
    // is where there may be none.
    PlayerMark(const MeshData& person, int startToUse);

    void addTo(MeshData& mesh) const;

    // After the skin's own writeMesh(), and into the same mesh, from `first` on.
    void place(const FormSkinSource& source,
               const FormSkin& skin,
               float stage,
               MeshData& mesh,
               int first) const;

private:
    static constexpr auto ringCount = 8;

    // The person's own mesh of it: a stem of two rings, two branches of three.
    MeshData rest;
    int start = 0;
    Vector<int> rings;
};
} // namespace MissingFigure
