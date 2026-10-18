/*
  ==============================================================================

    DelayVisualizerComponent.cpp
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DelayVisualizerComponent.h"

#include "Core/Managers/FontManager.h"
#include "Core/Parameters/DelayTimeMapping.h"
#include "Effects/Delay/DelayEffect.h"

//==============================================================================

namespace
{
    constexpr int maxRepeats = 512;
    constexpr float barWidth = 3.0f;
    /** -60 dB, below which a repeat is not drawn and the tail ends. */
    constexpr float floorLevel = 0.001f;

    /** The rate a Samples-mode time is shown at; the engine's rate is not visible here. */
    constexpr double displaySampleRate = 48000.0;

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { TimeRow, Time2Row };

    /** The axis's span in seconds: the longest Time `timeMode` reaches at `bpm`. */
    double axisSeconds(const DelayTimeMode timeMode, const double bpm)
    {
        switch (timeMode)
        {
            case DelayTimeMode::Synced:    return DelayTimeMapping::divisions().back().beats * 60.0 / juce::jmax(1.0, bpm);
            case DelayTimeMode::Samples:   return (double) DelayTimeMapping::maxSamples / displaySampleRate;
            case DelayTimeMode::Frequency: return 1.0 / (double) DelayTimeMapping::minHz;
            case DelayTimeMode::Milliseconds:
            default:                       return (double) DelayTimeMapping::maxMs / 1000.0;
        }
    }
}

void DelayVisualizerComponent::paintVisualization(juce::Graphics& g, const juce::Rectangle<float> area)
{
    std::array<float, 14> values {};

    for (size_t index = 0; index < values.size(); ++index)
        values[index] = baseValue((int) index);

    const auto mode = (DelayMode) juce::jlimit(0, (int) DelayMode::Diffuse, context.patch.getMode(slot));
    const auto timeMode = (DelayTimeMode) juce::jlimit(0, (int) DelayTimeMode::Frequency, context.patch.getOption(slot));
    const double bpm = context.tempo.getBpmOrFallback();
    const auto settings = DelayEffect::settingsFrom(mode, timeMode, values, bpm, displaySampleRate);

    const double span = axisSeconds(timeMode, bpm);
    const float centre = area.getCentreY();
    const float halfHeight = area.getHeight() * 0.5f;

    const auto xFor = [area, span](const double seconds)
    {
        return area.getX() + (float) (seconds / span) * area.getWidth();
    };

    g.setColour(gridColour());
    g.drawHorizontalLine(juce::roundToInt(centre), area.getX(), area.getRight());

    // The dry signal at the far left, on both sides, so every mode's repeats come off the same point.
    const float dryHeight = (1.0f - juce::jlimit(0.0f, 1.0f, settings.mix)) * halfHeight;
    g.setColour(textColour());
    g.fillRect(juce::Rectangle<float>(area.getX(), centre - dryHeight, barWidth, dryHeight));
    g.fillRect(juce::Rectangle<float>(area.getX(), centre, barWidth, dryHeight));

    g.setColour(traceColour());

    // One repeat on one side: a bar, or in Diffuse a triangle whose tail reaches as far as the repeat smears.
    const auto drawRepeat = [&](const double time, const float level, const double smear, const bool above)
    {
        if (time > span || level < floorLevel)
            return;

        const float x = xFor(time);
        const float height = juce::jlimit(0.0f, 1.0f, level) * halfHeight;
        const float apexY = above ? centre - height : centre + height;

        if (mode != DelayMode::Diffuse)
        {
            g.fillRect(juce::Rectangle<float>(x, above ? apexY : centre, barWidth, height));
            return;
        }

        const float smearPixels = (float) (smear / span) * area.getWidth();
        juce::Path triangle;
        triangle.addTriangle(x, centre, x, apexY, x + barWidth + smearPixels, centre);
        g.fillPath(triangle);
    };

    for (int repeat = 1; repeat <= maxRepeats; ++repeat)
    {
        const auto [timeLeft, timeRight] = DelayCore::repeatTimes(settings, repeat);
        const auto [rawLeft, rawRight] = DelayCore::repeatLevels(settings, repeat);
        const float levelLeft = std::abs(rawLeft) * settings.mix;
        const float levelRight = std::abs(rawRight) * settings.mix;
        const double smear = DelayCore::repeatSmearSeconds(settings, repeat);

        if ((levelLeft < floorLevel && levelRight < floorLevel) || (timeLeft > span && timeRight > span))
            break;

        drawRepeat(timeLeft, levelLeft, smear, true);
        drawRepeat(timeRight, levelRight, smear, false);
    }

    auto label = DelayTimeMapping::format(timeMode, values[TimeRow]);

    if (mode == DelayMode::Dual || mode == DelayMode::MidSide)
        label << "  |  " << DelayTimeMapping::format(timeMode, values[Time2Row]);

    g.setColour(textColour());
    g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(12.0f));
    g.drawText(label, area.reduced(4.0f), juce::Justification::topRight, false);
}
