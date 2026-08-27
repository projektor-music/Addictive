/*
  ==============================================================================

    ParameterConfigs.h
    Created: 3 May 2026 5:51:52pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    Every parameter's ID, range and default, in one place, plus the harmonic ID
    construction/parsing helpers and the engine's pitch-update strategy switches.

    Header-only and inline: there is no owner and no initialization order to reason about.

    Ranges are stated as separate min/max/step/default values rather than as range objects, so the
    registry (building parameters) and the UI (displaying or clamping them) can both read the
    same numbers without either owning the other's representation.

    A step is stated explicitly rather than left to a JUCE constructor default, because a range's
    interval is not cosmetic: juce::RangedAudioParameter::convertFrom0to1() snaps through it, so it
    rounds the value the engine reads, and it also decides what getNumSteps() reports to the host.

    The four juce::AudioParameterInt parameters below carry no step constant on purpose. That class
    builds its own range with an interval of 1 inside its constructor and ignores anything a caller
    might pass, so their step of 1 is structural rather than authored -- a constant here could not
    be honoured, and would invite a change that silently did nothing.

    IDs are flat and carry no section prefix, so they are unique only as long as there is one
    generator.
*/
namespace ParameterConfigs
{
    /**
        Type name of the AudioProcessorValueTreeState's root node.

        Part of the saved state, not just an in-memory label: a preset written under one name will
        not load under another, so this is not free to rename once presets exist in the wild.
    */
    inline juce::String parameterTreeID = "PARAMETERS";

    /**
        How many parameters make up the tuning group -- octave, semitone, cent, coarsePitch and
        frequencyOffset.

        The engine snapshots exactly this many values per dirty-check, so adding a tuning parameter
        means changing this and the snapshot that reads it together.
    */
    inline constexpr int tuningParameterCount = 5;

    /**
        How many parameters make up the anchor amplitude envelope -- its five stage values plus the
        three curve tensions.

        Sits beside tuningParameterCount for the same reason: anything that snapshots the group as
        a fixed-size array reads the count from here rather than restating an 8 of its own.
    */
    inline constexpr int ampEnvParameterCount = 8;

    /** Builds harmonic `index`'s volume parameter ID. Index is 0-based. */
    inline juce::String harmonicVolumeID(int index)
    {
        return "harmonic_" + juce::String(index) + "_volume";
    }

    /**
        The range every harmonic volume shares: a 0..1 gain.

        Deliberately separate from the phase constants below even though both are 0..1 today. A gain
        and a fraction of a cycle are different quantities that happen to coincide, so either can be
        given a different range or step later without disturbing the other.
    */
    inline float harmonicVolumeMin = 0.0f;
    inline float harmonicVolumeMax = 1.0f;
    inline float harmonicVolumeStep = 0.0000001f;

    /**
        Harmonic `index`'s default volume, as a 0..1 gain.

        The 0.67 / (index + 1) series is a sawtooth, and that is a musical choice rather than
        an arbitrary rolloff: it is the "standard series" the harmonic editor's slope control
        blends toward and that its 0.5 snap position snaps to. The same expression is therefore
        load-bearing in more than one place -- changing it changes what "standard" means.
    */
    inline float harmonicVolumeDefault(int index)
    {
        return 0.67f / (index + 1);
    }

    /**
        Recovers the harmonic index from a volume parameter ID.

        This is the inverse of harmonicVolumeID() and exists for the parameter-listener
        callback, which is handed only a juce::String and has to work out which harmonic
        changed. An ID that is not a harmonic volume ID yields 0 rather than an error.
    */
    inline int harmonicIndexFromVolumeID(const juce::String& paramID)
    {
        return paramID.fromFirstOccurrenceOf("harmonic_", false, false)
            .upToFirstOccurrenceOf("_volume", false, false)
            .getIntValue();
    }

    /** As harmonicIndexFromVolumeID(), for phase IDs. A non-matching ID yields 0. */
    inline int harmonicIndexFromPhaseID(const juce::String& paramID)
    {
        return paramID.fromFirstOccurrenceOf("harmonic_", false, false)
            .upToFirstOccurrenceOf("_phase", false, false)
            .getIntValue();
    }

    /** Builds harmonic `index`'s phase parameter ID. Index is 0-based. */
    inline juce::String harmonicPhaseID(int index)
    {
        return "harmonic_" + juce::String(index) + "_phase";
    }

    /** The range every harmonic phase shares: a 0..1 fraction of a cycle -- not radians. */
    inline float harmonicPhaseMin = 0.0f;
    inline float harmonicPhaseMax = 1.0f;
    inline float harmonicPhaseStep = 0.0000001f;

    /**
        Harmonic `index`'s default phase, as a 0..1 fraction of a cycle -- not radians.

        Alternating 0.5 on even indices and 0.0 on odd ones is what gives the default preset a
        deliberately low peak-to-RMS crest factor. It depends on the harmonics sitting at exact
        integer frequency ratios, so anything that breaks those ratios -- frequencyOffset in
        particular -- moves the peak while leaving RMS flat. That looks like a volume bug and
        has been reported as one; it is this phase relationship coming apart, working as
        designed.
    */
    inline float harmonicPhaseDefault(int index)
    {
        return (index % 2 == 0) ? 0.5f : 0.0f;
    }

    // The four pitch parameters below are summed into a single semitone offset and applied as one
    // 2^(n/12) ratio, so they compose rather than being applied in stages. Each is an independent
    // control over the same quantity, which is why all four can sit at their own defaults of 0 and
    // together mean "no transposition".

    /** Octaves. */
    inline juce::String octaveID = "octave";
    inline int octaveMin = -4;
    inline int octaveMax = 4;
    inline int octaveDefault = 0;

    /** Semitones, in integer steps. */
    inline juce::String semitoneID = "semitone";
    inline int semitoneMin = -48;
    inline int semitoneMax = 48;
    inline int semitoneDefault = 0;

    /** Cents -- hundredths of a semitone. */
    inline juce::String centID = "cent";
    inline int centMin = -100;
    inline int centMax = 100;
    inline int centDefault = 0;

    /**
        Semitones, continuous.

        The same unit and the same range as semitoneID, and deliberately not redundant with it: this
        one is a float so pitch can slide *smoothly* rather than jumping a step at a time. Stepped
        transposition and continuous pitch movement are different musical acts, so they get separate
        controls instead of one control with a step size.

        Being continuous is also what makes this the parameter the live-retuning path has to keep up
        with -- a value that only ever lands on integers never needs a mid-note retune to sound
        smooth, and this one does.

        "Continuous" means 0.01-semitone steps, not infinitely fine. That step and the two decimal
        places its tuning field displays have to agree, and nothing enforces the match: the field
        formats to a config-driven decimal count that knows nothing about this constant, so changing
        either one alone makes the displayed value stop matching the stored one.
    */
    inline juce::String coarsePitchID = "coarsePitch";
    inline float coarsePitchMin = -48.0f;
    inline float coarsePitchMax = 48.0f;
    inline float coarsePitchStep = 0.01f;
    inline float coarsePitchDefault = 0.0f;

    /**
        Hz, applied per harmonic as an additive shift -- not to the fundamental before the
        per-harmonic multiply, which would keep the series perfectly harmonic and defeat the
        control. The additive form is what makes negative frequencies reachable, hence the
        frequencyOffsetAliasingEnabled switch below.
    */
    inline juce::String frequencyOffsetID = "frequencyOffset";
    inline int frequencyOffsetMin = -10000;
    inline int frequencyOffsetMax = 10000;
    inline int frequencyOffsetDefault = 0;

    // The eight parameters below are the anchor amplitude envelope: the always-present, per-voice
    // AHDSR that every note passes through. The ampEnv prefix marks it as the *anchor* envelope,
    // distinguishing it from the generic AHDSR modulators that will be slot-numbered when they
    // arrive -- the anchor has no slot, so it sidesteps that naming question rather than answering
    // it.
    //
    // Their properties carry a unit suffix (Ms, Db) where no other group in this file does, because
    // this is the first group that mixes units: four times in milliseconds sit beside a level in
    // decibels, and an unsuffixed ampEnvSustainMin would read as another time. The three tensions
    // are unitless and carry no suffix.

    /**
        The upper bound every envelope time shares: 16 seconds.

        Shared rather than restated per stage because the four times are one quantity with four
        different minima and defaults. A maximum that differed between attack and release would be
        a bug rather than a feature, so there is only one of it.
    */
    inline float ampEnvTimeMaxMs = 16000.0f;

    /**
        The interval every envelope time shares, in milliseconds.

        Two decimal places, chosen to match what a millisecond field prints -- the same
        step-agrees-with-display relationship coarsePitchStep states above, and for the same reason:
        a value that snaps finer than it displays makes the shown number stop matching the stored
        one.
    */
    inline float ampEnvTimeStepMs = 0.01f;

    /**
        The value an envelope time's control lands on at half travel, in milliseconds.

        Not a value anything reads directly -- it is fed to
        juce::NormalisableRange::setSkewForCentre() to bend the range. A linear 0.1 ms to 16 s range
        puts every musically ordinary time inside the first few percent of a control's travel;
        skewing so its midpoint is 400 ms spends the control where the music is.
    */
    inline float ampEnvTimeCentreMs = 400.0f;

    /** Attack: silence to full level, in milliseconds. */
    inline juce::String ampEnvAttackID = "ampEnvAttack";
    inline float ampEnvAttackMinMs = 0.1f;
    inline float ampEnvAttackDefaultMs = 2.0f;

    /**
        Hold: how long full level is held before the decay starts, in milliseconds.

        Its minimum is 0, where the other three times floor at 0.1 ms, and its default is 0 too. A
        five-stage envelope has to be able to behave as a four-stage one, because no hold at all is
        the common case -- so "off" has to be reachable rather than merely approachable.
    */
    inline juce::String ampEnvHoldID = "ampEnvHold";
    inline float ampEnvHoldMinMs = 0.0f;
    inline float ampEnvHoldDefaultMs = 0.0f;

    /** Decay: full level down to the sustain level, in milliseconds. */
    inline juce::String ampEnvDecayID = "ampEnvDecay";
    inline float ampEnvDecayMinMs = 0.1f;
    inline float ampEnvDecayDefaultMs = 500.0f;

    /**
        Sustain: the level held while a note is down, in decibels -- not as a linear gain.

        Decibels because a linear sustain control spends most of its travel across a region the ear
        barely separates, so most of the knob would do almost nothing audible.

        The floor doubles as silence and needs no special case: juce::Decibels::decibelsToGain(db,
        -60.0f) returns exactly 0 when db is -60, so a sustain of zero falls out of the ordinary
        conversion. Conversion to a linear gain belongs once per block, never per sample.
    */
    inline juce::String ampEnvSustainID = "ampEnvSustain";
    inline float ampEnvSustainMinDb = -60.0f;
    inline float ampEnvSustainMaxDb = 0.0f;
    inline float ampEnvSustainStepDb = 0.01f;
    inline float ampEnvSustainDefaultDb = 0.0f;

    /**
        The value sustain's control lands on at half travel, in decibels.

        Fed to juce::NormalisableRange::setSkewForCentre() rather than read directly, the same way
        ampEnvTimeCentreMs is -- and for a related but distinct reason. Decibels already fix the
        problem a linear *gain* control has; they do not fix the fact that a decibel is not equally
        interesting everywhere on the scale. Across an unskewed -60..0 dB range, the drop from -30
        to -40 dB gets five times the travel of the drop from -2 to -4 dB, while the ear cares far
        more about the second.

        -6 dB is the anchor because it is where a level reads as half as loud, so half the control
        lands on half the volume. The accepted cost is at the quiet end: below roughly -25 dB the
        travel compresses hard, and the last 20 dB occupies a fraction of a percent of the control.
        That is the trade being made on purpose -- precision is spent where notes actually sit.
    */
    inline float ampEnvSustainCentreDb = -6.0f;

    /** Release: the sustain level down to silence after the note lifts, in milliseconds. */
    inline juce::String ampEnvReleaseID = "ampEnvRelease";
    inline float ampEnvReleaseMinMs = 0.1f;
    inline float ampEnvReleaseDefaultMs = 50.0f;

    /**
        The range every stage tension shares: 0..1, where 0.5 is a straight line.

        A tension bends the *shape* of a stage rather than its duration or its endpoints -- below
        0.5 the curve sags, above it the curve bulges, and both endpoints stay put either way. The
        0.5-is-linear midpoint is what makes the default a neutral starting position rather than an
        extreme of the range.

        Three of these exist and not five, because hold and sustain are flat by definition: there is
        no curve between two equal levels to bend, so there is no parameter for one.
    */
    inline float ampEnvTensionMin = 0.0f;
    inline float ampEnvTensionMax = 1.0f;
    inline float ampEnvTensionStep = 0.001f;
    inline float ampEnvTensionDefault = 0.5f;

    /** The bend applied to the attack stage. Shares the tension range above. */
    inline juce::String ampEnvAttackTensionID = "ampEnvAttackTension";

    /** The bend applied to the decay stage. Shares the tension range above. */
    inline juce::String ampEnvDecayTensionID = "ampEnvDecayTension";

    /** The bend applied to the release stage. Shares the tension range above. */
    inline juce::String ampEnvReleaseTensionID = "ampEnvReleaseTension";

    /**
        The oscillator's output level, in decibels.

        Decibels for the same reason ampEnvSustain uses them: a linear gain control spends most of its
        travel across a region the ear barely separates. Its shape is deliberately identical to
        sustain's -- same floor, ceiling, step and skew centre -- because it is the same quantity
        measured the same way, and two level controls that behaved differently under the same unit
        would be a defect rather than a distinction.

        The floor is silence, not a quiet value: juce::Decibels::decibelsToGain(db, -60.0f) returns
        exactly 0 at -60, so full silence falls out of the ordinary conversion with no special case.
        Conversion to a linear gain belongs once per block, never per sample.

        No boost above 0 dB, decided rather than defaulted. This level becomes the oscillator's FM/PM
        modulation index once the mixer matrix exists, and an index capped at unity is a real
        limitation -- but that is speculative until the matrix is built, and raising a ceiling later
        breaks no preset.
    */
    inline juce::String oscVolumeID = "oscVolume";
    inline float oscVolumeMinDb = -60.0f;
    inline float oscVolumeMaxDb = 0.0f;
    inline float oscVolumeStepDb = 0.01f;
    inline float oscVolumeDefaultDb = 0.0f;

    /**
        The value the output level's control lands on at half travel, in decibels.

        Fed to juce::NormalisableRange::setSkewForCentre() rather than read directly. Shares
        ampEnvSustainCentreDb's reasoning exactly, restated here only because the two are separate
        parameters that could in principle diverge: -6 dB is where a level reads as half as loud, so
        half the control lands on half the volume, at the accepted cost of the quiet end compressing
        hard below roughly -25 dB.
    */
    inline float oscVolumeCentreDb = -6.0f;

    /**
        How a pitch change reaches the running voices.

        SampleAccurate dirty-checks every sample; Periodic checks once every
        pitchRetunePeriodSamples. Both exist because the trade-off -- response latency against
        per-sample cost -- is real and unsettled.

        Note that SampleAccurate does not deliver what its name promises: pitch updates are
        capped at host-block granularity by JUCE's VST3 wrapper, not by anything here.
    */
    enum class PitchUpdateStrategy { SampleAccurate, Periodic };

    /**
        The active pitch-update policy.

        This and the two switches below are developer switches, not parameters: authored at
        compile time, absent from the host's parameter list, and never touched by the UI. They
        live in this file because they are *about* parameters -- how a parameter change becomes
        sound. All three are read on the audio thread and are non-const, so writing one at
        runtime would be a data race; nothing writes them today.
    */
    inline PitchUpdateStrategy pitchUpdateStrategy = PitchUpdateStrategy::SampleAccurate;

    /**
        Samples between retunes under Periodic; ignored under SampleAccurate.

        Deliberately a fixed sample count rather than a fraction of the host block, so retune
        behaviour does not change when the user changes their audio device's buffer size.
    */
    inline int pitchRetunePeriodSamples = 64;

    /**
        What happens when frequencyOffset drives a harmonic to zero or negative frequency:
        false silences that harmonic, true lets it fold back and play at its positive mirror.

        Silence is the default because the fold-back is an aliasing artifact. The switch exists
        so the artifact can be turned on deliberately rather than happening unnoticed.
    */
    inline bool frequencyOffsetAliasingEnabled = false;
}