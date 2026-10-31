/*
  ==============================================================================

    ParameterConfigs.h
    Created: 3 May 2026 5:51:52pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Util/Constants.h"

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

    IDs come in two shapes, and the newer one is where this file is going. The original group is
    flat and carries no section prefix, so those names are unique only as long as there is one
    generator. The harmonic chain's names carry the oscillator index from the start --
    `osc{n}_{block}_{param}` -- because a host derives its own parameter id by hashing the string
    one, so renaming a parameter after a session has been saved repoints its automation lane at
    nothing. The index is therefore written before a second oscillator exists rather than added when
    one does. The flat names are not being migrated: they carry the same cost, and they already have
    saved lanes pointing at them, so generator 1 keeps them and generatorID() names the rest.
*/
class ParameterConfigs
{
public:
    /** Nothing to construct: this type is a named scope for shared declarations, not an object. */
    ParameterConfigs() = delete;

    /** `id` for generator `generator`, 0-based: generator 0 keeps `id`; above it an osc1_ prefix is renumbered and any other id gains oscN_. */
    [[nodiscard]] static juce::String generatorID(const int generator, const juce::String& id)
    {
        if (generator == 0)
            return id;

        const auto prefix = "osc" + juce::String(generator + 1) + "_";

        return prefix + (id.startsWith("osc1_") ? id.substring(5) : id);
    }

    /** generatorID()'s inverse: `id` as generator 0 names it, which any generator's id maps to. */
    [[nodiscard]] static juce::String firstGeneratorID(const juce::String& id)
    {
        if (id.length() < 6 || ! id.startsWith("osc") || id[4] != '_' || ! juce::CharacterFunctions::isDigit(id[3]))
            return id;

        const auto rest = id.substring(5);

        return rest.startsWith("ins") || rest.startsWith("chain_") || rest.startsWith("basics_") ? "osc1_" + rest : rest;
    }

    /** `name` for generator `generator`: unchanged for generator 0, "Osc N " + name above it. */
    [[nodiscard]] static juce::String generatorDisplayName(const int generator, const juce::String& name)
    {
        return generator == 0 ? name : "Osc " + juce::String(generator + 1) + " " + name;
    }

    /**
        Type name of the AudioProcessorValueTreeState's root node.

        Part of the saved state, not just an in-memory label: a preset written under one name will
        not load under another, so this is not free to rename once presets exist in the wild.
    */
    static inline juce::String parameterTreeID = "PARAMETERS";

    /**
        How many parameters make up the tuning group -- octave, semitone, cent, coarsePitch and
        frequencyOffset.

        Declared here rather than counted at a use site, so the group has one stated size. Nothing
        snapshots the five as an array any more: the engine's retune trigger became a per-voice
        comparison of each note's own tuned frequency when pitch became modulatable, because two
        voices can now disagree about whether anything changed.
    */
    static constexpr int tuningParameterCount = 5;

    /**
        How many parameters make up the anchor amplitude envelope -- its five stage values plus the
        three curve tensions.

        Sits beside tuningParameterCount for the same reason: anything that snapshots the group as
        a fixed-size array reads the count from here rather than restating an 8 of its own.
    */
    static constexpr int ampEnvParameterCount = 8;

    // Both harmonic arrays left this file on 2026-08-28 -- their ids, ranges, steps, defaults and
    // index-recovery helpers all went with them. They are domain state now, declared as two entries
    // in DomainStateConfigs, so there is no per-harmonic id to build and nothing to recover one
    // from. Nothing in this file is per-harmonic any more, which is why the harmonic count itself
    // is no longer read here either.

    // The four pitch parameters below are summed into a single semitone offset and applied as one
    // 2^(n/12) ratio, so they compose rather than being applied in stages. Each is an independent
    // control over the same quantity, which is why all four can sit at their own defaults of 0 and
    // together mean "no transposition".

    /** Octaves. */
    static inline juce::String octaveID = "octave";
    static inline int octaveMin = -4;
    static inline int octaveMax = 4;
    static inline int octaveDefault = 0;

    /** Semitones, in integer steps. */
    static inline juce::String semitoneID = "semitone";
    static inline int semitoneMin = -48;
    static inline int semitoneMax = 48;
    static inline int semitoneDefault = 0;

    /** Cents -- hundredths of a semitone. */
    static inline juce::String centID = "cent";
    static inline int centMin = -100;
    static inline int centMax = 100;
    static inline int centDefault = 0;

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
    static inline juce::String coarsePitchID = "coarsePitch";
    static inline float coarsePitchMin = -48.0f;
    static inline float coarsePitchMax = 48.0f;
    static inline float coarsePitchStep = 0.01f;
    static inline float coarsePitchDefault = 0.0f;

    /**
        Hz, applied per harmonic as an additive shift -- not to the fundamental before the
        per-harmonic multiply, which would keep the series perfectly harmonic and defeat the
        control. The additive form is what makes negative frequencies reachable, hence the
        frequencyOffsetAliasingEnabled switch below.
    */
    static inline juce::String frequencyOffsetID = "frequencyOffset";
    static inline int frequencyOffsetMin = -10000;
    static inline int frequencyOffsetMax = 10000;
    static inline int frequencyOffsetDefault = 0;

    /** The pitch wheel: -1 is full bend down, 1 full bend up; the ranges live in domain state. */
    static inline juce::String pitchBendID = "pitchBend";
    static inline float pitchBendMin = -1.0f;
    static inline float pitchBendMax = 1.0f;
    static inline float pitchBendStep = 0.0001f;
    static inline float pitchBendDefault = 0.0f;

    /** The mod wheel, 0..1; a modulation source rather than a target. */
    static inline juce::String modWheelID = "modWheel";
    static inline float modWheelMin = 0.0f;
    static inline float modWheelMax = 1.0f;
    static inline float modWheelStep = 0.0001f;
    static inline float modWheelDefault = 0.0f;

    /** Whether moving `parameterId` marks a preset modified; false for the two performance wheels, which a preset still saves. */
    [[nodiscard]] static bool countsAsEdit(const juce::String& parameterId)
    {
        return parameterId != pitchBendID && parameterId != modWheelID;
    }

    /** Glide time: 0 is off, per octave when Scaled is on. */
    static inline juce::String glideTimeID = "glideTime";
    static inline float glideTimeMinMs = 0.0f;
    static inline float glideTimeMaxMs = 5000.0f;
    static inline float glideTimeStepMs = 0.01f;
    static inline float glideTimeDefaultMs = 0.0f;
    static inline float glideTimeCentreMs = 500.0f;

    // The eight parameters below are the anchor amplitude envelope: the always-present, per-voice
    // AHDSR that every note passes through. The ampEnv prefix marks it as the *anchor* envelope,
    // distinguishing it from the added envelopes, whose IDs come from envAttackID() and its siblings.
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
    static inline float ampEnvTimeMaxMs = 16000.0f;

    /**
        The interval every envelope time shares, in milliseconds.

        Two decimal places, chosen to match what a millisecond field prints -- the same
        step-agrees-with-display relationship coarsePitchStep states above, and for the same reason:
        a value that snaps finer than it displays makes the shown number stop matching the stored
        one.
    */
    static inline float ampEnvTimeStepMs = 0.01f;

    /**
        The value an envelope time's control lands on at half travel, in milliseconds.

        Not a value anything reads directly -- it is fed to
        juce::NormalisableRange::setSkewForCentre() to bend the range. A linear 0.1 ms to 16 s range
        puts every musically ordinary time inside the first few percent of a control's travel;
        skewing so its midpoint is 400 ms spends the control where the music is.
    */
    static inline float ampEnvTimeCentreMs = 400.0f;

    /** Attack: silence to full level, in milliseconds. */
    static inline juce::String ampEnvAttackID = "ampEnvAttack";
    static inline float ampEnvAttackMinMs = 0.1f;
    static inline float ampEnvAttackDefaultMs = 2.0f;

    /**
        Hold: how long full level is held before the decay starts, in milliseconds.

        Its minimum is 0, where the other three times floor at 0.1 ms, and its default is 0 too. A
        five-stage envelope has to be able to behave as a four-stage one, because no hold at all is
        the common case -- so "off" has to be reachable rather than merely approachable.
    */
    static inline juce::String ampEnvHoldID = "ampEnvHold";
    static inline float ampEnvHoldMinMs = 0.0f;
    static inline float ampEnvHoldDefaultMs = 0.0f;

    /** Decay: full level down to the sustain level, in milliseconds. */
    static inline juce::String ampEnvDecayID = "ampEnvDecay";
    static inline float ampEnvDecayMinMs = 0.1f;
    static inline float ampEnvDecayDefaultMs = 500.0f;

    /**
        Sustain: the level held while a note is down, in decibels -- not as a linear gain.

        Decibels because a linear sustain control spends most of its travel across a region the ear
        barely separates, so most of the knob would do almost nothing audible.

        The floor doubles as silence and needs no special case: juce::Decibels::decibelsToGain(db,
        -60.0f) returns exactly 0 when db is -60, so a sustain of zero falls out of the ordinary
        conversion. Conversion to a linear gain belongs once per block, never per sample.
    */
    static inline juce::String ampEnvSustainID = "ampEnvSustain";
    static inline float ampEnvSustainMinDb = -60.0f;
    static inline float ampEnvSustainMaxDb = 0.0f;
    static inline float ampEnvSustainStepDb = 0.01f;
    static inline float ampEnvSustainDefaultDb = 0.0f;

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
    static inline float ampEnvSustainCentreDb = -6.0f;

    /** Release: the sustain level down to silence after the note lifts, in milliseconds. */
    static inline juce::String ampEnvReleaseID = "ampEnvRelease";
    static inline float ampEnvReleaseMinMs = 0.1f;
    static inline float ampEnvReleaseDefaultMs = 50.0f;

    /**
        The range every stage tension shares: 0..1, where 0.5 is a straight line.

        A tension bends the *shape* of a stage rather than its duration or its endpoints -- below
        0.5 the curve sags, above it the curve bulges, and both endpoints stay put either way. The
        0.5-is-linear midpoint is what makes the default a neutral starting position rather than an
        extreme of the range.

        Three of these exist and not five, because hold and sustain are flat by definition: there is
        no curve between two equal levels to bend, so there is no parameter for one.
    */
    static inline float ampEnvTensionMin = 0.0f;
    static inline float ampEnvTensionMax = 1.0f;
    static inline float ampEnvTensionStep = 0.001f;
    static inline float ampEnvTensionDefault = 0.5f;

    /** The bend applied to the attack stage. Shares the tension range above. */
    static inline juce::String ampEnvAttackTensionID = "ampEnvAttackTension";

    /** The bend applied to the decay stage. Shares the tension range above. */
    static inline juce::String ampEnvDecayTensionID = "ampEnvDecayTension";

    /** The bend applied to the release stage. Shares the tension range above. */
    static inline juce::String ampEnvReleaseTensionID = "ampEnvReleaseTension";

    /** Envelope `instance`'s ID for `stage`, 0-based. */
    static juce::String envelopeID(const int instance, const char* stage)
    {
        return "env" + juce::String(instance + 1) + stage;
    }

    /** Envelope `instance`'s parameter IDs, 0-based, numbered like the insert blocks' so one loop cannot pair the wrong two. */
    static juce::String envAttackID(const int instance)         { return envelopeID(instance, "Attack"); }
    static juce::String envHoldID(const int instance)           { return envelopeID(instance, "Hold"); }
    static juce::String envDecayID(const int instance)          { return envelopeID(instance, "Decay"); }
    static juce::String envSustainID(const int instance)        { return envelopeID(instance, "Sustain"); }
    static juce::String envReleaseID(const int instance)        { return envelopeID(instance, "Release"); }
    static juce::String envAttackTensionID(const int instance)  { return envelopeID(instance, "AttackTension"); }
    static juce::String envDecayTensionID(const int instance)   { return envelopeID(instance, "DecayTension"); }
    static juce::String envReleaseTensionID(const int instance) { return envelopeID(instance, "ReleaseTension"); }

    /** Sustain as a percentage of full level, default 0 so a fresh envelope falls away and is audible once assigned. */
    static inline float envSustainMinPercent = 0.0f;
    static inline float envSustainMaxPercent = 100.0f;
    static inline float envSustainStepPercent = 0.01f;
    static inline float envSustainDefaultPercent = 0.0f;

    /**
        The drawable LFO's free rate, in hertz.

        Read only while the LFO's timebase is Hertz; the three synced timebases take their rate from
        the division entry instead, which is why this is one parameter rather than a pair that could
        disagree. It is an APVTS parameter where the rest of the LFO is domain state for the reason
        harmonic count is: sweeping an LFO's speed is a gesture a producer automates outright, and a
        continuous scalar is exactly what an automation lane is for.

        The floor is 0.01 Hz rather than 0 because a zero rate is a stopped modulator rather than a
        slow one, and a control whose bottom end is "off" hides that state inside a speed. The
        ceiling is 40 Hz, which is where an LFO stops being felt as movement and starts being heard
        as a tone -- past that is the oscillator's job, not a modulator's.
    */
    static inline juce::String lfo1RateID = "lfo1Rate";

    /** LFO `instance`'s rate ID, 0-based, so instance 0 is lfo1RateID. */
    static juce::String lfoRateID(const int instance)
    {
        return "lfo" + juce::String(instance + 1) + "Rate";
    }

    static inline float lfo1RateMinHz     = 0.01f;
    static inline float lfo1RateMaxHz     = 40.0f;
    static inline float lfo1RateDefaultHz = 4.0f;

    /**
        The value the LFO rate's control lands on at half travel, in hertz.

        Fed to juce::NormalisableRange::setSkewForCentre() rather than read directly, the same way
        the two decibel levels are. Two hertz is roughly a moderate wobble, so half the control lands
        on the rate an LFO spends most of its life at, at the accepted cost of the fast end
        compressing hard above roughly 20 Hz.
    */
    static inline float lfo1RateCentreHz = 2.0f;

    /** The step the LFO rate quantises to, in hertz -- fine enough that a slow rate still moves. */
    static inline float lfo1RateStepHz = 0.01f;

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
    static inline juce::String oscVolumeID = "oscVolume";
    static inline float oscVolumeMinDb = -60.0f;
    static inline float oscVolumeMaxDb = 0.0f;
    static inline float oscVolumeStepDb = 0.01f;
    static inline float oscVolumeDefaultDb = 0.0f;

    /**
        The value the output level's control lands on at half travel, in decibels.

        Fed to juce::NormalisableRange::setSkewForCentre() rather than read directly. Shares
        ampEnvSustainCentreDb's reasoning exactly, restated here only because the two are separate
        parameters that could in principle diverge: -6 dB is where a level reads as half as loud, so
        half the control lands on half the volume, at the accepted cost of the quiet end compressing
        hard below roughly -25 dB.
    */
    static inline float oscVolumeCentreDb = -6.0f;

    // The locked slot of the harmonic chain -- the one slot of the six that cannot be removed or
    // replaced. Its three values are APVTS parameters rather than domain state because each is a
    // scalar a producer would plausibly automate: sweeping harmonic count is a classic additive
    // gesture, which is the specific argument for `count` being a parameter despite being an
    // integer, and phase and randomization are the sort of thing a riser automates outright.
    //
    // Phase and randomization are floats rather than integers even though their faces will show
    // whole numbers most of the time. Both are modulation targets once the router exists, and a
    // modulated value that snaps to whole degrees or whole percent would quantise an LFO sweep
    // audibly. Count is an integer because a count is one.

    /**
        The phase offset added to every harmonic in the shared cook, in degrees of a cycle.

        Degrees on the outside and a 0..1 cycle fraction everywhere inside the engine: the
        conversion happens once, at the parameter boundary, because that is the unit the harmonic
        arrays, the reconstruction and the voice state all already agree on.

        The range stops at 360 rather than wrapping, because a control whose two ends mean the same
        thing is easier to read than one that keeps going.
    */
    static inline juce::String basicsPhaseID = "osc1_basics_phase";
    static inline float basicsPhaseMin = 0.0f;
    static inline float basicsPhaseMax = 360.0f;
    static inline float basicsPhaseStep = 0.1f;
    static inline float basicsPhaseDefault = 0.0f;

    /**
        How far a note's phase may be rolled away from the phase setting, as a percentage.

        The percentage is a HALF-WIDTH of a symmetric roll, not a range: 100 % is plus or minus half
        a cycle, which is the whole cycle. Symmetric rather than one-sided so that raising it widens
        the spread without dragging the average start point off the phase setting -- a one-sided
        roll would make the two controls fight each other.

        Exactly 0 at the default, so a note starts exactly on the phase setting rather than very
        near it. That is what keeps a recorded null-test baseline reproducible.
    */
    static inline juce::String basicsRandomizeID = "osc1_basics_randomize";
    static inline float basicsRandomizeMin = 0.0f;
    static inline float basicsRandomizeMax = 100.0f;
    static inline float basicsRandomizeStep = 0.1f;
    static inline float basicsRandomizeDefault = 0.0f;

    /**
        How many harmonics survive the chain, counted from the fundamental.

        Truncation happens at the END of the chain, after every insert, so a curve drawn over the
        harmonic axis still spans the full axis even when few partials survive. That is the accepted
        cost of the locked slot being last, and it is the same reason randomization lands where it
        does.

        The default is every harmonic, so the parameter is inert until it is touched.
    */
    static inline juce::String basicsCountID = "osc1_basics_count";
    static inline int basicsCountMin = 1;
    static inline int basicsCountMax = Constants::harmonicAmount;
    static inline int basicsCountDefault = Constants::harmonicAmount;

    // The harmonic chain's five insert blocks. A BLOCK is an identity that owns parameters; a
    // POSITION is where that block currently sits in the processing order, and the two are separate
    // on purpose. Chain order lives in domain state as a list of block indices, so reordering the
    // chain permutes that list and touches no parameter at all -- which is the only reason a
    // producer's automation can survive a drag. Binding parameters to positions instead would move
    // every automation lane onto whichever effect happened to slide into that slot.
    //
    // All five blocks exist from the start, occupied or not: a host's parameter count is fixed at
    // instantiation, so there is no such thing as allocating one when an effect is placed. The IDs
    // carry the oscillator index (osc1_) from the very first release even though only oscillator one
    // exists, because renaming a parameter later breaks every saved automation lane pointing at it
    // -- naming is frozen now, allocation is not.

    /** How many insert blocks each oscillator's chain has, occupied or not. */
    static constexpr int insertBlockCount = 5;

    /**
        How many generic parameters each block carries for its effect's own controls.

        An authored budget rather than a derived number: the host needs the count fixed at
        instantiation, so it has to be wide enough for the widest effect the plugin will ever ship,
        and every block pays for it regardless of what occupies it.
    */
    static constexpr int insertParamCount = 5;

    /**
        The shared prefix every insert-block parameter ID starts with, oscillator index included.

        One place the oscillator index is written, so adding a second oscillator is a change to how
        this is built rather than a sweep through eight ID functions.
    */
    static inline juce::String insertBlockPrefix = "osc1_ins";

    /**
        The ID of block `block`'s volume-target depth. Block is 0-based.

        **IDs count blocks from one where code counts them from zero** -- the same rule the harmonic
        arrays' display names follow, and for the same reason: osc1_ins1_depthVol is what a producer
        reads in an automation list, and a zero-based first block would read as a bug.

        Built by concatenation, which is safe here and was not for the 512 harmonic parameters this
        pattern replaced: forty strings built once at construction on the message thread is nothing,
        where 512 built inside note-on was the 2026-08-19 allocation bug.

        @param block The block's 0-based index.
    */
    static juce::String insertDepthVolumeID(const int block)
    {
        return insertBlockPrefix + juce::String(block + 1) + "_depthVol";
    }

    /** The ID of block `block`'s phase-target depth. Block is 0-based. @see insertDepthVolumeID */
    static juce::String insertDepthPhaseID(const int block)
    {
        return insertBlockPrefix + juce::String(block + 1) + "_depthPhs";
    }

    /** The ID of block `block`'s ratio-target depth. Block is 0-based. @see insertDepthVolumeID */
    static juce::String insertDepthRatioID(const int block)
    {
        return insertBlockPrefix + juce::String(block + 1) + "_depthRat";
    }

    /** insertDepthVolumeID() for generator `generator`, 0-based. */
    static juce::String insertDepthVolumeID(const int generator, const int block)
    {
        return generatorID(generator, insertDepthVolumeID(block));
    }

    /** insertDepthPhaseID() for generator `generator`, 0-based. */
    static juce::String insertDepthPhaseID(const int generator, const int block)
    {
        return generatorID(generator, insertDepthPhaseID(block));
    }

    /** insertDepthRatioID() for generator `generator`, 0-based. */
    static juce::String insertDepthRatioID(const int generator, const int block)
    {
        return generatorID(generator, insertDepthRatioID(block));
    }

    /**
        The ID of one of block `block`'s generic effect parameters. Both indices are 0-based.

        Generic on purpose: the APVTS entry says nothing about what the value means, because what it
        means depends on which effect occupies the block, and that changes at runtime while the
        parameter list cannot. The occupying effect declares the display name and range its own
        controls present; this ID and its 0..1 range are all the host ever sees.

        @param block The block's 0-based index.
        @param index The parameter's 0-based index within the block.
    */
    static juce::String insertParamID(const int block, const int index)
    {
        return insertBlockPrefix + juce::String(block + 1) + "_p" + juce::String(index + 1);
    }

    /** insertParamID() for generator `generator`, 0-based. */
    static juce::String insertParamID(const int generator, const int block, const int index)
    {
        return generatorID(generator, insertParamID(block, index));
    }

    /**
        What block `block`'s volume depth is called on screen. Block is 0-based.

        Names the block rather than the effect, because a host builds its automation list once at
        instantiation and the effect occupying a block changes after that. A lane called "Insert 3
        Volume Depth" stays true whatever is placed there; one called "Remap Volume Depth" would
        become a lie the moment the remap was removed.

        @param block The block's 0-based index.
    */
    static juce::String insertDepthVolumeDisplayName(const int block)
    {
        return "Insert " + juce::String(block + 1) + " Volume Depth";
    }

    /** What block `block`'s phase depth is called on screen. @see insertDepthVolumeDisplayName */
    static juce::String insertDepthPhaseDisplayName(const int block)
    {
        return "Insert " + juce::String(block + 1) + " Phase Depth";
    }

    /** What block `block`'s ratio depth is called on screen. @see insertDepthVolumeDisplayName */
    static juce::String insertDepthRatioDisplayName(const int block)
    {
        return "Insert " + juce::String(block + 1) + " Ratio Depth";
    }

    /**
        What one of block `block`'s generic parameters is called on screen. Both indices are 0-based.

        @param block The block's 0-based index.
        @param index The parameter's 0-based index within the block.
    */
    static juce::String insertParamDisplayName(const int block, const int index)
    {
        return "Insert " + juce::String(block + 1) + " Param " + juce::String(index + 1);
    }

    // The three depths, which are the only insert controls the compact slot face carries. Automatable
    // floats because they are exactly the continuous per-target amounts a producer sweeps, and a
    // percentage because "how much of this effect" is a proportion rather than a quantity in any
    // unit of its own.
    //
    /** The floor every insert depth shares. Nothing, as a percentage. */
    static inline float insertDepthMin = 0.0f;

    /**
        Volume's ceiling, and the one that stays at 100.

        A curve value cannot exceed 1, so `v * (1 + d(c-1))` can only attenuate -- depth past 100 %
        buys no boost and instead drives the volume NEGATIVE below c = 0.9, which is a polarity flip
        rather than a level. The other two targets have somewhere to go; this one does not.
    */
    static inline float insertDepthVolumeMax = 100.0f;

    /**
        Phase's ceiling.

        At 100 % a curve value of 1 is a whole cycle and therefore a no-op, so only the middle of the
        axis does anything -- which is why the phase target read as soft. Ten cycles is enough for
        the curve to wrap repeatedly across the harmonic axis.
    */
    static inline float insertDepthPhaseMax = 1000.0f;

    /**
        Ratio's ceiling.

        ASYMMETRIC BY ACCEPTANCE, not by oversight. The depth is a linear blend, so past 100 % it
        extrapolates: upward it keeps multiplying (1000 % at the top of the curve is about 3.5
        octaves, until Nyquist), downward it crosses zero at depth 200 % and those harmonics are
        silenced, since a negative frequency is not folded back. Exponential depth would be
        symmetric and was rejected -- the dropout is wanted as an effect.
    */
    static inline float insertDepthRatioMax = 1000.0f;

    static inline float insertDepthStep = 0.1f;

    /**
        100, so a freshly placed effect is audible immediately.

        Reverses the original 0. That default was chosen so an effect could be placed and inspected
        without changing the sound, and because it kept every recorded null baseline valid once the
        engine started walking the chain. The first reason lost to the second: an effect that does
        nothing on placement makes a user engage with the idea of a no-op before they hear anything.
        The baselines were re-approved on 2026-09-06 rather than protected.
    */
    static inline float insertDepthDefault = 100.0f;

    /**
        The range every generic insert parameter shares: normalised, continuous, zero by default.

        Continuous rather than stepped because the block does not know what occupies it, and a step
        chosen here would quantise a control belonging to an effect that has not been written yet.
        An effect wanting a stepped control maps the steps itself.
    */
    static inline float insertParamMin = 0.0f;
    static inline float insertParamMax = 1.0f;
    static inline float insertParamDefault = 0.0f;

    /**
        How many decimal places a generic insert parameter prints to.

        Stated rather than derived from a step, because there is no step to derive it from -- the
        same call the harmonic arrays made, for the same reason.
    */
    static constexpr int insertParamDecimals = 3;

    /**
        How a pitch change reaches the running voices.

        SampleAccurate dirty-checks at every segment start (each modulation chunk boundary and each
        MIDI event), which is every point a tuning input can move; Periodic checks at the first
        segment start after pitchRetunePeriodSamples have elapsed. Both exist because the trade-off -- response latency against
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
    static inline PitchUpdateStrategy pitchUpdateStrategy = PitchUpdateStrategy::SampleAccurate;

    /**
        Samples between retunes under Periodic; ignored under SampleAccurate.

        Deliberately a fixed sample count rather than a fraction of the host block, so retune
        behaviour does not change when the user changes their audio device's buffer size.
    */
    static inline int pitchRetunePeriodSamples = 64;

    /**
        What happens when frequencyOffset drives a harmonic to zero or negative frequency:
        false silences that harmonic, true lets it fold back and play at its positive mirror.

        Silence is the default because the fold-back is an aliasing artifact. The switch exists
        so the artifact can be turned on deliberately rather than happening unnoticed.
    */
    static inline bool frequencyOffsetAliasingEnabled = false;
};