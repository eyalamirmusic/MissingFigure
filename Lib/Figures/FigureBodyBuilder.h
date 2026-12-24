#pragma once

#include "FigureBody.h"

namespace MissingFigure
{
// Which way the marks run over a part.
struct Weave
{
    // Radians from round the limb toward along it.
    float turn = 0.f;

    // The column of a ring where the marks may break.
    int seam = 0;

    // Whether they break across from the seam too, as down both sides of a coat.
    bool hasTwoSeams = false;
};

// Lofts the torso and head as one stack of rings, lets each arm and thumb grow
// from an opening in it and splits its foot into two legs, so the skin has no
// joins. Used once per body.
class FigureBodyBuilder
{
public:
    FigureBodyBuilder(const FigureLook& lookToUse,
                      const FigureSkeleton& skeletonToUse);

    void buildInto(FigureBody& body);

private:
    using Weights = PerJoint<float>;

    enum class Part
    {
        Skin,
        Top,
        Trousers,
        Shoes
    };

    struct SkinPoint
    {
        Vec3 position;
        Weights weights;
        int previousAround = 0;
        int nextAround = 0;

        // How far the finished form is relaxed toward its neighbours.
        float relaxing = 0.f;

        // Added to the tone as a share of it: below zero in a crease.
        float shade = 0.f;
    };

    struct Corner
    {
        int point = 0;
        Vec2 surface;
    };

    struct Face
    {
        Array<Corner, 4> corners;
        Part part = Part::Skin;
        Weave weave;

        // The narrow underside of a hem, shaded apart from the cloth above it.
        bool isHem = false;
    };

    // Points in order round a limb, front to right for the torso.
    struct Ring
    {
        int size() const { return points.size(); }

        Vector<int> points;
        float perimeter = 0.f;
        float along = 0.f;
    };

    int addPoint(const Vec3& position, const Weights& weights, float relaxing);
    Ring addRing(const Vector<Vec3>& positions,
                 const Weights& weights,
                 float along,
                 float relaxing = 0.f);
    Ring ringOf(Vector<int> points, float along) const;
    void linkRound(const Ring& ring);

    // `isReversed` when the faces run the other way round.
    void addBand(
        const Ring& from, const Ring& to, int segment, Part part, bool isReversed);
    void joinRings(const Ring& from, const Ring& to, Part part, bool isReversed);
    void closeRing(const Ring& ring,
                   const Vec3& tip,
                   const Weights& weights,
                   Part part,
                   bool isReversed);

    void addTorsoAndHead();
    void addArm(Side side);
    void addThumb(Side side, const Vector<Ring>& handRings);

    // The forefinger, the middle two together, and the little finger.
    void addFingers(Side side, const Ring& knuckles);
    void addLeg(Side side);
    void addCuffMark(FigureBody& body);

    void relax();
    void finish(FigureBody& body);
    static Vec2 marksAt(const Corner& corner, const Weave& faceWeave);
    static void followMarks(MeshData& mesh);

    static Weights only(Joint joint);
    static Weights blend(Joint from, Joint to, float amount);
    static Weights torsoWeights(const Vec3& position);
    static Weights hipWeights(const Vec3& position);

    const FigureLook& look;
    const FigureSkeleton& skeleton;

    Vector<SkinPoint> skin;
    Vector<Face> faces;

    // Of the faces being added.
    Weave weave;

    Ring torsoFoot;
    PerSide<Ring> armOpenings;
    Array<int, 3> crotch;
};
} // namespace MissingFigure
