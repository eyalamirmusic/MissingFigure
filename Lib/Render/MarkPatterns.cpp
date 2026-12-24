#include "MarkPatterns.h"

#include <cmath>
#include <iterator>

namespace MissingFigure
{
using namespace eacp::GPU;

namespace
{
// Units, and the share of black a line is printed with.
constexpr auto narrowestLine = 1.5f;
constexpr auto lineSoftness = 1.2f;
constexpr auto paleLineInk = 0.38f;
constexpr auto darkLineInk = 0.8f;
constexpr auto cutSpacing = 3.6f;

// How a medium spends its darkness; the grain carries what the lines do not.
struct MarkStyle
{
    float hatching = 0.f;
    float crossing = 0.f;
    float grain = 0.f;

    // The least distance between lines, in units.
    float spacing = 2.f;
};

// In the order of Medium; plain stone is drawn as stone, and a woodcut has marks of
// its own.
constexpr MarkStyle markStyles[] = {
    {0.40f, 0.24f, 0.62f, 1.9f}, // Stone
    {0.60f, 0.12f, 0.55f, 1.8f}, // Wood
    {0.24f, 0.10f, 0.45f, 1.8f}, // Skin
    {0.26f, 0.18f, 0.50f, 1.8f}, // Cloth
    {0.42f, 0.40f, 0.90f, 1.8f}, // Scales
    {0.20f, 0.00f, 0.30f, 2.0f}, // Glass
    {0.00f, 0.00f, 0.40f, 2.0f}, // Paper
};

Float styleFor(const Float& medium, float MarkStyle::* field)
{
    auto last = (int) std::size(markStyles) - 1;
    auto result = medium * 0.f + markStyles[last].*field;

    for (auto index = last - 1; index >= 0; --index)
        result =
            select(medium < (float) index + 0.5f, markStyles[index].*field, result);

    return result;
}

// Keeps the marks of one use from echoing those of another.
enum Seed
{
    lineSeed = 11,
    crossLineSeed = 23,
    grainSeed = 37,
    mottleSeed = 53,
    cutSeed = 71,
    bedSeed = 83,
    headSeed = 97,
    blockSeed = 113
};

// The finest pattern, `cells` to the metre, whose cells stay at least `least` units
// wide on the picture. As `finer` reaches 1 the next one, twice as fine, takes over.
struct Octave
{
    Octave(const Float& metresPerUnit, const Float& least)
        : level(floor(log2(1.f / (metresPerUnit * least))))
        , cells(exp2(level))
        , width(1.f / (metresPerUnit * cells))
        , finer(clamp(width / least - 1.f, 0.f, 1.f))
    {
    }

    Octave(const Float& metresPerUnit, float least)
        : Octave(metresPerUnit, metresPerUnit * 0.f + least)
    {
    }

    Float level;
    Float cells;
    Float width;
    Float finer;
};

Float2 noiseAlong(const Float& place, const Int& line, const Int& seed)
{
    auto corner = floor(place);
    auto x = toInt(corner);
    return mix(hashLattice(x, line, seed),
               hashLattice(x + 1, line, seed),
               eased(place - corner))
               * 2.f
           - 1.f;
}

// The lines nearest a fragment. The even ones are the lines of the octave before;
// the odd ones come in between them as the surface nears.
struct NearestLines
{
    NearestLines(const MarkPlace& place, const Octave& octave)
        : across(place.coordinates.y() * octave.cells)
        , even(floor(across * 0.5f + 0.5f) * 2.f)
        , odd(floor(across * 0.5f) * 2.f + 1.f)
        , keyScale(exp2(12.f - octave.level))
    {
    }

    // The line's place in 4096ths of a metre: the same in every octave it is in.
    Int keyOf(const Float& line) const
    {
        return toInt(floor(line * keyScale + 0.5f));
    }

    Float across;
    Float even;
    Float odd;
    Float keyScale;
};

// A line's darkness `distance` from its middle. Integrates to `width`.
Float lineProfile(const Float& distance, const Float& width)
{
    return clamp((width * 0.5f - distance) / lineSoftness + 0.5f, 0.f, 1.f);
}

// Drawn lines, each printed with up to `lineInk` of black, that take `amount` of the
// light on average: up to half of `lineInk`. `pressure` is noise about zero, -1 to 1.
Float hatching(const MarkPlace& place,
               const Float& amount,
               const Float& lineInk,
               const Float& spacing,
               const Float& pressure,
               int seed)
{
    auto octave = Octave {place.acrossRate, spacing};
    auto run = Octave {place.alongRate, 18.f};
    auto lines = NearestLines {place, octave};

    // Ink per pair of lines. A line too thin to draw is a paler one instead.
    auto wanted = amount * spacing * 2.f;
    auto width = max(wanted / lineInk, narrowestLine);
    auto strength = wanted / width;

    // How unevenly it is pressed: no harder than black, so that the average holds.
    auto give = min(1.f / max(strength, 0.01f) - 1.f, 0.95f);

    auto inkOf = [&](const Float& line)
    {
        auto key = lines.keyOf(line);
        auto at = place.coordinates.x() * run.cells;
        auto level = toInt(run.level);
        auto hand = mix(noiseAlong(at, key, level + seed * 64),
                        noiseAlong(at * 2.f, key, level + 1 + seed * 64),
                        run.finer);

        // Longer strokes that start, lean and give out each in its own place.
        auto reach = mix(noiseAlong(at * 0.25f, key, level - 2 + seed * 64),
                         noiseAlong(at * 0.5f, key, level - 1 + seed * 64),
                         run.finer);
        auto stroke = clamp(reach.x() * 2.f, -1.f, 1.f);
        auto waver = hand.y() * 0.5f + reach.y() * 0.6f;

        auto distance = abs((lines.across - line) * octave.width - waver);
        auto weight =
            1.f + (pressure * 0.38f + hand.y() * 0.28f + stroke * 0.34f) * give;
        return lineProfile(distance, width * (1.f + hand.x() * 0.3f)) * weight;
    };

    return strength * (inkOf(lines.even) + inkOf(lines.odd) * octave.finer);
}

// Metres: the grooves between blocks, worn at their lips, and the blocks.
constexpr auto jointWidth = 0.024f;
constexpr auto courseHeight = 0.3f;
constexpr auto blockLength = 0.76f;

// Across a face; anything narrower is cut from one stone.
constexpr auto leastJointedBreadth = 0.65f;
constexpr auto jointedBreadth = 1.f;

struct Masonry
{
    // The light the joints take here, and on average.
    Float joints;
    Float average;

    // How this block differs from the others, -1 to 1.
    Float block;
};

// Courses along the marks, each block starting near the middle of the one below.
Masonry
    masonryAt(const MarkPlace& place, const Float& breadth, const Float& strength)
{
    // Thinner than a line can be drawn, a joint is gone, not a paler line.
    auto isDrawn = [](const Float& units)
    { return smoothstep(narrowestLine, narrowestLine * 1.4f, units); };
    auto widthOf = [](const Float& units)
    { return min(units, narrowestLine + (units - narrowestLine) * 0.3f); };

    auto bedUnits = jointWidth / place.acrossRate;
    auto headUnits = jointWidth / place.alongRate;
    auto bedShown = isDrawn(bedUnits);
    auto headShown = isDrawn(headUnits) * bedShown;
    auto bedWidth = max(widthOf(bedUnits), narrowestLine);
    auto headWidth = max(widthOf(headUnits), narrowestLine);

    auto along = place.coordinates.x();
    auto courses = place.coordinates.y() / courseHeight;

    auto bed = floor(courses + 0.5f);
    auto worn = noiseAlong(along * 2.3f, toInt(bed), toInt(along * 0.f) + bedSeed);
    auto bedDistance =
        abs((courses - bed) * courseHeight + worn.x() * 0.007f) / place.acrossRate;
    auto bedLeft = clamp(worn.y() * 1.5f + 0.5f, 0.f, 1.f);

    auto course = floor(courses);
    auto row = toInt(course);
    auto shift = hashLattice(row, row, row * 0 + blockSeed).x() * 0.24f
                 + (course - floor(course * 0.5f) * 2.f) * 0.5f;
    auto blocks = along / blockLength + shift;
    auto head = floor(blocks + 0.5f);
    auto cut = hashLattice(toInt(head), row, row * 0 + headSeed);
    auto fromHead = blocks - head - (cut.x() - 0.5f) * 0.2f;
    auto headDistance = abs(fromHead) * blockLength / place.alongRate;

    auto block = toInt(select(fromHead > 0.f, head, head - 1.f));
    auto shade = hashLattice(block, row, row * 0 + blockSeed + 1).x() * 2.f - 1.f;

    auto shown = strength * smoothstep(leastJointedBreadth, jointedBreadth, breadth);
    auto bedInk = lineProfile(bedDistance, bedWidth) * bedLeft * bedShown;
    auto headInk = lineProfile(headDistance, headWidth) * cut.y() * headShown;

    // Half of either kind is worn away.
    auto average = (bedShown * bedWidth * place.acrossRate / courseHeight
                    + headShown * headWidth * place.alongRate / blockLength)
                   * 0.5f;

    return {(bedInk + headInk) * shown, average * shown, shade * headShown};
}
} // namespace

MarkPlace::MarkPlace(const Float2& coordinatesToUse,
                     const Float2& turnXToUse,
                     const Float2& turnYToUse)
    : coordinates(coordinatesToUse)
    , turnX(turnXToUse)
    , turnY(turnYToUse)
    , alongRate(clamp(length(float2(turnX.x(), turnY.x())), 1.e-5f, 1.e2f))
    , acrossRate(clamp(length(float2(turnX.y(), turnY.y())), 1.e-5f, 1.e2f))
{
}

MarkPlace MarkPlace::turned(float radians) const
{
    auto turn =
        [cosine = std::cos(radians), sine = std::sin(radians)](const Float2& value)
    {
        return float2(value.x() * cosine + value.y() * sine,
                      value.y() * cosine - value.x() * sine);
    };

    return {turn(coordinates), turn(turnX), turn(turnY)};
}

// Zero on average, fine and fixed to the surface; two independent fields.
static Float2 grainAt(const MarkPlace& place, float cellWidth, int seed)
{
    auto x = Octave {place.alongRate, cellWidth};
    auto y = Octave {place.acrossRate, cellWidth};
    auto levelX = toInt(x.level);
    auto levelY = toInt(y.level);

    auto fieldAt = [&](int finerX, int finerY)
    {
        auto at = float2(place.coordinates.x() * x.cells * (float) (1 + finerX),
                         place.coordinates.y() * y.cells * (float) (1 + finerY));
        return latticeNoise(
            at, (levelX + finerX) * 64 + (levelY + finerY) * 4096 + seed);
    };

    auto w00 = (1.f - x.finer) * (1.f - y.finer);
    auto w10 = x.finer * (1.f - y.finer);
    auto w01 = (1.f - x.finer) * y.finer;
    auto w11 = x.finer * y.finer;

    auto sum = fieldAt(0, 0) * w00 + fieldAt(1, 0) * w10 + fieldAt(0, 1) * w01
               + fieldAt(1, 1) * w11;

    // Blended octaves cancel each other; this gives them their contrast back.
    return sum / sqrt(w00 * w00 + w10 * w10 + w01 * w01 + w11 * w11);
}

Float lithographMarks(const MarkPlace& place,
                      const Float& medium,
                      const Float& breadth,
                      const Float& tone)
{
    // Too few lines fit across a narrow face to read as anything but a lattice.
    auto across = breadth / max(place.alongRate, place.acrossRate);
    auto roomForLines = smoothstep(9.f, 40.f, across);
    auto roomForCrossing = smoothstep(18.f, 80.f, across);

    auto drawnAs = select(medium > mediumsFrom(Medium::PlainStone), 0.f, medium);
    auto hatchShare = styleFor(drawnAs, &MarkStyle::hatching);
    auto crossShare = styleFor(drawnAs, &MarkStyle::crossing);
    auto roughness = styleFor(drawnAs, &MarkStyle::grain);
    auto spacing = styleFor(drawnAs, &MarkStyle::spacing);

    // Layers of ink over one another, whose light multiplies to the tone.
    auto shade = max(tone, 0.004f);

    auto isStone = select(medium < 0.5f, 1.f, 0.f);
    auto masonry = masonryAt(
        place, breadth, isStone * mix(0.2f, 0.5f, smoothstep(0.9f, 0.4f, shade)));
    auto jointShare = min(1.f, (1.f - shade) * 0.5f / max(masonry.average, 1.e-4f));
    auto joints = masonry.joints * jointShare;
    auto throughJoints = 1.f - masonry.average * jointShare;

    // Lines are palest in the light, and sink into a black that is nearly solid.
    auto lineInk = mix(paleLineInk, darkLineInk, smoothstep(0.7f, 0.25f, shade))
                   * mix(0.25f, 1.f, smoothstep(0.08f, 0.4f, shade));
    auto most = 1.f - 0.5f * lineInk;

    // Pale planes are mostly grain; the hand works the lines up in the shade.
    auto worked = hatchShare * mix(0.4f, 1.f, smoothstep(0.85f, 0.5f, shade))
                  * mix(0.12f, 1.f, roomForLines);
    auto crossed = smoothstep(0.6f, 0.25f, shade) * roomForCrossing;
    auto throughLines = max(pow(shade, worked), most);
    auto throughCrossing = max(mix(1.f, pow(shade, crossShare), crossed), most);
    auto throughGrain =
        min(shade / (throughLines * throughCrossing * throughJoints), 1.f);

    auto fine = grainAt(place, 0.8f, grainSeed);
    auto mottle = grainAt(place, 7.f, mottleSeed);

    // The tooth of the stone breaks the lines up, and the hand leans unevenly.
    auto pressure = clamp(fine.y() * 1.2f + mottle.y() * 0.6f, -1.f, 1.f);

    auto lines =
        hatching(place, 1.f - throughLines, lineInk, spacing, pressure, lineSeed);
    auto crossing = hatching(place.turned(1.02f),
                             1.f - throughCrossing,
                             lineInk,
                             spacing * 1.15f,
                             tone * 0.f,
                             crossLineSeed);

    auto specks = clamp(fine.x() * 1.8f + mottle.x() * 0.15f, -1.f, 1.f);
    auto depth = min(throughGrain, 1.f - throughGrain) * roughness
                 * mix(0.6f, 1.f, roomForLines);
    auto blockDepth = min(throughGrain * 0.024f, (1.f - throughGrain) * 0.3f)
                      * isStone
                      * smoothstep(leastJointedBreadth, jointedBreadth, breadth);
    auto grain = throughGrain + specks * depth + masonry.block * blockDepth;

    return (1.f - lines) * (1.f - crossing) * (1.f - joints) * grain;
}

Float woodcutMarks(const MarkPlace& place, const Float& tone)
{
    auto octave = Octave {place.acrossRate, cutSpacing};
    auto run = Octave {place.alongRate, 34.f};
    auto lines = NearestLines {place, octave};

    // Paper per pair of cuts, and how far they can taper before they would meet.
    auto wanted = tone * cutSpacing * 2.f;
    auto taper = clamp((1.f / max(tone, 0.01f) - 1.f) * 2.f, 0.f, 1.f);

    auto cutAt = [&](const Float& line, const Float& width)
    {
        auto key = lines.keyOf(line);
        auto level = toInt(run.level);

        // Pointed at both ends; averages 1.
        auto strokeAt = [&](int finer)
        {
            auto start = hashLattice(key, level + finer, level * 0 + cutSeed).x();
            auto along = fract(
                place.coordinates.x() * run.cells * (float) (1 + finer) + start);
            return along * (1.f - along) * 6.f;
        };

        auto stroke = mix(strokeAt(0), strokeAt(1), run.finer);
        auto carved = width * mix(1.f, stroke, taper);
        auto drawn = max(carved, narrowestLine);
        auto distance = abs(lines.across - line) * octave.width;
        return lineProfile(distance, drawn) * (carved / drawn);
    };

    return clamp(cutAt(lines.even, wanted) + cutAt(lines.odd, wanted * octave.finer),
                 0.f,
                 1.f);
}
} // namespace MissingFigure
