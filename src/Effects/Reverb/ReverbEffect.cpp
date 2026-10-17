/*
  ==============================================================================

    ReverbEffect.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbEffect.h"

//==============================================================================

namespace
{
    /** Table rows, in fx-3's frozen order. */
    enum Parameter
    {
        Mix, PreDelay, Size, Width, Balance, ErSize, ErDiffusion, ErLowCut, ErHighCut, Decay, Diffusion, Damping, BassDecay,
        ModRate, ModDepth, LowCut, HighCut, DuckAmount, DuckRelease, Shimmer, ParameterCount
    };
}

ReverbCore::Settings ReverbEffect::settingsFrom(const ReverbMode mode, const int tonality, const std::array<float, 20>& values) noexcept
{
    ReverbCore::Settings settings;
    settings.mode = mode;
    settings.tonality = tonality;
    settings.mix = values[Mix] / 100.0f;
    settings.preDelayMs = values[PreDelay];
    settings.size = values[Size] / 100.0f;
    settings.width = values[Width] / 100.0f;
    settings.balance = values[Balance] / 100.0f;
    settings.erSize = values[ErSize] / 100.0f;
    settings.erDiffusion = values[ErDiffusion] / 100.0f;
    settings.erLowCutHz = values[ErLowCut];
    settings.erHighCutHz = values[ErHighCut];
    settings.decayMs = values[Decay];
    settings.diffusion = values[Diffusion] / 100.0f;
    settings.damping = values[Damping] / 100.0f;
    settings.bassDecay = values[BassDecay] / 100.0f;
    settings.modRateHz = values[ModRate];
    settings.modDepth = values[ModDepth] / 100.0f;
    settings.lowCutHz = values[LowCut];
    settings.highCutHz = values[HighCut];
    settings.duckAmount = values[DuckAmount] / 100.0f;
    settings.duckReleaseMs = values[DuckRelease];
    settings.shimmer = values[Shimmer] / 100.0f;
    return settings;
}

void ReverbEffect::prepareEffect(const double sampleRate, const int maximumBlockSize)
{
    core.prepare(sampleRate, maximumBlockSize);
}

void ReverbEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    if (buffer.getNumSamples() == 0 || buffer.getNumChannels() < 2)
        return;

    std::array<float, 20> values {};

    for (int index = 0; index < ParameterCount; ++index)
        values[(size_t) index] = parameter(index);

    const auto reverbMode = (ReverbMode) juce::jlimit(0, (int) ReverbMode::Reverse, mode());
    core.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), settingsFrom(reverbMode, option(), values));
}
