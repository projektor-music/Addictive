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

    Ranges are stated as separate min/max/default values rather than as range objects, so the
    registry (building parameters) and the UI (displaying or clamping them) can both read the
    same numbers without either owning the other's representation.

    IDs are flat and carry no section prefix, so they are unique only as long as there is one
    generator.
*/
namespace ParameterConfigs
{
    /** Builds harmonic `index`'s volume parameter ID. Index is 0-based. */
    inline juce::String harmonicVolumeID(int index)
    {
        return "harmonic_" + juce::String(index) + "_volume";
    }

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
    */
    inline juce::String coarsePitchID = "coarsePitch";
    inline float coarsePitchMin = -48.0f;
    inline float coarsePitchMax = 48.0f;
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