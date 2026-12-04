/*
  ==============================================================================

    AmpEnvelopeSource.h
    Created: 3 Oct 2026 5:49:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>

#include "Core/Util/Constants.h"
#include "Modulation/ModulationSource.h"

//==============================================================================

/**
    The anchor amplitude envelope as a modulation source: each voice's current envelope level.

    The engine runs the envelopes and pushes their levels in with publish(); this class only holds them
    for the router, so it restarts nothing on a note-on.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.
*/
class AmpEnvelopeSource  : public ModulationSource
{
public:
    /** Sets every voice's level to zero. */
    void prepare(double sampleRate) override;

    /** Sets every voice's level to zero. */
    void reset() override;

    /** Does nothing: the engine restarts the envelope itself. */
    void noteOn(int voice) override;

    /** Does nothing: the engine copies the envelope itself. */
    void noteOnContinuing(int voice, int fromVoice) override;

    /** Does nothing: the engine releases the envelope itself. */
    void noteOff(int voice) override;

    /** Does nothing: the levels arrive through publish(). */
    void advance(int samples, const ModulationContext& context) override;

    /** `voice`'s last published level, 0..1; zero for a voice out of range. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** Always true: every voice has its own envelope. */
    [[nodiscard]] bool isPerVoice() const noexcept override { return true; }

    /** Records `voice`'s current envelope level; ignored for a voice out of range. */
    void publish(int voice, float level) noexcept;

    /** Records where the most recently started note's envelope is, in getPlayheadPosition()'s units. */
    void publishPlayhead(float position) noexcept;

    /** The position publishPlayhead() last recorded. */
    [[nodiscard]] float getPlayheadPosition() const noexcept override;

private:
    std::array<float, Constants::maxVoices> levels {};
    std::atomic<float> playhead { -1.0f };
};
