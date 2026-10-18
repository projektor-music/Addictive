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

    /** How far past the frame a curve may run before it is clamped, so it leaves the area instead of riding its edge. */
    constexpr double overshootDb = 120.0;

    /** The rate the curve is evaluated at; the shape barely moves between common rates below 20 kHz. */
    constexpr double displaySampleRate = 48000.0;

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Cutoff, Resonance, Drive, KeyTrack, Spread, PeakGain, Mix };
}

void FilterVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    const auto dbToY = [area](const double db)
    {
        return juce::jmap((float) juce::jlimit(minDb - overshootDb, maxDb + overshootDb, db), (float) maxDb, (float) minDb, area.getY(), area.getBottom());
    };

    g.setColour(gridColour());
    g.drawHorizontalLine(juce::roundToInt(dbToY(0.0)), area.getX(), area.getRight());

    const auto type = (FilterType) juce::jlimit(0, (int) FilterType::Peak, context.patch.getMode(slot));
    const auto slope = FilterEffect::effectiveSlope(type, (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope48, context.patch.getOption(slot)));
    const float resonance = baseValue(Resonance);
    const float peakGainDb = baseValue(PeakGain);
    const float driveDb = baseValue(Drive);
    const float mixPercent = baseValue(Mix);
    const double cutoff = baseValue(Cutoff);
    const double spread = baseValue(Spread);

    const auto drawCurve = [&](const double curveCutoff)
    {
        juce::Path path;

        for (int point = 0; point < pointCount; ++point)
        {
            const double proportion = (double) point / (double) (pointCount - 1);
            const double hz = minHz * std::pow(maxHz / minHz, proportion);
            const double db = FilterEffect::displayResponseDb(type, slope, curveCutoff, resonance, peakGainDb, driveDb,
                                                              mixPercent, displaySampleRate, hz);

            const juce::Point<float> p(area.getX() + (float) proportion * area.getWidth(), dbToY(db));

            if (point == 0)
                path.startNewSubPath(p);
            else
                path.lineTo(p);
        }

        g.strokePath(path, juce::PathStrokeType(1.5f));
    };

    // The curve may run past the frame, so the stroke is cut at its edge.
    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(area.toNearestInt());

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
