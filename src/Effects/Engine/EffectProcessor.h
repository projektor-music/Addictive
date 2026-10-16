/*
  ==============================================================================

    EffectProcessor.h
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Engine/EffectContext.h"
#include "Effects/Engine/GraphNodeProcessor.h"
#include "Modulation/ModulatedRead.h"

#include <vector>

//==============================================================================
/**
    The base every effect instance's processor derives: reads, bypass and latency, so an effect writes only its DSP.

    Channels 0-1 are the main input and the output; channels 2-3 are the sidechain on a type declaring two inputs.
    prepareToPlay() is message thread; processBlock() is audio thread and allocates nothing.
*/
class EffectProcessor : public GraphNodeProcessor
{
public:
    /** Resolves this slot's parameter, bypass, mode and option reads; `context` must outlive it. */
    EffectProcessor(int slot, EffectContext& context);

    /** EffectConfigs::instanceName(slot). */
    const juce::String getName() const final;

    /** prepareEffect(), then sizes the dry path to the effect's latency and reports that latency. */
    void prepareToPlay(double sampleRate, int maximumBlockSize) final;

    /** Runs processEffect() on one sub-block, crossfading to the delayed dry signal while bypassed. */
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) final;

    [[nodiscard]] int getSlot() const noexcept { return slot; }

protected:
    /** Allocates everything the effect needs; message thread. */
    virtual void prepareEffect(double sampleRate, int maximumBlockSize) = 0;

    /** Processes one sub-block in place on channels 0-1, reading 2-3 as the sidechain where declared; audio thread, no allocation. */
    virtual void processEffect(juce::AudioBuffer<float>& buffer) = 0;

    /** Latency in samples this effect adds; read once, after prepareEffect(). */
    [[nodiscard]] virtual int getEffectLatency() const { return 0; }

    /** Table parameter `index`'s modulated value in plain units, as of this sub-block. */
    [[nodiscard]] float parameter(int index) const noexcept;

    /** This slot's fx_mode, rounded. */
    [[nodiscard]] int mode() const noexcept;

    /** This slot's fx_option, rounded. */
    [[nodiscard]] int option() const noexcept;

    [[nodiscard]] double getEffectSampleRate() const noexcept { return effectSampleRate; }

    EffectContext& context;

private:
    /** One stereo input per input node ("In", then "Sidechain"), and one stereo output; Audio In still gets one input. */
    [[nodiscard]] static BusesProperties busesFor(int slot);

    int slot;
    /** False for Audio In and Audio Out. */
    bool hasBypass;
    /** One per table row. */
    std::vector<ModulatedRead> parameterReads;
    ModulatedRead bypassRead;
    const std::atomic<float>* modeValue = nullptr;
    const std::atomic<float>* optionValue = nullptr;
    double effectSampleRate = 44100.0;
    /** 2 x maximumBlockSize, the bypass crossfade's dry copy. */
    juce::AudioBuffer<float> dryBuffer;
    /** Delays the dry copy by the effect's latency, so a bypassed effect stays time-aligned. */
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
    int latency = 0;
    /** 0 processed, 1 bypassed. */
    float bypassMix = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EffectProcessor)
};
