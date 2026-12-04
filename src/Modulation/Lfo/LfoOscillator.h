/*
  ==============================================================================

    LfoOscillator.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <cstdint>

#include "Core/Curve/DrawableCurve.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Modulation/ModulationRouter.h"
#include "Core/Util/Constants.h"

#include "Modulation/Lfo/LfoTiming.h"
#include "Modulation/ModulatedRead.h"
#include "Modulation/ModulationSource.h"

//==============================================================================
/**
    One drawable LFO, as a modulation source.

    **It holds a phase per voice AND one shared phase, always.** The trigger mode selects which a
    voice reads rather than which exists, which is what collapses four modes into one small state:
    Note or Envelope reads the voice's own phase, Free reads the shared one, and Transport recomputes
    the shared one from the bar position instead of advancing it. Envelope stops each voice phase at
    the end of one cycle instead of wrapping it.

    **Determinism is a hard requirement rather than a nicety**, exactly as it is for AhdsrEnvelope.
    Nothing here reads a clock or a random source, reset() returns every phase to zero, and the free
    phase is an accumulator rather than a function of wall time -- so a render started from reset()
    reproduces sample for sample.

    The curve is reloaded from domain state only when that entry's version counter moves, which is
    one atomic load per advance rather than ninety-six.

    **Its own rate and timebase are read through the router, so the LFO can be modulated.** That
    costs one chunk of latency and nothing else: advance() runs before the router resolves this
    chunk's rows, so what it reads is the previous chunk's value. At 32 samples that is inaudible,
    and the alternative -- resolving a source's own targets before advancing it -- would make the
    order two sources are advanced in load-bearing.

    Threading: prepare() is message thread; every other call is audio thread and allocates nothing.

    Call order: prepare() before anything else, then reset() at the start of a render that must
    reproduce.
*/
class LfoOscillator  : public ModulationSource
{
public:
    /**
        Resolves the two modulated reads and the three entries this LFO reads directly.

        @param router      supplies the rate and timebase reads, so both can themselves be modulated.
                           Must have finished binding, which it has by the end of its constructor.
        @param domainState holds the curve, the trigger and the division. Must outlive this.
        @param instance    which LFO this is, 0-based.
    */
    LfoOscillator(ModulationRouter& router, DomainStateRegistry& domainState, int instance = 0);

    /** Stores the sample rate and returns every phase to zero. */
    void prepare(double sampleRate) override;

    /** Returns every phase to zero, so a render starts identically every time. */
    void reset() override;

    /** Restarts `voice`'s own phase, which only Note or Envelope trigger mode reads. */
    void noteOn(int voice) override;

    /** Copies `fromVoice`'s phase to `voice`, so the two read the same point of the cycle. */
    void noteOnContinuing(int voice, int fromVoice) override;

    /** Leaves the phase where it is, since a cycle has no release; the playhead stops following a released newest voice. */
    void noteOff(int voice) override;

    /** Advances the shared phase and every voice phase by one chunk's worth of cycles. */
    void advance(int samples, const ModulationContext& context) override;

    /** The curve's value at this voice's phase, 0..1 as drawn. */
    [[nodiscard]] float valueFor(int voice) const noexcept override;

    /** True only in Note or Envelope trigger mode, the modes where voices differ. */
    [[nodiscard]] bool isPerVoice() const noexcept override;

    /** The phase a voice is currently at, 0..1, for the card's playhead. Callable from any thread. */
    [[nodiscard]] float getPhase(int voice) const noexcept;

    /** The most recently started voice's phase while its key is held, else -1. */
    [[nodiscard]] float getPlayheadPosition() const noexcept override;

private:
    /** Re-reads the curve if and only if the entry's version counter has moved since the last check. */
    void refreshCurveIfChanged() noexcept;

    /** Which mode the trigger entry currently names, clamped into the declared three. */
    [[nodiscard]] LfoTrigger currentTrigger() const noexcept;

    DomainStateRegistry& domainState;

    // Resolved once and held forever, which is what every ModulatedRead is for: both addresses are
    // fixed for the router's life, so an assignment appearing or disappearing re-resolves nothing.
    ModulatedRead rateRead;
    ModulatedRead timebaseRead;

    DomainStateRegistry::Handle curveEntry;
    DomainStateRegistry::Handle triggerEntry;
    DomainStateRegistry::Handle divisionEntry;

    DrawableCurve curve;

    // Whether a curve has ever been loaded, kept beside the version rather than inferred from it: a
    // freshly constructed entry legitimately sits at version 0, so a zero here would be read as
    // "already up to date" and the first advance would draw the type's flat default instead.
    std::uint32_t lastCurveVersion = 0;
    bool hasLoadedCurve = false;

    double sampleRate = 44100.0;

    // Both always live. The trigger mode picks which one a voice reads, so switching modes mid-note
    // never has to build state that was not being kept.
    //
    // Atomic because the card's playhead reads them from the message thread while the render writes
    // them. Relaxed on both sides: a phase read one chunk stale draws a marker a pixel behind, which
    // is invisible, and nothing else is ordered against it.
    std::array<std::atomic<float>, Constants::maxVoices> voicePhases {};
    std::atomic<float> sharedPhase { 0.0f };

    // The voice the playhead follows and whether its key is still down; -1 before any note.
    std::atomic<int> newestVoice { -1 };
    std::atomic<bool> newestHeld { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LfoOscillator)
};
