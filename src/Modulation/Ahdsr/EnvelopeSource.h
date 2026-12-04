/*
  ==============================================================================

    EnvelopeSource.h
    Created: 31 Oct 2026 9:12:39am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>

#include "Core/Util/Constants.h"
#include "Modulation/Ahdsr/AhdsrEnvelope.h"
#include "Modulation/ModulatedRead.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationSource.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================
/**
    One added AHDSR modulator: an envelope per voice, read through the router so its stages can be modulated.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.
*/
class EnvelopeSource  : public ModulationSource
{
public:
    /**
        @param router   supplies the eight modulated reads; must have finished binding and outlive this.
        @param instance which envelope this is, 0-based.
    */
    EnvelopeSource(ModulationRouter& router, int instance);

    /** Prepares every voice's envelope and returns it to Idle. */
    void prepare(double sampleRate) override;

    /** Returns every voice to Idle at level 0. */
    void reset() override;

    /** Restarts `voice` from Attack. */
    void noteOn(int voice) override;

    /** Copies `fromVoice`'s envelope to `voice`, so a legato note continues it. */
    void noteOnContinuing(int voice, int fromVoice) override;

    /** Releases `voice` from its current level. */
    void noteOff(int voice) override;

    /** Runs every active voice's envelope for `samples` samples. */
    void advance(int samples, const ModulationContext& context) override;

    /** `voice`'s level, 0..1; zero for a voice out of range. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** Always true: each voice has its own envelope. */
    [[nodiscard]] bool isPerVoice() const noexcept override { return true; }

    /** The most recently started voice's stage and progress, as of the last advance(). */
    [[nodiscard]] float getPlayheadPosition() const noexcept override;

private:
    std::array<ModulatedRead, ModulationTargets::envOffsetCount> reads;
    std::array<AhdsrEnvelope, Constants::maxVoices> envelopes;
    std::array<float, Constants::maxVoices> levels {};

    // Audio thread only: the voice the playhead follows, -1 before any note.
    int newestVoice = -1;

    // Written by advance() for the interface to poll.
    std::atomic<float> playhead { -1.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EnvelopeSource)
};
