/*
  ==============================================================================

    ReverbVisualizerComponent.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbVisualizerComponent.h"

#include "Effects/Reverb/ReverbEffect.h"
#include "Effects/Reverb/ReverbVoicings.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr float earlySpanMs = 200.0f;
    constexpr float earlyShare = 1.0f / 3.0f;
    constexpr float floorDb = -60.0f;
    constexpr int pointCount = 96;
}

void ReverbVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    std::array<float, 20> values {};

    for (size_t index = 0; index < values.size(); ++index)
        values[index] = baseValue((int) index);

    const auto mode = (ReverbMode) juce::jlimit(0, (int) ReverbMode::Reverse, context.patch.getMode(slot));
    const auto settings = ReverbEffect::settingsFrom(mode, context.patch.getOption(slot), values);

    // Gated and Reverse have no reflections or tail curve: their taps' gains across the length are the picture.
    if (settings.mode == ReverbMode::Gated || settings.mode == ReverbMode::Reverse)
    {
        const auto& voicing = ReverbVoicings::tapVoicing(settings.mode, settings.tonality);
        float loudest = 1.0e-6f;

        for (int tap = 0; tap < ReverbCore::tapCount; ++tap)
            loudest = juce::jmax(loudest, ReverbVoicings::tapEnvelope(voicing, tap, ReverbCore::tapCount));

        const float barWidth = area.getWidth() / (float) ReverbCore::tapCount;
        g.setColour(traceColour());

        for (int tap = 0; tap < ReverbCore::tapCount; ++tap)
        {
            const float height = ReverbVoicings::tapEnvelope(voicing, tap, ReverbCore::tapCount) / loudest * area.getHeight();
            g.fillRect(juce::Rectangle<float>(area.getX() + (float) tap * barWidth, area.getBottom() - height,
                                              juce::jmax(1.0f, barWidth - 1.0f), height));
        }

        return;
    }

    auto tailArea = area;
    const auto earlyArea = tailArea.removeFromLeft(area.getWidth() * earlyShare);

    g.setColour(gridColour());
    g.drawVerticalLine(juce::roundToInt(tailArea.getX()), area.getY(), area.getBottom());
    g.setColour(traceColour());

    // Both channels' reflections, each behind the pre-delay, height by gain.
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int tap = 0; tap < ReverbCore::maxErTaps; ++tap)
        {
            const auto [timeMs, gain] = ReverbCore::erTap(settings, channel, tap);
            const float at = settings.preDelayMs + timeMs;

            if (juce::exactlyEqual(gain, 0.0f) || at > earlySpanMs)
                continue;

            const float x = earlyArea.getX() + at / earlySpanMs * earlyArea.getWidth();
            const float height = std::abs(gain) * earlyArea.getHeight();
            g.drawVerticalLine(juce::roundToInt(x), earlyArea.getBottom() - height, earlyArea.getBottom());
        }
    }

    const double span = 1.5 * (double) settings.decayMs / 1000.0;
    juce::Path path;

    for (int point = 0; point < pointCount; ++point)
    {
        const float proportion = (float) point / (float) (pointCount - 1);
        const float db = juce::jmax(floorDb, juce::Decibels::gainToDecibels(ReverbCore::tailLevel(settings, proportion * span), floorDb));
        const juce::Point<float> p(tailArea.getX() + proportion * tailArea.getWidth(),
                                   juce::jmap(db, 0.0f, floorDb, tailArea.getY(), tailArea.getBottom()));

        if (point == 0)
            path.startNewSubPath(p);
        else
            path.lineTo(p);
    }

    g.strokePath(path, juce::PathStrokeType(1.5f));
}
