/*
  ==============================================================================

    DistortionVisualizerComponent.cpp
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DistortionVisualizerComponent.h"

#include "Effects/Distortion/DistortionShapers.h"

//==============================================================================

namespace
{
    constexpr int pointCount = 128;
    constexpr float outputRange = 1.2f;

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Drive, Bias, Character, PreLowCut, PreHighCut, PostLowCut, PostHighCut, PostTilt, Mix };
}

void DistortionVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    const auto yFor = [area](const float value)
    {
        return juce::jmap(juce::jlimit(-outputRange, outputRange, value), outputRange, -outputRange, area.getY(), area.getBottom());
    };

    g.setColour(gridColour());
    g.drawLine(area.getX(), yFor(-1.0f), area.getRight(), yFor(1.0f), 1.0f);

    const auto mode = (DistortionMode) juce::jlimit(0, (int) DistortionMode::SineFold, context.patch.getMode(slot));
    const float driveGain = juce::Decibels::decibelsToGain(baseValue(Drive));
    const float bias = baseValue(Bias) / 100.0f;
    const float c = juce::jlimit(0.0f, 1.0f, baseValue(Character) / 100.0f);
    const float mix = juce::jlimit(0.0f, 1.0f, baseValue(Mix) / 100.0f);
    juce::Path path;

    for (int point = 0; point < pointCount; ++point)
    {
        const float proportion = (float) point / (float) (pointCount - 1);
        const float input = -1.0f + 2.0f * proportion;
        const juce::Point<float> p(area.getX() + proportion * area.getWidth(),
                                   yFor((1.0f - mix) * input + mix * DistortionShapers::staticCurve(mode, (input + bias) * driveGain, c)));

        if (point == 0)
            path.startNewSubPath(p);
        else
            path.lineTo(p);
    }

    g.setColour(traceColour());
    g.strokePath(path, juce::PathStrokeType(1.5f));
}
