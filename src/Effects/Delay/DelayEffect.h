/*
  ==============================================================================

    DelayEffect.h
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Delay/DelayCore.h"
#include "Effects/Engine/EffectProcessor.h"

#include <array>

//==============================================================================
/** Reads the delay's fourteen parameters, mode and time mode once per sub-block, maps Time through DelayTimeMapping, and runs DelayCore. */
class DelayEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

    /** Table parameter values, the mode and the time mode turned into the core's settings; shared with the Visualizer. */
    [[nodiscard]] static DelayCore::Settings settingsFrom(DelayMode mode, DelayTimeMode timeMode, const std::array<float, 14>& values,
                                                          double bpm, double sampleRate) noexcept;

protected:
    /** Prepares the core. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Runs the core on channels 0-1, with the bpm from context.tempo.getBpmOrFallback(). */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    DelayCore core;
};
