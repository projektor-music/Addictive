/*
  ==============================================================================

    EqVisualizerComponent.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EqVisualizerComponent.h"

#include "Core/Managers/FontManager.h"
#include "Core/Parameters/EffectParameterSpecs.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr int pointCount = 160;
    constexpr float dotRadius = 6.0f;

    /** The rate the curve is evaluated at; the shape barely moves between common rates below 20 kHz. */
    constexpr double displaySampleRate = 48000.0;

    /** Table rows after the 24 band rows. */
    constexpr int gainScaleRow = 3 * EffectConfigs::eqBandCount + 1;

    float baseValueOf(const int slot, EffectUiContext& context, const int index)
    {
        if (auto* value = context.parameters.getRawParameterPointer(EffectParameterSpecs::parameterId(slot, index)))
            return value->load();

        return 0.0f;
    }

    float xFor(const juce::Rectangle<float> area, const double hz)
    {
        const double proportion = std::log(juce::jlimit(EqVisualizerComponent::minHz, EqVisualizerComponent::maxHz, hz)
                                           / EqVisualizerComponent::minHz)
                                  / std::log(EqVisualizerComponent::maxHz / EqVisualizerComponent::minHz);
        return area.getX() + (float) proportion * area.getWidth();
    }

    float yFor(const juce::Rectangle<float> area, const double db)
    {
        const auto range = (float) EqVisualizerComponent::rangeDb;
        return juce::jmap((float) juce::jlimit(-EqVisualizerComponent::rangeDb, EqVisualizerComponent::rangeDb, db),
                          range, -range, area.getY(), area.getBottom());
    }

    /** yFor() without the clamp to the frame, so a curve leaves the area instead of riding its edge. */
    float curveYFor(const juce::Rectangle<float> area, const double db)
    {
        const auto range = (float) EqVisualizerComponent::rangeDb;
        const double limit = 4.0 * EqVisualizerComponent::rangeDb;
        return juce::jmap((float) juce::jlimit(-limit, limit, db), range, -range, area.getY(), area.getBottom());
    }
}

bool EqVisualizerComponent::hasGain(const EqBandType type) noexcept
{
    return type == EqBandType::Bell || type == EqBandType::LowShelf || type == EqBandType::HighShelf || type == EqBandType::TiltShelf;
}

bool EqVisualizerComponent::isBandEnabled(const int slot, EffectUiContext& context, const int band)
{
    return context.patch.getEqBand(slot, band, EffectConfigs::eqBandEnabledLane) != 0;
}

EqBand::Settings EqVisualizerComponent::bandSettings(const int slot, EffectUiContext& context, const int band)
{
    EqBand::Settings settings;
    settings.type = (EqBandType) juce::jlimit(0, (int) EqBandType::TiltShelf,
                                              context.patch.getEqBand(slot, band, EffectConfigs::eqBandTypeLane));
    settings.slope = (EqSlope) juce::jlimit(0, (int) EqSlope::Slope48, context.patch.getEqBand(slot, band, EffectConfigs::eqBandSlopeLane));
    settings.frequency = baseValueOf(slot, context, 3 * band);
    settings.gainDb = hasGain(settings.type)
                          ? (double) baseValueOf(slot, context, 3 * band + 1) * (double) baseValueOf(slot, context, gainScaleRow) / 100.0
                          : 0.0;
    settings.q = baseValueOf(slot, context, 3 * band + 2);
    return settings;
}

juce::Point<float> EqVisualizerComponent::dotCentre(const juce::Rectangle<float> area, const int slot, EffectUiContext& context,
                                                    const int band)
{
    const auto type = (EqBandType) context.patch.getEqBand(slot, band, EffectConfigs::eqBandTypeLane);
    const double db = hasGain(type) ? (double) baseValueOf(slot, context, 3 * band + 1) : 0.0;

    return { xFor(area, baseValueOf(slot, context, 3 * band)), yFor(area, db) };
}

void EqVisualizerComponent::paintCurve(juce::Graphics& g, const juce::Rectangle<float> area, const int slot, EffectUiContext& context,
                                       const juce::Colour trace, const juce::Colour grid, const juce::Colour text,
                                       const int highlightedBand, const bool showDots)
{
    g.setColour(grid.withMultipliedAlpha(0.5f));

    for (const double hz : { 100.0, 1000.0, 10000.0 })
        g.drawVerticalLine(juce::roundToInt(xFor(area, hz)), area.getY(), area.getBottom());

    for (const double db : { -12.0, 12.0 })
        g.drawHorizontalLine(juce::roundToInt(yFor(area, db)), area.getX(), area.getRight());

    g.setColour(grid);
    g.drawHorizontalLine(juce::roundToInt(yFor(area, 0.0)), area.getX(), area.getRight());

    std::array<EqBand::Settings, EffectConfigs::eqBandCount> settings;
    std::array<bool, EffectConfigs::eqBandCount> enabled {};

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        enabled[(size_t) band] = isBandEnabled(slot, context, band);

        if (enabled[(size_t) band])
            settings[(size_t) band] = bandSettings(slot, context, band);
    }

    juce::Path path;

    for (int point = 0; point < pointCount; ++point)
    {
        const double proportion = (double) point / (double) (pointCount - 1);
        const double hz = minHz * std::pow(maxHz / minHz, proportion);
        double db = 0.0;

        for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
            if (enabled[(size_t) band])
                db += EqBand::magnitudeDb(settings[(size_t) band], displaySampleRate, hz);

        const juce::Point<float> p(area.getX() + (float) proportion * area.getWidth(), curveYFor(area, db));

        if (point == 0)
            path.startNewSubPath(p);
        else
            path.lineTo(p);
    }

    {
        // The curve may run past the frame, so the stroke is cut at its edge.
        const juce::Graphics::ScopedSaveState state(g);
        g.reduceClipRegion(area.toNearestInt());
        g.setColour(trace);
        g.strokePath(path, juce::PathStrokeType(1.5f));
    }

    if (! showDots)
        return;

    g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(9.0f));

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        if (! enabled[(size_t) band])
            continue;

        const auto centre = dotCentre(area, slot, context, band);
        const float radius = band == highlightedBand ? dotRadius + 2.0f : dotRadius;
        const auto dot = juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre);

        g.setColour(band == highlightedBand ? trace : trace.withMultipliedAlpha(0.6f));
        g.fillEllipse(dot);
        g.setColour(text);
        g.drawText(juce::String(band + 1), dot, juce::Justification::centred, false);
    }
}

void EqVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    paintCurve(g, area, slot, context, traceColour(), gridColour(), textColour(), -1, false);
}
