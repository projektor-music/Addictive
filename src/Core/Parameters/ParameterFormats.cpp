/*
  ==============================================================================

    ParameterFormats.cpp
    Created: 24 Aug 2026 10:04:11pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ParameterFormats.h"

//==============================================================================

namespace
{
    /**
        The decibel value that means silence rather than "very quiet".

        Not a display threshold picked for looks: juce::Decibels::decibelsToGain(db, -60.0f) returns
        exactly 0 at -60, so a parameter floored here is genuinely silent and a reader is entitled to
        see an infinity. It is restated rather than read from ParameterConfigs because it is a fact
        about the decibel *scale* as this plugin presents it, not about any one parameter -- the
        agreement between this and each dB parameter's floor is held by a unit test instead.
    */
    constexpr double silenceFloorDb = -60.0;

    /** What silence prints as. ASCII on purpose, so a user can retype what the field shows. */
    const juce::String silenceText = "-inf";

    /** U+221E, accepted on input only. Named rather than written inline so no source file has to be
        read as anything but ASCII to be edited safely. */
    constexpr juce::juce_wchar infinitySign = 0x221e;

    /**
        Whether `text` is one of the spellings of negative infinity a decibel field accepts.

        Wider on input than on output: the field only ever prints "-inf", but a user may reasonably
        type the unicode sign or the whole word, and may retype the unit suffix along with it the way
        every other decibel value tolerates. Anything unsigned is refused -- a bare "inf" on a level
        field is as likely to mean the ceiling as the floor, and guessing would be worse than a
        refusal the caller can show.
    */
    bool isSilenceText(const juce::String& text)
    {
        juce::String cleaned = text.toLowerCase().removeCharacters(" ");

        if (cleaned.endsWith("db"))
            cleaned = cleaned.dropLastCharacters(2);

        return cleaned == "-inf" || cleaned == "-infinity"
            || cleaned == "-" + juce::String::charToString(infinitySign);
    }

    /**
        Whether `text` is a plain number and nothing else: an optional sign, digits, at most one
        decimal point.

        Stricter than "does it contain a digit", on purpose. juce::String::getDoubleValue() answers
        0 for anything it cannot read, so `12ab34` and `ms500` would otherwise both come back as a
        value the user never typed -- and a silent wrong number is worse than a refusal the caller
        can show.
    */
    bool isNumericText(const juce::String& text)
    {
        int index = 0;
        const int end = text.length();

        if (index < end && (text[index] == '+' || text[index] == '-'))
            ++index;

        int digits = 0;
        int decimalPoints = 0;

        for (; index < end; ++index)
        {
            const auto character = text[index];

            if (juce::CharacterFunctions::isDigit(character))
            {
                ++digits;
                continue;
            }

            if (character == '.' && ++decimalPoints == 1)
                continue;

            return false;
        }

        return digits > 0;
    }

    /** Reads a plain number, dropping any unit the user retyped along with it. */
    std::optional<double> parseNumber(const juce::String& text)
    {
        juce::String number = text;

        // Dropped rather than checked against the expected unit: the fields print their unit, so
        // retyping what they show is the common case, and "500 dB" into a time field is a slip of
        // attention rather than a request for decibels.
        while (number.isNotEmpty() && juce::CharacterFunctions::isLetter(number.getLastCharacter()))
            number = number.dropLastCharacters(1);

        number = number.trim();

        if (! isNumericText(number))
            return std::nullopt;

        return number.getDoubleValue();
    }

    /**
        Reads a note value -- digits, a slash, digits, an optional triplet or dotted marker -- as a
        duration in milliseconds.

        Any fraction is accepted rather than a fixed table of standard divisions, so `3/16` (a
        dotted-eighth feel) works without anybody maintaining a list, and there is no table to keep
        in step with anything.

        No time signature is involved: a whole note is four beats in 3/4 exactly as in 4/4, because
        note values are absolute durations rather than bar-relative ones.
    */
    std::optional<double> parseNoteValue(const juce::String& text, double bpm)
    {
        int index = 0;
        const int end = text.length();

        const int numeratorStart = index;

        while (index < end && juce::CharacterFunctions::isDigit(text[index]))
            ++index;

        if (index == numeratorStart)
            return std::nullopt;

        const int numerator = text.substring(numeratorStart, index).getIntValue();

        if (index >= end || text[index] != '/')
            return std::nullopt;

        ++index;
        const int denominatorStart = index;

        while (index < end && juce::CharacterFunctions::isDigit(text[index]))
            ++index;

        if (index == denominatorStart)
            return std::nullopt;

        const int denominator = text.substring(denominatorStart, index).getIntValue();

        double markerMultiplier = 1.0;

        if (index < end)
        {
            const auto marker = juce::CharacterFunctions::toLowerCase(text[index]);

            if (marker == 't')
                markerMultiplier = 2.0 / 3.0;
            else if (marker == 'd')
                markerMultiplier = 3.0 / 2.0;
            else
                return std::nullopt;

            ++index;
        }

        // The caller trimmed, so anything left here is genuine trailing junk rather than a space.
        if (index != end)
            return std::nullopt;

        // A refusal, not a division: an unfinished "1/0" is one keystroke away from "1/8" and must
        // not become an infinity on its way there.
        if (denominator == 0 || bpm <= 0.0)
            return std::nullopt;

        const double wholeNoteMs = 60000.0 / bpm * 4.0;

        return wholeNoteMs * (double) numerator / (double) denominator * markerMultiplier;
    }

    /** A parameter's current value in its own units, or 0 for a cell that was never published. */
    float currentFloatValue(const ParameterFormats::SelfRef& selfRef)
    {
        // Null only if a parameter was built without going through the registry's makeParameter().
        // Zero is then the least harmful answer: it snaps to whichever end of the range is nearest.
        if (auto* parameter = selfRef->load())
            return parameter->convertFrom0to1(parameter->getValue());

        return 0.0f;
    }

    /** As above, rounded for an integer parameter. */
    int currentIntValue(const ParameterFormats::SelfRef& selfRef)
    {
        if (auto* parameter = selfRef->load())
            return juce::roundToInt(parameter->convertFrom0to1(parameter->getValue()));

        return 0;
    }

    /**
        The shared body of every float factory: label, printer, and a parser that falls back to the
        value already there.

        `tempo` may be null, for the units where a note value is meaningless anyway. It is a raw
        pointer rather than a reference so one function can serve both cases; the reference-taking
        public factory is what states the lifetime requirement.
    */
    juce::AudioParameterFloatAttributes floatAttributes(const ParameterFormats::SelfRef& selfRef,
                                                        ParameterFormats::Unit unit,
                                                        int decimals,
                                                        const TempoSource* tempo)
    {
        return juce::AudioParameterFloatAttributes()
            .withLabel(ParameterFormats::label(unit))
            .withStringFromValueFunction([unit, decimals](float value, int)
            {
                return ParameterFormats::format(unit, (double) value, decimals);
            })
            .withValueFromStringFunction([selfRef, unit, tempo](const juce::String& text)
            {
                const double bpm = tempo != nullptr ? tempo->getBpmOrFallback() : TempoSource::fallbackBpm;

                // Returned unclamped on purpose. JUCE puts this straight through
                // RangedAudioParameter::convertTo0to1(), which snaps to the range's interval and
                // clamps to its ends -- clamping again here would only hide where that happens.
                if (const auto parsed = ParameterFormats::parse(unit, text, bpm))
                    return (float) *parsed;

                return currentFloatValue(selfRef);
            });
    }
}

std::optional<double> ParameterFormats::parse(Unit unit, const juce::String& text, double bpm)
{
    const juce::String trimmed = text.trim();

    // Checked before parseNumber, which could not read it anyway: that function strips a trailing
    // run of letters, so "-inf" arrives there as a bare "-" and is refused. Confined to decibels
    // because an infinity means nothing on a time, a pitch or a normalised value.
    if (unit == Unit::Decibels && isSilenceText(trimmed))
        return silenceFloorDb;

    // Every slash is routed here, not just well-formed ones. A slash means a fraction was intended,
    // and a fraction only means something as a duration -- so this is what stops "1/8" quietly
    // becoming 1 on a decibel field, and "5/" quietly becoming 5 on a time one.
    if (trimmed.containsChar('/'))
    {
        if (unit != Unit::Milliseconds)
            return std::nullopt;

        return parseNoteValue(trimmed, bpm);
    }

    return parseNumber(trimmed);
}

juce::String ParameterFormats::format(Unit unit, double value, int decimals)
{
    // The one place a unit currently changes what a value looks like. A decibel field that bottoms
    // out at true silence must say so: "-60.00" reads as a quiet value, and the difference between
    // quiet and silent is exactly what a user checks a fader's bottom for.
    if (unit == Unit::Decibels && value <= silenceFloorDb)
        return silenceText;

    if (decimals == adaptiveDecimals)
    {
        const double magnitude = std::abs(value);

        if (std::round(magnitude * 100.0) < 1000.0)
            return juce::String(value, 2);

        if (std::round(magnitude * 10.0) < 1000.0)
            return juce::String(value, 1);

        // juce::String(value, 0) would fall back to the default format, so a whole number is printed as an integer.
        return juce::String(juce::roundToInt(value));
    }

    return juce::String(value, decimals);
}

juce::String ParameterFormats::label(Unit unit)
{
    switch (unit)
    {
        case Unit::Milliseconds: return "ms";
        case Unit::Decibels:     return "dB";
        case Unit::Semitones:    return "st";
        case Unit::Cents:        return "ct";
        case Unit::Octaves:      return "oct";
        case Unit::Hertz:        return "Hz";

        // Built from its code point rather than typed into the source. Every other suffix here is
        // ASCII, so this is the one string whose bytes would depend on the file's encoding -- and a
        // source file that has to be saved as UTF-8 to render a label correctly is a trap that
        // shows up as a mojibake suffix rather than as a build error.
        case Unit::Degrees:      return juce::String::charToString((juce_wchar) 0x00b0);

        case Unit::Percent:      return "%";
        case Unit::Normalised:   return {};
    }

    return {};
}

juce::AudioParameterFloatAttributes ParameterFormats::milliseconds(const SelfRef& selfRef, const TempoSource& tempo, int decimals)
{
    return floatAttributes(selfRef, Unit::Milliseconds, decimals, &tempo);
}

juce::AudioParameterFloatAttributes ParameterFormats::decibels(const SelfRef& selfRef, int decimals)
{
    return floatAttributes(selfRef, Unit::Decibels, decimals, nullptr);
}

juce::AudioParameterFloatAttributes ParameterFormats::semitones(const SelfRef& selfRef, int decimals)
{
    return floatAttributes(selfRef, Unit::Semitones, decimals, nullptr);
}

juce::AudioParameterFloatAttributes ParameterFormats::degrees(const SelfRef& selfRef, int decimals)
{
    return floatAttributes(selfRef, Unit::Degrees, decimals, nullptr);
}

juce::AudioParameterFloatAttributes ParameterFormats::hertz(const SelfRef& selfRef, int decimals)
{
    return floatAttributes(selfRef, Unit::Hertz, decimals, nullptr);
}

juce::AudioParameterFloatAttributes ParameterFormats::percent(const SelfRef& selfRef, int decimals)
{
    return floatAttributes(selfRef, Unit::Percent, decimals, nullptr);
}

juce::AudioParameterFloatAttributes ParameterFormats::normalised(const SelfRef& selfRef, int decimals)
{
    return floatAttributes(selfRef, Unit::Normalised, decimals, nullptr);
}

juce::AudioParameterIntAttributes ParameterFormats::integerUnit(const SelfRef& selfRef, Unit unit)
{
    return juce::AudioParameterIntAttributes()
        .withLabel(label(unit))
        .withStringFromValueFunction([](int value, int)
        {
            // The integer overload rather than format(), which would route an exact value through a
            // double on its way to text for no gain. What the two paths share is the parser and the
            // label, which is where a disagreement would actually show.
            return juce::String(value);
        })
        .withValueFromStringFunction([selfRef, unit](const juce::String& text)
        {
            // The tempo is a formality here: none of the integer units measures a duration, so
            // parse() refuses a note value before it ever looks at this.
            if (const auto parsed = parse(unit, text, TempoSource::fallbackBpm))
                return juce::roundToInt(*parsed);

            return currentIntValue(selfRef);
        });
}
