#pragma once

#include <BirdForm/BirdModel.h>
#include <Core/Frame.h>

namespace MissingFigure
{
// A smooth line through points in the air, measured in metres along it.
class FlockWay
{
public:
    explicit FlockWay(const Vector<Vec3>& through);

    float length() const { return (float) (places.size() - 1) * spacing; }
    Vec3 at(float along) const;
    Vec3 directionAt(float along) const;
    float nearestTo(const Vec3& place) const;

private:
    static constexpr auto spacing = 1.f;

    Vector<Vec3> places;
};

// Birds that show someone the way by keeping ahead of them on it. They hold their
// place, beating their wings, for whoever is slow, and never turn back.
class LeadingFlock
{
public:
    LeadingFlock(const BirdLook& look, const Vector<Vec3>& through);

    // `limit` is how far along they go at most. Unwanted, they dwindle, and are at
    // the start of the way when next they come.
    void step(const Vec3& follower, bool isWanted, float limit, float seconds);

    const FlockWay& way() const { return line; }
    float metresAlong() const { return now.along; }

    // In the world. They keep clear of these places.
    void bend(float blend, const Vector<Vec3>& places, MeshData& mesh);

private:
    struct Moment
    {
        float along = 0.f;
        float share = 0.f;
        float seconds = 0.f;
        float effort = 0.5f;
    };

    FlockWay line;
    BirdModel model;
    MeshData bird;
    float speed = 0.f;
    Moment before;
    Moment now;
};
} // namespace MissingFigure
