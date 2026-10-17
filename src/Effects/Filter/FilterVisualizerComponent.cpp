/*
  ==============================================================================

    FilterVisualizerComponent.cpp
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "FilterVisualizerComponent.h"

#include "Effects/Filter/FilterEffect.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double minHz = 20.0, maxHz = 20000.0;
    constexpr double minDb = -36.0, maxDb = 24.0;
    constexpr int pointCount = 128;

    /** The rate the curve is evaluated at; the shape barely moves between common rates below 20 kHz. */
    constexpr double displaySampleRate = 48000.0;

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Cutoff, Resonance, Drive, KeyTrack, Spread, PeakGain };
}

void FilterVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    const auto dbToY = [area](const double db)
    {
        return juce::jmap((float) juce::jlimit(minDb, maxDb, db), (float) maxDb, (float) minDb, area.getY(), area.getBottom());
    };

    g.setColour(gridColour());
    g.drawHorizontalLine(juce::roundToInt(dbToY(0.0)), area.getX(), area.getRight());

    const auto type = (FilterType) juce::jlimit(0, (int) FilterType::Peak, context.patch.getMode(slot));
    const auto slope = (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope24, context.patch.getOption(slot));
    const float resonance = baseValue(Resonance);
    const double gainDb = type == FilterType::Peak ? FilterEffect::stageGainDb(slope, baseValue(PeakGain)) : 0.0;
    const double cutoff = baseValue(Cutoff);
    const double spread = baseValue(Spread);

    const auto drawCurve = [&](const double curveCutoff)
    {
        juce::Path path;

        for (int point = 0; point < pointCount; ++point)
        {
            const double proportion = (double) point / (double) (pointCount - 1);
            const double hz = minHz * std::pow(maxHz / minHz, proportion);
            double db = 0.0;

            for (int stage = 0; stage < FilterEffect::stageCount(slope); ++stage)
            {
                const auto [response, q] = FilterEffect::stageSetup(type, slope, stage, resonance);
                db += SvfCore::magnitudeDb(response, curveCutoff, q, gainDb, displaySampleRate, hz);
            }

            const juce::Point<float> p(area.getX() + (float) proportion * area.getWidth(), dbToY(db));

            if (point == 0)
                path.startNewSubPath(p);
            else
                path.lineTo(p);
        }

        g.strokePath(path, juce::PathStrokeType(1.5f));
    };

    g.setColour(traceColour());

    // Spread splits the channels around the cutoff, so it draws one curve per channel.
    if (juce::exactlyEqual(spread, 0.0))
    {
        drawCurve(cutoff);
    }
    else
    {
        drawCurve(cutoff * std::exp2(-spread / 24.0));
        g.setColour(traceColour().withMultipliedAlpha(0.6f));
        drawCurve(cutoff * std::exp2(spread / 24.0));
    }
}
