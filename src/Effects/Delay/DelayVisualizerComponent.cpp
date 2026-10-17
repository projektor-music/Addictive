/*
  ==============================================================================

    DelayVisualizerComponent.cpp
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DelayVisualizerComponent.h"

#include "Effects/Delay/DelayEffect.h"

//==============================================================================

namespace
{
    constexpr int maxRepeats = 8;
    constexpr double maxSpanSeconds = 4.0;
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

    const auto lastTimes = DelayCore::repeatTimes(settings, maxRepeats);
    const double span = juce::jlimit(1.0e-3, maxSpanSeconds, juce::jmax(lastTimes.first, lastTimes.second));
    const float centre = area.getCentreY();
    const float halfHeight = area.getHeight() * 0.5f;

    g.setColour(gridColour());
    g.drawHorizontalLine(juce::roundToInt(centre), area.getX(), area.getRight());
    g.setColour(traceColour());

    for (int repeat = 1; repeat <= maxRepeats; ++repeat)
    {
        const auto [timeLeft, timeRight] = DelayCore::repeatTimes(settings, repeat);
        const auto [levelLeft, levelRight] = DelayCore::repeatLevels(settings, repeat);

        if (timeLeft <= span)
        {
            const float x = area.getX() + (float) (timeLeft / span) * area.getWidth();
            const float height = juce::jlimit(0.0f, 1.0f, std::abs(levelLeft)) * halfHeight;
            g.fillRect(juce::Rectangle<float>(x - barWidth, centre - height, barWidth, height));
        }

        if (timeRight <= span)
        {
            const float x = area.getX() + (float) (timeRight / span) * area.getWidth();
            const float height = juce::jlimit(0.0f, 1.0f, std::abs(levelRight)) * halfHeight;
            g.fillRect(juce::Rectangle<float>(x - barWidth, centre, barWidth, height));
        }
    }
}
