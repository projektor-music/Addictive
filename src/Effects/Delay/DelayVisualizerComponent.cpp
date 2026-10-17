/*
  ==============================================================================

    DelayVisualizerComponent.cpp
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DelayVisualizerComponent.h"

#include "Core/Parameters/DelayTimeMapping.h"
#include "Effects/Delay/DelayEffect.h"

//==============================================================================

namespace
{
    constexpr int maxRepeats = 8;
    constexpr float barWidth = 3.0f;

    /** The rate a Samples-mode time is shown at; the engine's rate is not visible here. */
    constexpr double displaySampleRate = 48000.0;
}

void DelayVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    std::array<float, 14> values {};

    for (size_t index = 0; index < values.size(); ++index)
        values[index] = baseValue((int) index);

    const auto mode = (DelayMode) juce::jlimit(0, (int) DelayMode::Diffuse, context.patch.getMode(slot));
    const auto timeMode = (DelayTimeMode) juce::jlimit(0, (int) DelayTimeMode::Frequency, context.patch.getOption(slot));
    const auto settings = DelayEffect::settingsFrom(mode, timeMode, values, context.tempo.getBpmOrFallback(), displaySampleRate);

    const float centre = area.getCentreY();
    const float halfHeight = area.getHeight() * 0.5f;

    g.setColour(gridColour());
    g.drawHorizontalLine(juce::roundToInt(centre), area.getX(), area.getRight());
    g.setColour(traceColour());

    // The Time knob's own curve, so the first repeat sits where the knob points.
    const auto xFor = [area](const double seconds)
    {
        return area.getX() + DelayTimeMapping::normalisedForMs((float) (seconds * 1000.0)) * area.getWidth();
    };

    // One repeat on one side: a bar, or in Diffuse a triangle whose tail reaches as far as the repeat smears.
    const auto drawRepeat = [&](const double time, const float level, const double smear, const bool above)
    {
        if (time * 1000.0 > (double) DelayTimeMapping::maxMs)
            return;

        const float x = xFor(time);
        const float height = juce::jlimit(0.0f, 1.0f, std::abs(level)) * halfHeight;
        const float apexY = above ? centre - height : centre + height;

        if (smear <= 0.0)
        {
            g.fillRect(juce::Rectangle<float>(x - barWidth, above ? apexY : centre, barWidth, height));
            return;
        }

        const float xEnd = juce::jmax(x, xFor(time + smear));
        juce::Path triangle;
        triangle.addTriangle(x - barWidth, centre, x, apexY, xEnd, centre);
        g.fillPath(triangle);
    };

    for (int repeat = 1; repeat <= maxRepeats; ++repeat)
    {
        const auto [timeLeft, timeRight] = DelayCore::repeatTimes(settings, repeat);
        const auto [levelLeft, levelRight] = DelayCore::repeatLevels(settings, repeat);
        const double smear = DelayCore::repeatSmearSeconds(settings, repeat);

        drawRepeat(timeLeft, levelLeft, smear, true);
        drawRepeat(timeRight, levelRight, smear, false);
    }
}
