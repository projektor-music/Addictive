/*
  ==============================================================================

    AmpEnvelopeSource.cpp
    Created: 3 Oct 2026 5:49:15pm
    Author:  Projektor

  ==============================================================================
*/

#include "AmpEnvelopeSource.h"

//==============================================================================

void AmpEnvelopeSource::prepare(double sampleRate)
{
    juce::ignoreUnused(sampleRate);
    reset();
}

void AmpEnvelopeSource::reset()
{
    levels.fill(0.0f);
}

void AmpEnvelopeSource::noteOn(int voice)
{
    juce::ignoreUnused(voice);
}

void AmpEnvelopeSource::noteOnContinuing(int voice, int fromVoice)
{
    juce::ignoreUnused(voice, fromVoice);
}

void AmpEnvelopeSource::noteOff(int voice)
{
    juce::ignoreUnused(voice);
}

void AmpEnvelopeSource::advance(int samples, const ModulationContext& context)
{
    juce::ignoreUnused(samples, context);
}

float AmpEnvelopeSource::valueFor(int voice) const noexcept
{
    if (! juce::isPositiveAndBelow(voice, Constants::maxVoices))
        return 0.0f;

    return levels[(size_t) voice];
}

void AmpEnvelopeSource::publish(int voice, float level) noexcept
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices))
        levels[(size_t) voice] = level;
}

void AmpEnvelopeSource::publishPlayhead(const float position) noexcept
{
    playhead.store(position, std::memory_order_relaxed);
}

float AmpEnvelopeSource::getPlayheadPosition() const noexcept
{
    return playhead.load(std::memory_order_relaxed);
}
