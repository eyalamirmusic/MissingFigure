#include "ToneFlicker.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace MissingFigure
{
ToneFlicker::Measured::Measured(const View& view)
    : camera(view.camera)
    , width(view.value.width())
    , height(view.value.height())
{
    assert(view.marks.width() == width && view.marks.height() == height);
    assert(view.depth.width() == width && view.depth.height() == height);

    sums.resize((width + 1) * (height + 1), 0.0);

    for (auto y = 0; y < height; ++y)
    {
        auto row = 0.0;

        for (auto x = 0; x < width; ++x)
        {
            row += (double) view.marks.at(x, y).r - (double) view.value.at(x, y).r;
            sums[(y + 1) * (width + 1) + x + 1] =
                sums[y * (width + 1) + x + 1] + row;

            auto seen = view.depth.at(x, y);
            distances.add(seen.b > 0.5f ? 0.f : std::round(seen.r * 255.f) + seen.g);
        }
    }
}

float ToneFlicker::Measured::errorAround(const Vec2& place, int cell) const
{
    auto left = place.x - (float) cell * 0.5f;
    auto top = place.y - (float) cell * 0.5f;
    auto x = (int) std::floor(left);
    auto y = (int) std::floor(top);

    auto sumAt = [&](int atX, int atY)
    {
        auto lowX = std::clamp(atX, 0, width - cell);
        auto lowY = std::clamp(atY, 0, height - cell);
        auto at = [&](int cornerX, int cornerY)
        { return sums[cornerY * (width + 1) + cornerX]; };

        return at(lowX + cell, lowY + cell) - at(lowX, lowY + cell)
               - at(lowX + cell, lowY) + at(lowX, lowY);
    };

    auto partX = (double) (left - (float) x);
    auto partY = (double) (top - (float) y);
    auto upper = std::lerp(sumAt(x, y), sumAt(x + 1, y), partX);
    auto lower = std::lerp(sumAt(x, y + 1), sumAt(x + 1, y + 1), partX);
    return (float) (std::lerp(upper, lower, partY) / (double) (cell * cell));
}

float ToneFlicker::Measured::distanceAt(const Vec2& place) const
{
    auto x = std::clamp((int) place.x, 0, width - 1);
    auto y = std::clamp((int) place.y, 0, height - 1);
    return distances[y * width + x];
}

bool ToneFlicker::Measured::isOneSurface(const Vec2& place, int cell) const
{
    auto reach = (float) cell * 0.5f + 1.f;
    auto own = distanceAt(place);

    if (own <= 0.f || place.x < reach || place.y < reach
        || place.x > (float) width - reach || place.y > (float) height - reach)
        return false;

    // One over the distance runs straight across a plane, however steeply seen.
    auto isFlat = [&](const Vec2& offset)
    {
        auto before = distanceAt(place - offset);
        auto after = distanceAt(place + offset);
        return before > 0.f && after > 0.f
               && std::abs(own / before + own / after - 2.f) < 0.006f;
    };

    return isFlat({reach, reach}) && isFlat({reach, -reach}) && isFlat({reach, 0.f})
           && isFlat({0.f, reach});
}

Vec3 ToneFlicker::Measured::pointAt(const Vec2& place) const
{
    auto clip = Vec2 {place.x * 2.f / (float) width - 1.f,
                      1.f - place.y * 2.f / (float) height};
    return camera.pointAt(clip, distanceAt(place), (float) width / (float) height);
}

Vec3 ToneFlicker::Measured::placeOf(const Vec3& point) const
{
    auto perPixel = std::tan(camera.verticalFov * 0.5f) * 2.f / (float) height;
    auto local = camera.frame.pointToLocal(point);
    auto distance = std::max(-local.z, 1.e-3f);
    return {local.x / (distance * perPixel) + (float) width * 0.5f,
            (float) height * 0.5f
                - (local.y / distance - camera.middleRise()) / perPixel,
            distance};
}

ToneFlicker::ToneFlicker(int cellSize)
    : cell(cellSize)
{
}

void ToneFlicker::addFrame(const View& view)
{
    auto current = Measured {view};

    if (previous)
    {
        for (auto y = cell; y < current.height - cell; y += cell)
            for (auto x = cell; x < current.width - cell; x += cell)
            {
                auto from = Vec2 {(float) x + 0.5f, (float) y + 0.5f};

                if (!previous->isOneSurface(from, cell))
                    continue;

                auto place = current.placeOf(previous->pointAt(from));
                auto to = Vec2 {place.x, place.y};
                auto isSame =
                    current.isOneSurface(to, cell)
                    && std::abs(current.distanceAt(to) - place.z) < place.z * 0.01f;

                if (isSame)
                    changes.add(std::abs(current.errorAround(to, cell)
                                         - previous->errorAround(from, cell)));
            }
    }

    previous = std::move(current);
}

double ToneFlicker::mean() const
{
    auto sum = 0.0;

    for (auto change: changes)
        sum += change;

    return changes.empty() ? 0.0 : sum / (double) changes.size();
}

double ToneFlicker::percentile(double share) const
{
    if (changes.empty())
        return 0.0;

    auto sorted = changes;
    std::sort(sorted.begin(), sorted.end());
    return sorted[(int) ((double) (sorted.size() - 1) * share)];
}
} // namespace MissingFigure
