/*
  ==============================================================================

    EnvelopeSource.cpp
    Created: 31 Oct 2026 9:12:39am
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "EnvelopeSource.h"

//==============================================================================

EnvelopeSource::EnvelopeSource(ModulationRouter& router, const int instance)
{
    for (int offset = 0; offset < ModulationTargets::envOffsetCount; ++offset)
        reads[(size_t) offset] = router.readFor(ModulationTargets::envelopeTarget(instance, offset));
}

void EnvelopeSource::prepare(const double sampleRate)
{
    for (auto& envelope : envelopes)
        envelope.prepare(sampleRate);

    levels.fill(0.0f);
}

void EnvelopeSource::reset()
{
    for (auto& envelope : envelopes)
        envelope.reset();

    levels.fill(0.0f);
    newestVoice = -1;
    playhead.store(-1.0f, std::memory_order_relaxed);
}

void EnvelopeSource::noteOn(const int voice)
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices))
    {
        envelopes[(size_t) voice].noteOn();
        newestVoice = voice;
    }
}

void EnvelopeSource::noteOnContinuing(const int voice, const int fromVoice)
{
    if (voice == fromVoice
        || ! juce::isPositiveAndBelow(voice, Constants::maxVoices)
        || ! juce::isPositiveAndBelow(fromVoice, Constants::maxVoices))
        return;

    envelopes[(size_t) voice] = envelopes[(size_t) fromVoice];
    levels[(size_t) voice] = levels[(size_t) fromVoice];
    newestVoice = voice;
}

void EnvelopeSource::noteOff(const int voice)
{
    if (juce::isPositiveAndBelow(voice, Constants::maxVoices))
        envelopes[(size_t) voice].noteOff();
}

void EnvelopeSource::advance(const int samples, const ModulationContext& context)
{
    juce::ignoreUnused(context);

    const auto read = [this](const int offset, const int voice) { return reads[(size_t) offset].valueFor(voice); };

    for (int voice = 0; voice < Constants::maxVoices; ++voice)
    {
        auto& envelope = envelopes[(size_t) voice];

        if (! envelope.isActive())
        {
            levels[(size_t) voice] = 0.0f;
            continue;
        }

        AhdsrEnvelope::Settings settings;
        settings.attackMs     = read(ModulationTargets::envAttackOffset, voice);
        settings.holdMs       = read(ModulationTargets::envHoldOffset, voice);
        settings.decayMs      = read(ModulationTargets::envDecayOffset, voice);
        settings.sustainGain  = read(ModulationTargets::envSustainOffset, voice) / 100.0f;
        settings.releaseMs    = read(ModulationTargets::envReleaseOffset, voice);
        settings.attackShape  = read(ModulationTargets::envAttackTensionOffset, voice);
        settings.decayShape   = read(ModulationTargets::envDecayTensionOffset, voice);
        settings.releaseShape = read(ModulationTargets::envReleaseTensionOffset, voice);

        for (int sample = 0; sample < samples; ++sample)
            envelope.nextSample(settings);

        levels[(size_t) voice] = envelope.getLevel();
    }

    playhead.store(newestVoice >= 0 ? envelopes[(size_t) newestVoice].getPlayheadPosition() : -1.0f,
                   std::memory_order_relaxed);
}

float EnvelopeSource::getPlayheadPosition() const noexcept
{
    return playhead.load(std::memory_order_relaxed);
}

float EnvelopeSource::valueFor(const int voice) const noexcept
{
    if (! juce::isPositiveAndBelow(voice, Constants::maxVoices))
        return 0.0f;

    return levels[(size_t) voice];
}
