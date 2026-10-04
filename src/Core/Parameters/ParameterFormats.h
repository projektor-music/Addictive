/*
  ==============================================================================

    ParameterFormats.h
    Created: 24 Aug 2026 10:04:11pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <atomic>
#include <memory>
#include <optional>

#include "Core/Timing/TempoSource.h"

//==============================================================================
/**
    How a parameter turns into text and back, grouped by the kind of quantity it measures.

    The plugin's rule is that a parameter owns its own presentation -- its unit, how it prints and
    how it parses -- so the popup, the draggable label, the host's parameter list and the
    automation lane all read one source rather than four. This class is that source; the
    registry attaches what it vends to every parameter at construction.

    Header-only and stateless: no owner, no initialization order to reason about. What state a
    parser needs is passed in, not reached for.

    Threading: everything here is called on the message thread, either by the host's typed-entry
    box or by the plugin's own UI.
*/
class ParameterFormats
{
public:
    /** Nothing to construct: this type is a named scope for shared formatting, not an object. */
    ParameterFormats() = delete;

    /**
        A cell holding a parameter's own address, published once the parameter is constructed.

        Exists so a parser can fall back to "leave the value alone". juce::AudioParameterFloat's
        valueFromString is a std::function<float(const String&)> with no failure channel -- it must
        return a number for any input, garbage included -- and the only harmless number to return
        is the value the parameter already holds. Reading that needs the parameter, which does not
        exist yet when its own attributes are being built, and JUCE's attributes are
        constructor-only so it cannot be assigned in afterwards. One word of indirection is what
        breaks the cycle: the attribute factory captures this cell, and the registry fills it in
        immediately after construction.

        Two alternatives were rejected. Snapping to the parameter's **default** is predictable, but
        a typo then silently discards the value that was being edited. Snapping to the range
        **minimum** answers a typo on sustain with -60 dB, which is silence.

        Shared rather than owned because the lambda holding it outlives the factory call that made
        it, and atomic because it is written during construction and read afterwards from the
        message thread.
    */
    using SelfRef = std::shared_ptr<std::atomic<juce::RangedAudioParameter*>>;

    /** A fresh, empty cell. One per parameter -- a parser needs *its own* parameter's value, not a neighbour's. */
    [[nodiscard]] static SelfRef makeSelfRef()
    {
        return std::make_shared<std::atomic<juce::RangedAudioParameter*>>(nullptr);
    }

    /**
        The kinds of quantity a parameter can measure.

        Formatting and parsing vary by quantity rather than by parameter: four times in
        milliseconds behave alike, and "1/8" is meaningful on a time and meaningless on a decibel
        level or a semitone offset. So a registration reads as "this parameter is a time", and the
        four envelope times cannot drift apart from one another by accident.

        Rejected: one universal parser branching on getLabel(). That would make the unit string
        load-bearing logic rather than display text, so renaming a label would silently change how
        the parameter parses.
    */
    enum class Unit
    {
        Milliseconds,
        Decibels,
        Semitones,
        Cents,
        Octaves,
        Hertz,
        Degrees,
        Percent,
        Normalised
    };

    /**
        A `decimals` value that prints two places below 10, one below 100 and none from 100, judged
        on the rounded value, so a field keeps three significant digits however large it grows.
    */
    static constexpr int adaptiveDecimals = -1;

    /**
        Parses `text` as a quantity in `unit`'s own units, or returns nullopt if it cannot.

        The UI's validation entry point: a caller that can refuse bad input -- the plugin's own
        typed-entry popup -- goes through here, where JUCE's valueFromString has to return a number
        regardless of what it was handed.

        Tolerant in three specific ways, and strict everywhere else. Surrounding whitespace is
        trimmed. A trailing run of letters is dropped rather than checked, so `500`, `500ms` and
        `500 ms` agree -- necessary because the fields print their unit, and retyping what you just
        read must work. Anything else that is not a plain number is a refusal, not a zero: `abc`,
        `12ab34` and empty text all return nullopt.

        Note values (`1/8`, `1/4T`, `3/16d`) are accepted only for Unit::Milliseconds; on any other
        unit a fraction is refused rather than silently read as its numerator. `bpm` is used only
        for that form and ignored otherwise.

        On Unit::Decibels only, negative infinity is accepted and read as -60 dB -- `-inf`,
        `-infinity` or `-` followed by U+221E, in any case, with or without a `dB` suffix. That is
        the value the field prints as `-inf`, so retyping what it shows works here too. An unsigned
        `inf` is refused: on a level field it is as likely to mean the ceiling as the floor.

        Does **not** clamp: the result can sit outside the parameter's range, and clamping it is the
        caller's job. Callers that go through a parameter get that for free -- JUCE snaps and clamps
        inside RangedAudioParameter::convertTo0to1().

        @param unit the quantity `text` is being read as.
        @param text the user's input, in any state of tidiness.
        @param bpm  the tempo note values are resolved against; must be positive to be usable.
    */
    [[nodiscard]] static std::optional<double> parse(Unit unit, const juce::String& text, double bpm);

    /**
        Renders `value` (in `unit`'s own units) to `decimals` places, without the unit suffix.

        One unit renders specially today: on Unit::Decibels, -60 dB or below prints as `-inf`, and
        `decimals` does not apply to it. -60 is where juce::Decibels::decibelsToGain(db, -60.0f)
        reaches exactly 0, so a parameter floored there is genuinely silent -- and `-60.00` reads as
        a quiet value, which is the opposite of what the bottom of that fader does.

        Every other unit renders the same way, and the parameter is taken anyway: the three
        functions here are meant to be dispatched on one thing, so a unit that eventually renders
        differently -- a normalised value shown as a percentage, a time that switches to seconds
        past a threshold -- has one obvious place to go rather than a new branch at every call site.

        @param unit     the quantity `value` is expressed in.
        @param value    the value, already denormalised into `unit`'s own units.
        @param decimals places to print; 0 means "as few as the value needs"; adaptiveDecimals picks them from the value's size.
    */
    [[nodiscard]] static juce::String format(Unit unit, double value, int decimals);

    /** The suffix shown after a value in `unit` -- "ms", "dB", "st", "ct", "oct", "Hz", the degree sign, "%", or empty for Normalised. */
    [[nodiscard]] static juce::String label(Unit unit);

    /**
        Attributes for a float parameter measured in milliseconds, note values included.

        The only factory that needs a tempo, and it captures `tempo` by reference: the tempo source
        must outlive every parameter built from it. Nothing enforces that but the order those two
        are declared in.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param tempo    the tempo note values are resolved against, read at parse time.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes milliseconds(const SelfRef& selfRef, const TempoSource& tempo, int decimals);

    /**
        Attributes for a float parameter measured in decibels.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes decibels(const SelfRef& selfRef, int decimals);

    /**
        Attributes for a float parameter measured in semitones.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes semitones(const SelfRef& selfRef, int decimals);

    /**
        Attributes for a float parameter measured in degrees of a cycle.

        Degrees rather than the 0..1 cycle fraction the engine works in, because a phase control is
        read by a producer and 180 is the number they think in. The conversion happens once, at the
        parameter boundary.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes degrees(const SelfRef& selfRef, int decimals);

    /**
        Attributes for a float parameter measured in hertz.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes hertz(const SelfRef& selfRef, int decimals);

    /**
        Attributes for a float parameter measured as a percentage.

        Distinct from normalised() rather than a decoration of it: a percentage carries a suffix and
        a 0..100 scale, where a normalised value carries neither.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes percent(const SelfRef& selfRef, int decimals);

    /**
        Attributes for a unitless float parameter -- one whose own scale is its meaning.

        @param selfRef  this parameter's own cell, read when text cannot be parsed.
        @param decimals places the value prints to.
    */
    [[nodiscard]] static juce::AudioParameterFloatAttributes normalised(const SelfRef& selfRef, int decimals);

    /**
        Attributes for an integer parameter in `unit`.

        Takes no decimal count, because juce::AudioParameterInt builds its own range with an
        interval of 1 and there is no fractional part to print.

        @param selfRef this parameter's own cell, read when text cannot be parsed.
        @param unit    the quantity the integer counts.
    */
    [[nodiscard]] static juce::AudioParameterIntAttributes integerUnit(const SelfRef& selfRef, Unit unit);
};
