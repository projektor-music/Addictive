/*
  ==============================================================================

    ReverbEffect.h
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Engine/EffectProcessor.h"
#include "Effects/Reverb/ReverbCore.h"

#include <array>

//==============================================================================
/** Reads the reverb's twenty parameters, mode and tonality once per sub-block into ReverbCore. */
class ReverbEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

    /** Table parameter values, the mode and the tonality turned into the core's settings; shared with the Visualizer. */
    [[nodiscard]] static ReverbCore::Settings settingsFrom(ReverbMode mode, int tonality, const std::array<float, 20>& values) noexcept;

protected:
    /** Prepares the core. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Runs the core on channels 0-1. */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    ReverbCore core;
};
