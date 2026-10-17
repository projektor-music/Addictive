/*
  ==============================================================================

    ChorusEffect.h
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Chorus/ChorusCore.h"
#include "Effects/Engine/EffectProcessor.h"

//==============================================================================
/** Reads the chorus's ten parameters, mode and voice count once per sub-block into ChorusCore. */
class ChorusEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

    /** Table parameter values, the mode and the voice count turned into the core's settings; shared with the Visualizer. */
    [[nodiscard]] static ChorusCore::Settings settingsFrom(ChorusMode mode, int voices, const std::array<float, 10>& values) noexcept;

protected:
    /** Prepares the core, seeding its drift with this slot so every render of a patch matches. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Runs the core on channels 0-1. */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    ChorusCore core;
};
