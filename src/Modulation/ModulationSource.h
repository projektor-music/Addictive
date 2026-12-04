/*
  ==============================================================================

    ModulationSource.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    What the host is doing this block, passed to every source rather than reached for.

    A struct passed by const reference for the same reason AhdsrEnvelope::Settings is: one is built
    per block and handed to every source, instead of each source caching its own copy of the same
    four numbers.
*/
struct ModulationContext
{
    double bpm = 120.0;
    double ppqPosition = 0.0;
    bool isPlaying = false;

    /** Samples rendered since the render started, which is what makes a free-running phase reproducible. */
    juce::int64 samplesElapsed = 0;
};

//==============================================================================
/**
    What a modulator implements so the router can drive it, and nothing more.

    Deliberately narrow, for the same reason AhdsrEnvelope knows nothing about parameters: a source
    that could reach the registry would be a source that could not be unit-tested without one.

    **Per-voice is the universal default, and a shared source is the exception that says so.** A
    source returning false from isPerVoice() is asked for one value and every voice reads it.

    Threading: prepare() is message thread; every other call is audio thread and must allocate
    nothing.
*/
class ModulationSource
{
public:
    virtual ~ModulationSource();

    /** Stores the sample rate and returns to a defined start state. Must run before anything else. */
    virtual void prepare(double sampleRate) = 0;

    /** Returns to the state prepare() leaves, so a render starts identically every time. */
    virtual void reset() = 0;

    /** `voice` was triggered. A shared source may ignore it; a per-voice one restarts that voice. */
    virtual void noteOn(int voice) = 0;

    /**
        `voice` was triggered in legato: it takes over `fromVoice`'s running state instead of restarting.

        A shared source may ignore it. `voice` and `fromVoice` may be equal, which changes nothing.
    */
    virtual void noteOnContinuing(int voice, int fromVoice) = 0;

    /** `voice` was released. */
    virtual void noteOff(int voice) = 0;

    /**
        Advances by `samples` and leaves every value this source now reads at.

        @param samples the chunk length, always between 1 and Constants::modulationChunkSamples.
        @param context the block's tempo and transport, for a source whose rate or phase follows them.
    */
    virtual void advance(int samples, const ModulationContext& context) = 0;

    /** This source's current output for `voice`, in 0..1. A shared source ignores `voice`. */
    [[nodiscard]] virtual float valueFor(int voice) const noexcept = 0;

    /** Whether each voice reads its own value. False means one shared value for every voice. */
    [[nodiscard]] virtual bool isPerVoice() const noexcept = 0;

    /**
        Where the most recently started note is in this source's drawn shape, for its card's playhead.

        A whole-number segment plus 0..1 progress through it: an envelope's segments are its stages from
        Attack = 0 to Release = 4, and a cyclic source has only segment 0. Negative while no note sounds,
        which hides the playhead; that is also the default for a source with no shape to point into.
        Callable from any thread.
    */
    [[nodiscard]] virtual float getPlayheadPosition() const noexcept;
};
