#pragma once

#include <Core/CameraView.h>

#include <eacp/GPU/GPU.h>

#include <optional>

namespace MissingFigure
{
// How unsteadily the marks stand for the value while the camera moves through a scene
// that does not. Tones are 0 to 1.
class ToneFlicker
{
public:
    // One moment, seen through three of ScenePass; all the same size.
    struct View
    {
        CameraView camera;
        eacp::Graphics::Image value;
        eacp::Graphics::Image marks;
        eacp::Graphics::Image depth;
    };

    // Marks are judged by their average over squares of this many pixels a side.
    explicit ToneFlicker(int cellSize = 8);

    void addFrame(const View& view);

    // How far a square's error moves from one frame to the next. Squares are followed
    // over the surface they lie on, so marks that travel with it cost nothing.
    double mean() const;
    double percentile(double share) const;

private:
    // The error of the marks, summed from the top left, and the metres to the eye.
    struct Measured
    {
        explicit Measured(const View& view);

        // Around any place on the picture, between pixels too.
        float errorAround(const Vec2& place, int cell) const;

        // 0 on bare paper.
        float distanceAt(const Vec2& place) const;
        bool isOneSurface(const Vec2& place, int cell) const;

        Vec3 pointAt(const Vec2& place) const;

        // Pixels in x and y, and the distance.
        Vec3 placeOf(const Vec3& point) const;

        CameraView camera;
        int width = 0;
        int height = 0;
        Vector<double> sums;
        Vector<float> distances;
    };

    int cell = 8;
    std::optional<Measured> previous;
    Vector<float> changes;
};
} // namespace MissingFigure
