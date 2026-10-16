/*
  ==============================================================================

    EffectProcessor.cpp
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EffectProcessor.h"

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

juce::AudioProcessor::BusesProperties EffectProcessor::busesFor(const int slot)
{
    const auto& info = EffectConfigs::info(EffectConfigs::typeOfSlot(slot));
    auto buses = BusesProperties();

    const int inputs = juce::jmax(1, info.inputNodes);

    for (int node = 0; node < inputs; ++node)
        buses = buses.withInput(node == 0 ? "In" : "Sidechain", juce::AudioChannelSet::stereo(), true);

    return buses.withOutput("Out", juce::AudioChannelSet::stereo(), true);
}

EffectProcessor::EffectProcessor(const int slotToUse, EffectContext& contextToUse)
    : GraphNodeProcessor(busesFor(slotToUse)),
      context(contextToUse),
      slot(slotToUse)
{
    const auto type = EffectConfigs::typeOfSlot(slot);
    const auto& info = EffectConfigs::info(type);

    hasBypass = info.inputNodes > 0 && info.outputNodes > 0;

    const int rows = (int) EffectParameterSpecs::specsFor(type).size();
    parameterReads.reserve((size_t) rows);

    for (int index = 0; index < rows; ++index)
        parameterReads.push_back(context.router.readFor(ModulationTargets::effectParamTarget(slot, index)));

    if (hasBypass)
        bypassRead = context.router.readFor(ModulationTargets::effectBypassTarget(slot));

    modeValue = context.domainState.getRawPointer(context.domainState.resolve(EffectConfigs::modeID), slot);
    optionValue = context.domainState.getRawPointer(context.domainState.resolve(EffectConfigs::optionID), slot);
}

const juce::String EffectProcessor::getName() const
{
    return EffectConfigs::instanceName(slot);
}

void EffectProcessor::prepareToPlay(const double sampleRate, const int maximumBlockSize)
{
    effectSampleRate = sampleRate;
    prepareEffect(sampleRate, maximumBlockSize);

    latency = juce::jmax(0, getEffectLatency());
    dryBuffer.setSize(2, juce::jmax(1, maximumBlockSize));

    dryDelay.setMaximumDelayInSamples(juce::jmax(1, latency));
    dryDelay.prepare({ sampleRate, (juce::uint32) juce::jmax(1, maximumBlockSize), 2 });
    dryDelay.setDelay((float) latency);
    dryDelay.reset();

    bypassMix = hasBypass && bypassRead.valueFor(ModulationRouter::voicelessIndex) > 0.5f ? 1.0f : 0.0f;

    setLatencySamples(latency);
}

void EffectProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    if (! hasBypass)
    {
        processEffect(buffer);
        return;
    }

    const int numSamples = juce::jmin(buffer.getNumSamples(), dryBuffer.getNumSamples());
    const int channels = juce::jmin(2, buffer.getNumChannels());

    // The dry copy goes through the delay line even while processing, so the moment bypass engages
    // it already holds the samples a latency ago.
    for (int channel = 0; channel < channels; ++channel)
    {
        const auto* input = buffer.getReadPointer(channel);
        auto* dry = dryBuffer.getWritePointer(channel);

        if (latency == 0)
        {
            juce::FloatVectorOperations::copy(dry, input, numSamples);
            continue;
        }

        for (int sample = 0; sample < numSamples; ++sample)
        {
            dryDelay.pushSample(channel, input[sample]);
            dry[sample] = dryDelay.popSample(channel);
        }
    }

    const float target = bypassRead.valueFor(ModulationRouter::voicelessIndex) > 0.5f ? 1.0f : 0.0f;

    if (juce::exactlyEqual(bypassMix, 1.0f) && juce::exactlyEqual(target, 1.0f))
    {
        for (int channel = 0; channel < channels; ++channel)
            buffer.copyFrom(channel, 0, dryBuffer, channel, 0, numSamples);

        return;
    }

    processEffect(buffer);

    if (juce::exactlyEqual(bypassMix, 0.0f) && juce::exactlyEqual(target, 0.0f))
        return;

    // A linear crossfade from the old mix to the new one across this sub-block.
    for (int channel = 0; channel < channels; ++channel)
    {
        auto* output = buffer.getWritePointer(channel);
        const auto* dry = dryBuffer.getReadPointer(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float mix = bypassMix + (target - bypassMix) * (float) (sample + 1) / (float) numSamples;
            output[sample] = output[sample] * (1.0f - mix) + dry[sample] * mix;
        }
    }

    bypassMix = target;
}

float EffectProcessor::parameter(const int index) const noexcept
{
    if (index < 0 || index >= (int) parameterReads.size())
        return 0.0f;

    return parameterReads[(size_t) index].valueFor(ModulationRouter::voicelessIndex);
}

int EffectProcessor::mode() const noexcept
{
    return modeValue != nullptr ? juce::roundToInt(modeValue->load(std::memory_order_relaxed)) : 0;
}

int EffectProcessor::option() const noexcept
{
    return optionValue != nullptr ? juce::roundToInt(optionValue->load(std::memory_order_relaxed)) : 0;
}
