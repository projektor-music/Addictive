/*
  ==============================================================================

    ReverbVisualizerComponent.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbVisualizerComponent.h"

#include "Effects/Reverb/ReverbEffect.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr float axisMaxMs = 30000.0f;
    constexpr float axisCentreMs = 2000.0f;
    constexpr float floorDb = -60.0f;
    constexpr float tailTickSpacing = 2.0f;

    /** 0 - 30 s, skewed so 2 s sits at mid-width like the Decay knob's centre. */
    const juce::NormalisableRange<float>& axisRange()
    {
        static const auto range = []
        {
            juce::NormalisableRange<float> skewed(0.0f, axisMaxMs);
            skewed.setSkewForCentre(axisCentreMs);
            return skewed;
        }();

        return range;
    }
}

float ReverbVisualizerComponent::xForMs(const float ms, const float width) noexcept
{
    return axisRange().convertTo0to1(juce::jlimit(0.0f, axisMaxMs, ms)) * width;
}

void ReverbVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    std::array<float, 20> values {};

    for (size_t index = 0; index < values.size(); ++index)
        values[index] = baseValue((int) index);

    const auto mode = (ReverbMode) juce::jlimit(0, (int) ReverbMode::Reverse, context.patch.getMode(slot));
    const auto settings = ReverbEffect::settingsFrom(mode, context.patch.getOption(slot), values);

    const auto drawTick = [&g, area](const float x, const float level)
    {
        const float height = juce::jmap(juce::Decibels::gainToDecibels(level, floorDb), floorDb, 0.0f, 0.0f, area.getHeight());

        if (height > 0.0f)
            g.drawVerticalLine(juce::roundToInt(x), area.getBottom() - height, area.getBottom());
    };

    // The tail behind, densely ticked along its decay envelope; Gated and Reverse return their tap envelope here.
    g.setColour(tailColour());

    for (float x = area.getX() + xForMs(settings.preDelayMs, area.getWidth()); x <= area.getRight(); x += tailTickSpacing)
    {
        const float ms = axisRange().convertFrom0to1(juce::jlimit(0.0f, 1.0f, (x - area.getX()) / juce::jmax(1.0f, area.getWidth())));
        drawTick(x, ReverbCore::tailLevel(settings, (double) (ms - settings.preDelayMs) / 1000.0));
    }

    g.setColour(traceColour());

    // Both channels' reflections on top, each behind the pre-delay, height by gain.
    for (int channel = 0; channel < 2; ++channel)
    {
        for (int tap = 0; tap < ReverbCore::maxErTaps; ++tap)
        {
            const auto [timeMs, gain] = ReverbCore::erTap(settings, channel, tap);

            if (juce::exactlyEqual(gain, 0.0f))
                continue;

            drawTick(area.getX() + xForMs(settings.preDelayMs + timeMs, area.getWidth()), std::abs(gain));
        }
    }
}
