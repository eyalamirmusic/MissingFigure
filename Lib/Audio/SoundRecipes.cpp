#include "SoundRecipes.h"

#include <cmath>

namespace MissingFigure::Audio
{

namespace
{
LayerDescription
    struckTone(float start, float frequency, float duration, float gain) noexcept
{
    auto layer = LayerDescription {};
    layer.excitation = Excitation::Tone;
    layer.startSeconds = start;
    layer.startFrequency = frequency;
    layer.endFrequency = frequency;
    layer.durationSeconds = duration;
    layer.gain = gain;
    return layer;
}

LayerDescription
    struckNoise(float start, float frequency, float duration, float gain) noexcept
{
    auto layer = struckTone(start, frequency, duration, gain);
    layer.excitation = Excitation::Noise;
    return layer;
}

LayerDescription struckGrit(float start,
                            float frequency,
                            float duration,
                            float gain,
                            float impulseRate) noexcept
{
    auto layer = struckTone(start, frequency, duration, gain);
    layer.excitation = Excitation::Crackle;
    layer.impulseRate = impulseRate;
    return layer;
}

LayerDescription airSwell(float start,
                          float startFrequency,
                          float endFrequency,
                          float duration,
                          float gain) noexcept
{
    auto layer = struckNoise(start, startFrequency, duration, gain);
    layer.contour = Contour::Swell;
    layer.endFrequency = endFrequency;
    return layer;
}

LayerDescription fibreSwell(float start,
                            float startFrequency,
                            float endFrequency,
                            float duration,
                            float gain,
                            float impulseRate) noexcept
{
    auto layer = airSwell(start, startFrequency, endFrequency, duration, gain);
    layer.excitation = Excitation::Crackle;
    layer.impulseRate = impulseRate;
    return layer;
}

LayerDescription frictionSwell(float start,
                               float frequency,
                               float duration,
                               float gain,
                               float impulseRate,
                               float resonance) noexcept
{
    auto layer = airSwell(start, frequency, frequency, duration, gain);
    layer.excitation = Excitation::StickSlip;
    layer.impulseRate = impulseRate;
    layer.resonance = resonance;
    return layer;
}

LayerDescription softened(LayerDescription layer, float attackSeconds) noexcept
{
    layer.attackSeconds = attackSeconds;
    return layer;
}

void addStoneFootstep(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto toe = random.nextBetween(0.070f, 0.095f);

    recipe.add(softened(struckTone(0.0f, 96.0f, 0.07f, 0.35f), 0.002f));
    recipe.add(struckNoise(0.0f, 260.0f, 0.06f, 1.6f));
    recipe.add(struckNoise(0.0f, 1700.0f, 0.035f, 0.7f));
    recipe.add(struckNoise(0.001f, 4200.0f, 0.018f, 0.3f));
    recipe.add(softened(struckNoise(toe, 850.0f, 0.055f, 0.35f), 0.003f));
    recipe.add(struckGrit(toe, 3400.0f, 0.06f, 1.0f, 900.0f));
}

void addPaperFootstep(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto toe = random.nextBetween(0.060f, 0.085f);

    recipe.add(softened(struckTone(0.0f, 130.0f, 0.06f, 0.2f), 0.003f));
    recipe.add(softened(struckNoise(0.0f, 420.0f, 0.06f, 1.0f), 0.002f));
    recipe.add(struckGrit(0.002f, 2800.0f, 0.10f, 1.6f, 1600.0f));
    recipe.add(softened(struckNoise(toe, 1300.0f, 0.07f, 0.25f), 0.006f));
    recipe.add(struckGrit(toe, 3600.0f, 0.08f, 1.0f, 1100.0f));
}

void addLizardFoot(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto claw = 0.0f;
    auto clawGain = 1.0f;

    for (auto index = 0; index < 3; ++index)
    {
        auto pitch = random.nextBetween(0.88f, 1.14f);

        recipe.add(struckNoise(claw, 4800.0f * pitch, 0.009f, clawGain));
        recipe.add(struckTone(claw, 1950.0f * pitch, 0.012f, 0.22f * clawGain));

        claw += random.nextBetween(0.006f, 0.011f);
        clawGain *= random.nextBetween(0.45f, 0.75f);
    }

    recipe.add(softened(struckNoise(0.001f, 650.0f, 0.022f, 0.6f), 0.001f));
}

void addPageRustle(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto fold = random.nextBetween(0.13f, 0.19f);

    recipe.add(fibreSwell(0.0f, 2400.0f, 4600.0f, 0.24f, 1.6f, 2200.0f));
    recipe.add(airSwell(0.0f, 1500.0f, 2600.0f, 0.22f, 0.22f));
    recipe.add(airSwell(fold, 700.0f, 380.0f, 0.14f, 0.5f));
    recipe.add(fibreSwell(fold, 4400.0f, 2800.0f, 0.20f, 1.3f, 1300.0f));
    recipe.add(struckGrit(fold + 0.09f, 3000.0f, 0.10f, 1.0f, 260.0f));
}

void addCrockeryClink(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto rebound = random.nextBetween(0.042f, 0.068f);

    recipe.add(struckNoise(0.0f, 5600.0f, 0.006f, 0.6f));
    recipe.add(struckTone(0.0f, 2310.0f, 0.24f, 0.50f));
    recipe.add(struckTone(0.0f, 3890.0f, 0.16f, 0.32f));
    recipe.add(struckTone(0.0f, 5630.0f, 0.10f, 0.20f));
    recipe.add(struckTone(0.0f, 8240.0f, 0.05f, 0.10f));
    recipe.add(struckNoise(0.0f, 900.0f, 0.02f, 0.5f));
    recipe.add(struckNoise(rebound, 4700.0f, 0.005f, 0.25f));
    recipe.add(struckTone(rebound, 1740.0f, 0.13f, 0.16f));
    recipe.add(struckTone(rebound, 2325.0f, 0.12f, 0.12f));
    recipe.add(struckTone(rebound, 4420.0f, 0.08f, 0.08f));
}

void addCutlery(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto settle = random.nextBetween(0.030f, 0.052f);

    recipe.add(struckNoise(0.0f, 6800.0f, 0.005f, 0.6f));
    recipe.add(struckTone(0.0f, 3120.0f, 0.22f, 0.30f));
    recipe.add(struckTone(0.0f, 4530.0f, 0.18f, 0.30f));
    recipe.add(struckTone(0.0f, 7060.0f, 0.12f, 0.20f));
    recipe.add(struckTone(0.0f, 9480.0f, 0.07f, 0.12f));
    recipe.add(struckNoise(0.0f, 330.0f, 0.04f, 1.0f));
    recipe.add(struckNoise(settle, 6100.0f, 0.004f, 0.35f));
    recipe.add(struckTone(settle, 3190.0f, 0.14f, 0.16f));
    recipe.add(struckTone(settle, 5210.0f, 0.10f, 0.14f));
    recipe.add(struckNoise(settle, 290.0f, 0.035f, 0.6f));
}

void addDoorLatch(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto drop = random.nextBetween(0.075f, 0.105f);

    recipe.add(struckNoise(0.0f, 2600.0f, 0.012f, 0.6f));
    recipe.add(struckTone(0.0f, 1240.0f, 0.03f, 0.16f));
    recipe.add(airSwell(0.02f, 1900.0f, 1400.0f, 0.05f, 0.10f));
    recipe.add(struckNoise(drop, 1500.0f, 0.022f, 1.2f));
    recipe.add(struckTone(drop, 410.0f, 0.055f, 0.30f));
    recipe.add(struckTone(drop, 187.0f, 0.075f, 0.35f));
    recipe.add(struckTone(drop, 2870.0f, 0.045f, 0.10f));
    recipe.add(struckNoise(drop + 0.002f, 240.0f, 0.08f, 1.3f));
}

void addPaperPress(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto contact = random.nextBetween(0.105f, 0.125f);

    recipe.add(airSwell(0.0f, 1300.0f, 420.0f, 0.17f, 0.45f));
    recipe.add(fibreSwell(0.02f, 3000.0f, 1900.0f, 0.15f, 0.9f, 1400.0f));
    recipe.add(softened(struckTone(contact, 112.0f, 0.10f, 0.35f), 0.005f));
    recipe.add(softened(struckNoise(contact, 340.0f, 0.08f, 1.0f), 0.004f));
    recipe.add(struckGrit(contact + 0.02f, 2600.0f, 0.13f, 0.6f, 300.0f));
}

void addPanelCreak(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto slipRate = random.nextBetween(62.0f, 88.0f);
    auto answer = random.nextBetween(0.24f, 0.31f);

    recipe.add(frictionSwell(0.0f, 470.0f, 0.34f, 2.0f, slipRate, 7.0f));
    recipe.add(frictionSwell(0.0f, 1120.0f, 0.32f, 1.6f, slipRate * 1.02f, 9.0f));
    recipe.add(frictionSwell(0.03f, 1930.0f, 0.26f, 0.7f, slipRate * 0.98f, 8.0f));
    recipe.add(frictionSwell(answer, 390.0f, 0.17f, 1.4f, slipRate * 0.7f, 7.0f));
    recipe.add(frictionSwell(answer, 980.0f, 0.15f, 0.9f, slipRate * 0.7f, 9.0f));
    recipe.add(airSwell(0.0f, 700.0f, 500.0f, 0.38f, 0.05f));
}

void addStoneSettle(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto seat = random.nextBetween(0.115f, 0.145f);

    recipe.add(airSwell(0.0f, 520.0f, 340.0f, 0.17f, 0.40f));
    recipe.add(fibreSwell(0.0f, 1500.0f, 900.0f, 0.16f, 1.4f, 700.0f));
    recipe.add(softened(struckTone(seat, 64.0f, 0.17f, 0.55f), 0.002f));
    recipe.add(softened(struckTone(seat, 121.0f, 0.11f, 0.35f), 0.001f));
    recipe.add(struckNoise(seat, 280.0f, 0.09f, 1.6f));
    recipe.add(struckNoise(seat, 1500.0f, 0.025f, 0.6f));
    recipe.add(struckGrit(seat + 0.015f, 2700.0f, 0.14f, 0.9f, 260.0f));
}

void addWingBeat(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto upstroke = random.nextBetween(0.12f, 0.15f);

    recipe.add(airSwell(0.0f, 620.0f, 240.0f, 0.14f, 1.4f));
    recipe.add(airSwell(0.0f, 1700.0f, 900.0f, 0.11f, 0.22f));
    recipe.add(airSwell(upstroke, 700.0f, 1100.0f, 0.10f, 0.35f));
    recipe.add(fibreSwell(0.02f, 3100.0f, 2300.0f, 0.12f, 0.5f, 800.0f));
}

void addInkStroke(SoundRecipe& recipe, RandomSource& random) noexcept
{
    auto length = random.nextBetween(0.22f, 0.30f);

    recipe.add(struckNoise(0.0f, 3300.0f, 0.006f, 0.35f));
    recipe.add(fibreSwell(0.0f, 3600.0f, 4700.0f, length, 1.0f, 3800.0f));
    recipe.add(airSwell(0.0f, 2100.0f, 2700.0f, length, 0.10f));
    recipe.add(frictionSwell(0.01f, 2500.0f, length * 0.9f, 0.35f, 230.0f, 2.5f));
}

void setRecipeLevel(SoundRecipe& recipe, float trim, float nominalPeak) noexcept
{
    recipe.trim = trim;
    recipe.nominalPeak = nominalPeak;
}

void addLayersFor(SoundRecipe& recipe, SoundKind kind, RandomSource& random) noexcept
{
    switch (kind)
    {
        case SoundKind::FootstepStone:
            addStoneFootstep(recipe, random);
            return setRecipeLevel(recipe, 0.354f, 0.22f);

        case SoundKind::FootstepPaper:
            addPaperFootstep(recipe, random);
            return setRecipeLevel(recipe, 0.29f, 0.13f);

        case SoundKind::LizardFoot:
            addLizardFoot(recipe, random);
            return setRecipeLevel(recipe, 0.082f, 0.05f);

        case SoundKind::PageRustle:
            addPageRustle(recipe, random);
            return setRecipeLevel(recipe, 0.15f, 0.09f);

        case SoundKind::CrockeryClink:
            addCrockeryClink(recipe, random);
            return setRecipeLevel(recipe, 0.125f, 0.13f);

        case SoundKind::Cutlery:
            addCutlery(recipe, random);
            return setRecipeLevel(recipe, 0.12f, 0.10f);

        case SoundKind::DoorLatch:
            addDoorLatch(recipe, random);
            return setRecipeLevel(recipe, 0.275f, 0.24f);

        case SoundKind::PaperPress:
            addPaperPress(recipe, random);
            return setRecipeLevel(recipe, 0.25f, 0.12f);

        case SoundKind::PanelCreak:
            addPanelCreak(recipe, random);
            return setRecipeLevel(recipe, 2.95f, 0.10f);

        case SoundKind::StoneSettle:
            addStoneSettle(recipe, random);
            return setRecipeLevel(recipe, 0.31f, 0.30f);

        case SoundKind::WingBeat:
            addWingBeat(recipe, random);
            return setRecipeLevel(recipe, 0.244f, 0.12f);

        case SoundKind::InkStroke:
            addInkStroke(recipe, random);
            return setRecipeLevel(recipe, 0.113f, 0.05f);
    }
}
} // namespace

SoundRecipe
    createSoundRecipe(SoundKind kind, float variation, RandomSource& random) noexcept
{
    auto recipe = SoundRecipe {};
    addLayersFor(recipe, kind, random);

    auto pitch = std::exp2(variation * 0.18f + random.nextBipolar() * 0.04f);
    auto stretch = std::exp2(variation * -0.12f + random.nextBipolar() * 0.06f);

    for (auto index = 0; index < recipe.layerCount; ++index)
    {
        auto& layer = recipe.layers[static_cast<std::size_t>(index)];
        layer.startFrequency *= pitch;
        layer.endFrequency *= pitch;
        layer.startSeconds *= stretch;
        layer.durationSeconds *= stretch;
        layer.gain *= random.nextBetween(0.88f, 1.12f);
    }

    return recipe;
}

} // namespace MissingFigure::Audio
