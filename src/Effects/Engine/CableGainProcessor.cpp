/*
  ==============================================================================

    CableGainProcessor.cpp
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CableGainProcessor.h"

#include "Core/Parameters/EffectParameterSpecs.h"
#include "Modulation/ModulationRouter.h"

//==============================================================================

CableGainProcessor::CableGainProcessor(const EffectsPatch::Cable& cableToUse, ModulatedRead sourceVolumeToUse,
                                       ModulatedRead destinationGainToUse, ModulatedRead muteToUse)
    : GraphNodeProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true)
                                          .withOutput("Out", juce::AudioChannelSet::stereo(), true)),
      cable(cableToUse),
      sourceVolume(sourceVolumeToUse),
      destinationGain(destinationGainToUse),
      mute(muteToUse)
{
}

void CableGainProcessor::prepareToPlay(double, int)
{
    lastGain = targetGain();
}

float CableGainProcessor::targetGain() const noexcept
{
    if (silenced.load(std::memory_order_relaxed) || mute.valueFor(ModulationRouter::voicelessIndex) > 0.5f)
        return 0.0f;

    const float sourceDb = sourceVolume.valueFor(ModulationRouter::voicelessIndex);
    const float destinationDb = destinationGain.valueFor(ModulationRouter::voicelessIndex);

    if (sourceDb <= EffectParameterSpecs::cableGainMinDb || destinationDb <= EffectParameterSpecs::cableGainMinDb)
        return 0.0f;

    return juce::Decibels::decibelsToGain(sourceDb + destinationDb, -1000.0f);
}

void CableGainProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    const float target = targetGain();
    const int channels = juce::jmin(2, buffer.getNumChannels());

    // Unity on both ends is skipped outright, so the default patch passes its input through bit for bit.
    if (! (juce::exactlyEqual(lastGain, 1.0f) && juce::exactlyEqual(target, 1.0f)))
        for (int channel = 0; channel < channels; ++channel)
            buffer.applyGainRamp(channel, 0, buffer.getNumSamples(), lastGain, target);

    lastGain = target;
}
