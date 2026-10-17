/*
  ==============================================================================

    DelayEffect.cpp
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DelayEffect.h"

#include "Core/Parameters/DelayTimeMapping.h"

//==============================================================================

namespace
{
    /** Table rows, in fx-3's frozen order. */
    enum Parameter
    {
        TimeRow, Time2Row, Feedback, Feedback2, LowCut, HighCut, Drive, ModRate, ModDepth, Mix, Width, DuckAmount, DuckRelease, Diffusion,
        ParameterCount
    };
}

DelayCore::Settings DelayEffect::settingsFrom(const DelayMode mode, const DelayTimeMode timeMode, const std::array<float, 14>& values,
                                              const double bpm, const double sampleRate) noexcept
{
    DelayCore::Settings settings;
    settings.mode = mode;
    settings.secondsA = DelayTimeMapping::seconds(timeMode, values[TimeRow], bpm, sampleRate);
    settings.secondsB = DelayTimeMapping::seconds(timeMode, values[Time2Row], bpm, sampleRate);
    settings.feedbackA = values[Feedback] / 100.0f;
    settings.feedbackB = values[Feedback2] / 100.0f;
    settings.lowCutHz = values[LowCut];
    settings.highCutHz = values[HighCut];
    settings.drive = values[Drive] / 100.0f;
    settings.modRateHz = values[ModRate];
    settings.modDepth = values[ModDepth] / 100.0f;
    settings.mix = values[Mix] / 100.0f;
    settings.width = values[Width] / 100.0f;
    settings.duckAmount = values[DuckAmount] / 100.0f;
    settings.duckReleaseMs = values[DuckRelease];
    settings.diffusion = values[Diffusion] / 100.0f;
    return settings;
}

void DelayEffect::prepareEffect(const double sampleRate, const int maximumBlockSize)
{
    core.prepare(sampleRate, maximumBlockSize);
}

void DelayEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() == 0 || buffer.getNumChannels() < 2)
        return;

    std::array<float, 14> values {};

    for (int index = 0; index < ParameterCount; ++index)
        values[(size_t) index] = parameter(index);

    const auto delayMode = (DelayMode) juce::jlimit(0, (int) DelayMode::Diffuse, mode());
    const auto timeMode = (DelayTimeMode) juce::jlimit(0, (int) DelayTimeMode::Frequency, option());
    const auto settings = settingsFrom(delayMode, timeMode, values, context.tempo.getBpmOrFallback(), getEffectSampleRate());

    core.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), settings);
}
