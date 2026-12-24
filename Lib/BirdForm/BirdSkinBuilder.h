#pragma once

#include "BirdModel.h"

#include <map>
#include <tuple>

namespace MissingFigure
{
// Lofts the body from beak to tail as rings, and lets a wing grow from an opening in
// either side, so the skin has no joins. The right half is made and the left is its
// mirror image, triangle for triangle. Lengths are for a bird of length 1.
class BirdSkinBuilder
{
public:
    explicit BirdSkinBuilder(const BirdLook& lookToUse);

    BirdSkin build();

private:
    // Which of a point's normals a corner has: the tail and the trailing edges are
    // too sharp to share one between the back and the belly.
    enum class Sheet
    {
        Round,
        Back,
        Belly,
        Cap
    };

    struct Corner
    {
        int point = 0;
        int before = 0;
        int after = 0;
        Sheet sheet = Sheet::Round;
        Vec2 surface;
    };

    // One line across the wing from the leading to the trailing edge. Two of them
    // enclose the gap between two feathers.
    struct Rib
    {
        float outwardAt(float chord) const;

        // Of the feather's length lost to its rounded end.
        float shortening() const;

        float outward = 0.f;

        // Which side of a gap it is on, or 0; and the width of the feather there.
        float side = 0.f;
        float featherWidth = 0.f;

        // Across the feather, 0 to 1.
        float place = 0.5f;
        bool opensGap = false;
    };

    void chooseLayout();
    void addRibs();

    int addPoint(const Vec3& position, float wingShare);
    void addTriangle(const Corner& a, const Corner& b, const Corner& c, float tone);
    void addQuad(const Corner& a,
                 const Corner& b,
                 const Corner& c,
                 const Corner& d,
                 float tone);

    void addBody();
    void addEye();
    void addTailEnd();
    void addWing();
    void addContour();

    int ringPoint(int ring, int column) const;
    bool isInOpening(int ring, int column) const;
    bool isEye(int ring, int column) const;
    Corner bodyCorner(int ring, int column) const;

    // Round a rib: the leading edge, back over the top, the trailing edge, and
    // forward again underneath. Rib -1 is the opening in the body.
    int loopSize() const { return 2 * chords.size() + 2; }
    int loopPoint(int rib, int place) const;
    Vec3 ribPosition(const Rib& rib, int place) const;
    float chordAt(int place) const;
    Corner wingCorner(int rib, int place, bool isBelly) const;
    int mirrored(int point) const { return mirrorOf[point]; }

    BirdLook look;
    BirdSkin skin;

    bool isNear = true;
    int columns = 24;
    int openingFrom = 0;
    int openingTo = 0;

    // Along the body, and back over the wing between its edges.
    Vector<float> rings;
    Vector<float> chords;
    Vector<Rib> ribs;

    int beakTip = 0;
    Vector<int> bodyPoints;
    Vector<int> wingPoints;
    Vector<int> mirrorOf;

    using VertexKey = std::tuple<int, int, float, float, float>;
    std::map<VertexKey, int> vertexOf;
    std::map<std::pair<int, int>, int> normalOwnerOf;
};
} // namespace MissingFigure
