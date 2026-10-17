/*
  ==============================================================================

    ChorusVisualizerComponent.cpp
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ChorusVisualizerComponent.h"

#include "Effects/Chorus/ChorusEffect.h"

#include <limits>

//==============================================================================

namespace
{
    constexpr int pointCount = 64;
    constexpr float padding = 0.1f;
    constexpr float minimumSpanMs = 0.5f;
}

void ChorusVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    std::array<float, 10> values {};

    for (size_t index = 0; index < values.size(); ++index)
        values[index] = baseValue((int) index);

    const auto mode = (ChorusMode) juce::jlimit(0, (int) ChorusMode::Multi, context.patch.getMode(slot));
    const auto settings = ChorusEffect::settingsFrom(mode, context.patch.getOption(slot), values);
    const int count = ChorusCore::voiceCount(settings);

    std::array<std::array<float, pointCount>, ChorusCore::maxVoices> delays {};
    float smallest = std::numeric_limits<float>::max();
    float largest = std::numeric_limits<float>::lowest();

    for (int voice = 0; voice < count; ++voice)
    {
        for (int point = 0; point < pointCount; ++point)
        {
            const float delay = ChorusCore::voiceDelayMs(settings, voice, (float) point / (float) (pointCount - 1));
            delays[(size_t) voice][(size_t) point] = delay;
            smallest = juce::jmin(smallest, delay);
            largest = juce::jmax(largest, delay);
        }
    }

    if (count <= 0)
        return;

    // The plotted delays' own range, so the traces fill the height; a near-static one widens about its centre.
    const float span = largest - smallest;
    const float pad = padding * juce::jmax(minimumSpanMs, span);

    if (span < minimumSpanMs)
    {
        const float middle = (smallest + largest) * 0.5f;
        smallest = middle - minimumSpanMs * 0.5f;
        largest = middle + minimumSpanMs * 0.5f;
    }

    const float bottom = smallest - pad;
    const float top = largest + pad;

    for (int voice = 0; voice < count; ++voice)
    {
        juce::Path path;

        for (int point = 0; point < pointCount; ++point)
        {
            const float proportion = (float) point / (float) (pointCount - 1);
            const juce::Point<float> p(area.getX() + proportion * area.getWidth(),
                                       juce::jmap(delays[(size_t) voice][(size_t) point], bottom, top, area.getBottom(), area.getY()));

            if (point == 0)
                path.startNewSubPath(p);
            else
                path.lineTo(p);
        }

        // Left voices dimmer, right voices brighter.
        const float brightness = 0.4f + 0.6f * (ChorusCore::voicePan(settings, voice) + 1.0f) * 0.5f;
        g.setColour(traceColour().withMultipliedAlpha(brightness));
        g.strokePath(path, juce::PathStrokeType(1.5f));
    }
}
