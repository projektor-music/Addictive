/*
  ==============================================================================

    CableGainProcessor.h
    Created: 17 Oct 2026 1:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Engine/GraphNodeProcessor.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Modulation/ModulatedRead.h"

#include <atomic>

//==============================================================================
/**
    One cable's gain: source volume x destination gain x mute x solo silencing, ramped across each sub-block.

    Stereo in, stereo out, zero latency. Audio thread except the constructor and prepareToPlay().
*/
class CableGainProcessor final : public GraphNodeProcessor
{
public:
    /** Holds the three reads for `cable`, which it remembers so the engine can tell a reused node from a stale one. */
    CableGainProcessor(const EffectsPatch::Cable& cable, ModulatedRead sourceVolume, ModulatedRead destinationGain,
                       ModulatedRead mute);

    const juce::String getName() const override { return "Cable"; }

    /** Sets the ramp's starting gain to the current target, so a new cable does not fade in. */
    void prepareToPlay(double sampleRate, int maximumBlockSize) override;

    /** Ramps channels 0-1 from the last sub-block's gain to this one's. */
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override;

    /** Set by the engine before the graph runs: whether a solo elsewhere silences this cable. Audio thread. */
    void setSilenced(bool shouldBeSilenced) noexcept { silenced.store(shouldBeSilenced, std::memory_order_relaxed); }

    /** The gain this sub-block ramps to: decibels at or below cableGainMinDb read as silence. */
    [[nodiscard]] float targetGain() const noexcept;

    /** The cable this node was built for. */
    [[nodiscard]] const EffectsPatch::Cable& getCable() const noexcept { return cable; }

private:
    EffectsPatch::Cable cable;
    ModulatedRead sourceVolume, destinationGain, mute;
    std::atomic<bool> silenced { false };
    float lastGain = 1.0f;
};
