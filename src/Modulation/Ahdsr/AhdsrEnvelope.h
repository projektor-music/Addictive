/*
  ==============================================================================

    AhdsrEnvelope.h
    Created: 23 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include "Modulation/EnvelopeCurve.h"

//==============================================================================
/**
    One voice's five-stage envelope, as a plain state machine.

    It knows nothing about parameters, the registry, or the plugin. The caller hands it a Settings
    struct and asks for the next sample. That ignorance is the design: it is what makes the class
    testable without a processor, and what will let the same code serve the generic AHDSR modulators
    later without being unpicked from the amplitude path it is written for first.

    **The level is a linear gain in [0, 1], and the shape of every curve comes from EnvelopeCurve.**
    Nothing here reimplements a bend. That namespace exists so the drawn line and the heard envelope
    cannot disagree, and a second implementation on this side would defeat it even if it were correct
    the day it was written.

    **Determinism is a hard requirement rather than a nicety.** Nothing here reads a clock, a random
    source, or any global state, so identical inputs always produce an identical sample sequence.
    That is what lets a modulated render be null-tested at all.

    Threading: audio-thread safe and allocation-free once prepare() has run. Every member is a
    scalar, and no call path allocates, locks, or blocks -- asserted by AhdsrEnvelopeTests rather
    than assumed here.

    Call order: prepare() must run before noteOn() or nextSample(). Before it, the sample rate is
    unset and a stage's duration cannot be converted into samples.
*/
class AhdsrEnvelope
{
public:
    /** Which stage the envelope is currently in. Idle is the only inactive one. */
    enum class Stage
    {
        Idle,
        Attack,
        Hold,
        Decay,
        Sustain,
        Release
    };

    /**
        One block's worth of envelope settings, resolved from parameters by the caller.

        Passed to nextSample() rather than stored, deliberately. The parameters are global -- one
        amplitude envelope for the whole plugin -- while the envelope instances are per-voice, so
        storing them would mean up to `Constants::maxVoices` copies of the same eight numbers to
        keep in sync. The engine instead builds one Settings per block and hands the same const
        reference to every voice: eight atomic loads per block, not eight per voice per sample.
        It also means a parameter change is picked up without a setter, and that this class holds
        no parameter state that can go stale.

        Units: times are **milliseconds**, `sustainGain` is a **linear** 0..1 gain (the decibel
        conversion belongs to the caller, since dB is what a knob wants and gain is what a signal
        wants), and the three shapes are EnvelopeCurve values in [minShape, maxShape].

        The defaults are deliberately audible rather than neutral -- a default-constructed Settings
        produces a real envelope, so a test or a caller that forgets to fill one in gets an obvious
        sound instead of silence.
    */
    struct Settings
    {
        float attackMs = 2.0f;
        float holdMs = 0.0f;
        float decayMs = 500.0f;
        float sustainGain = 1.0f;
        float releaseMs = 50.0f;
        float attackShape = EnvelopeCurve::linear;
        float decayShape = EnvelopeCurve::linear;
        float releaseShape = EnvelopeCurve::linear;
    };

    /**
        Stores the sample rate and resets to Idle.

        Must be called before anything else, and again whenever the rate changes. A non-positive
        rate is ignored rather than stored, so a host reporting one cannot produce an infinite
        per-sample increment.
    */
    void prepare(double newSampleRate);

    /** Returns to Idle at level 0 immediately, with no release. For a voice being stolen or reset. */
    void reset();

    /** Restarts at Attack from level 0. A retrigger, whatever stage the envelope was in. */
    void noteOn();

    /**
        Enters Release from the **current** level, whatever stage was running.

        Capturing the level rather than assuming sustain is what stops a note released during
        attack or decay from jumping to full and then falling. A no-op when already Idle.
    */
    void noteOff();

    /**
        Advances one sample and returns the new level, a linear gain in [0, 1].

        **Mutating, not a peek** -- it moves the envelope forward. Use getLevel() to read the
        current value without advancing.

        `settings` is read fresh every call, so a parameter moving mid-stage retimes the stage
        smoothly: the phase keeps its position and only its increment changes.

        **A stage transition emits that stage's own end level**, exactly -- 1.0 ending attack,
        `sustainGain` ending decay, 0 ending release -- rather than leaving the endpoint to the
        curve's arithmetic. One consequence follows and is worth knowing: a **zero-length stage
        costs exactly one sample**, at the level it both begins and ends on. So an envelope with
        `holdMs == 0` still spends one sample in Hold, at 1.0, which is continuous with the sample
        before and after it and puts every later stage one sample late. That is inside the
        one-sample tolerance the stage timings are specified to, and it is the price of every
        boundary level being exact rather than approached.
    */
    float nextSample(const Settings& settings);

    /**
        False only in Idle -- true throughout release.

        This is what the engine uses to decide a voice is finished, so returning false during
        release would cut the tail off every note.
    */
    [[nodiscard]] bool isActive() const { return stage != Stage::Idle; }

    /** The current stage. Does not advance. */
    [[nodiscard]] Stage getStage() const { return stage; }

    /** The current level, a linear gain in [0, 1]. A peek: does **not** advance. */
    [[nodiscard]] float getLevel() const { return level; }

    /** The stage, Attack = 0 to Release = 4, plus 0..1 progress through it; -1 in Idle. Sustain reports its start. */
    [[nodiscard]] float getPlayheadPosition() const
    {
        return stage == Stage::Idle ? -1.0f : (float) ((int) stage - 1) + juce::jlimit(0.0f, 1.0f, phase);
    }

private:
    /**
        How far one sample moves a stage's phase, given the stage's length in milliseconds.

        Returns a value greater than 1 for a stage shorter than one sample, which is what makes a
        zero-length stage complete immediately instead of dividing by zero. Pure and static so the
        zero and sub-sample cases can be tested directly.
    */
    [[nodiscard]] static float phaseIncrement(float stageMs, double sampleRate);

    /** Enters `next` with a fresh phase. The one place stage transitions happen. */
    void enterStage(Stage next);

    double sampleRate = 44100.0;

    Stage stage = Stage::Idle;

    // Progress through the current stage, 0 at its start and 1 at its end. Held separately from
    // `level` because the two are not the same thing: a curved stage's level is a bend applied to
    // its phase, and only the phase advances uniformly.
    float phase = 0.0f;

    float level = 0.0f;

    // The level noteOff() captured, which release scales down from. Not necessarily the sustain
    // gain -- that is the whole point of capturing it.
    float releaseStartLevel = 0.0f;
};
