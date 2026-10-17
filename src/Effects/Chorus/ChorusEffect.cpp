/*
  ==============================================================================

    ChorusEffect.cpp
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ChorusEffect.h"

//==============================================================================

namespace
{
    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Rate, Depth, Drift, Delay, Feedback, Spread, Character, LowCut, HighCut, Mix, ParameterCount };
}

ChorusCore::Settings ChorusEffect::settingsFrom(const ChorusMode mode, const int voices, const std::array<float, 10>& values) noexcept
{
    ChorusCore::Settings settings;
    settings.mode = mode;
    settings.voices = juce::jlimit(2, ChorusCore::maxVoices, voices);
    settings.rateHz = values[Rate];
    settings.depth = values[Depth] / 100.0f;
    settings.drift = values[Drift] / 100.0f;
    settings.delayMs = values[Delay];
    settings.feedback = values[Feedback] / 100.0f;
    settings.spread = values[Spread] / 100.0f;
    settings.character = values[Character] / 100.0f;
    settings.lowCutHz = values[LowCut];
    settings.highCutHz = values[HighCut];
    settings.mix = values[Mix] / 100.0f;
    return settings;
}

void ChorusEffect::prepareEffect(const double sampleRate, const int maximumBlockSize)
{
    core.prepare(sampleRate, maximumBlockSize, (juce::uint32) getSlot());
}

void ChorusEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() == 0 || buffer.getNumChannels() < 2)
        return;

    std::array<float, 10> values {};

    for (int index = 0; index < ParameterCount; ++index)
        values[(size_t) index] = parameter(index);

    const auto chorusMode = (ChorusMode) juce::jlimit(0, (int) ChorusMode::Multi, mode());
    core.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), settingsFrom(chorusMode, option(), values));
}
