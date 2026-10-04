/*
  ==============================================================================

    ParameterFormatsTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterFormats.h"
#include "Core/Timing/TempoSource.h"

//==============================================================================

/**
    Covers the grammar a typed value has to survive, and the one behaviour that cannot be seen from
    the grammar alone: what a parameter does when the text is refused.

    The refusal cases carry most of the weight. juce::AudioParameterFloat's valueFromString has no
    failure channel, so every refusal still has to produce a number, and the number chosen is the
    value already there -- which only a real parameter can demonstrate. The four tests at the end
    build real parameters for exactly that reason, rather than to test the free functions again
    through them.

    Not covered: clamping. parse() deliberately does not clamp, and the clamping that does happen
    belongs to juce::RangedAudioParameter rather than to anything here.
*/
class ParameterFormatsTests : public juce::UnitTest
{
public:
    ParameterFormatsTests() : juce::UnitTest("ParameterFormats", "Core") {}

    void runTest() override
    {
        beginTest("every unit round-trips its own format output");
        {
            for (const auto unit : allUnits())
            {
                for (const double value : { -60.0, -12.5, 0.0, 0.25, 87.5, 1000.0 })
                {
                    const juce::String text = ParameterFormats::format(unit, value, 2);
                    const auto parsed = ParameterFormats::parse(unit, text, 120.0);

                    expect(parsed.has_value(), "did not parse back: " + text);

                    if (parsed.has_value())
                        expectWithinAbsoluteError(*parsed, value, 0.005);
                }
            }
        }

        beginTest("every unit round-trips its own format output with its label appended");
        {
            for (const auto unit : allUnits())
            {
                const juce::String text = ParameterFormats::format(unit, -12.5, 2) + " " + ParameterFormats::label(unit);
                const auto parsed = ParameterFormats::parse(unit, text, 120.0);

                expect(parsed.has_value(), "did not parse back: " + text);

                if (parsed.has_value())
                    expectWithinAbsoluteError(*parsed, -12.5, 0.005);
            }
        }

        beginTest("a value, its unit attached, its unit spaced, and padding all read the same");
        {
            for (const auto& text : { "500", "500ms", "500 ms", " 500 ", "  500ms  " })
            {
                const auto parsed = ParameterFormats::parse(ParameterFormats::Unit::Milliseconds, text, 120.0);

                expect(parsed.has_value(), juce::String("did not parse: ") + text);

                if (parsed.has_value())
                    expectWithinAbsoluteError(*parsed, 500.0, 1.0e-9);
            }
        }

        beginTest("text that is not a number is refused rather than read as zero");
        {
            for (const auto& text : { "abc", "", "   ", "ms", "12ab34", "ms500", "1.2.3", "-", "." })
            {
                const auto parsed = ParameterFormats::parse(ParameterFormats::Unit::Milliseconds, text, 120.0);
                expect(! parsed.has_value(), juce::String("should have been refused: ") + text);
            }
        }

        beginTest("a signed, fractional value survives the round trip");
        {
            const auto parsed = ParameterFormats::parse(ParameterFormats::Unit::Decibels, "-12.50 dB", 120.0);

            expect(parsed.has_value());

            if (parsed.has_value())
                expectWithinAbsoluteError(*parsed, -12.5, 1.0e-9);
        }

        beginTest("the standard note values land where they should at 120 BPM");
        {
            expectNoteValue("1/1", 120.0, 2000.0);
            expectNoteValue("1/4", 120.0, 500.0);
            expectNoteValue("1/8", 120.0, 250.0);
            expectNoteValue("1/16", 120.0, 125.0);
        }

        beginTest("a triplet is two thirds and a dot is one and a half");
        {
            expectNoteValue("1/4T", 120.0, 1000.0 / 3.0);
            expectNoteValue("1/2d", 120.0, 1500.0);
            expectNoteValue("1/8T", 120.0, 500.0 / 3.0);
            expectNoteValue("1/4d", 120.0, 750.0);
        }

        beginTest("markers are case-insensitive");
        {
            expectNoteValue("1/4t", 120.0, 1000.0 / 3.0);
            expectNoteValue("1/4T", 120.0, 1000.0 / 3.0);
            expectNoteValue("1/2D", 120.0, 1500.0);
            expectNoteValue("1/2d", 120.0, 1500.0);
        }

        beginTest("any fraction works, not only the standard divisions");
        {
            // The claim the general grammar was chosen for: 3/16 is a dotted eighth, and nobody had
            // to add it to a table for it to work.
            expectNoteValue("3/16", 120.0, 375.0);
            expectNoteValue("5/8", 120.0, 1250.0);
            expectNoteValue("7/32", 120.0, 437.5);
        }

        beginTest("note values scale with the tempo");
        {
            expectNoteValue("1/8", 140.0, 60000.0 / 140.0 * 4.0 / 8.0);
            expectNoteValue("1/4", 60.0, 1000.0);
            expectNoteValue("1/4", 240.0, 250.0);
        }

        beginTest("a malformed fraction is refused, division by zero included");
        {
            for (const auto& text : { "1/0", "/8", "1/", "1/8x", "1 / 8", "1/8.5", "a/b" })
            {
                const auto parsed = ParameterFormats::parse(ParameterFormats::Unit::Milliseconds, text, 120.0);
                expect(! parsed.has_value(), juce::String("should have been refused: ") + text);
            }
        }

        beginTest("a note value is refused on every unit that is not a duration");
        {
            for (const auto unit : allUnits())
            {
                if (unit == ParameterFormats::Unit::Milliseconds)
                    continue;

                // Refused rather than read as its numerator, which is what a bare getDoubleValue()
                // would have done with it.
                expect(! ParameterFormats::parse(unit, "1/8", 120.0).has_value());
                expect(! ParameterFormats::parse(unit, "3/16", 120.0).has_value());
            }
        }

        beginTest("a tempo of zero refuses a note value instead of dividing by it");
        {
            expect(! ParameterFormats::parse(ParameterFormats::Unit::Milliseconds, "1/8", 0.0).has_value());
        }

        beginTest("every unit's label is the one the fields print");
        {
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Milliseconds), juce::String("ms"));
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Decibels), juce::String("dB"));
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Semitones), juce::String("st"));
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Cents), juce::String("ct"));
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Octaves), juce::String("oct"));
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Hertz), juce::String("Hz"));
            expectEquals(ParameterFormats::label(ParameterFormats::Unit::Normalised), juce::String());
        }

        beginTest("format prints the requested number of decimals");
        {
            expectEquals(ParameterFormats::format(ParameterFormats::Unit::Decibels, -12.0, 2), juce::String("-12.00"));
            expectEquals(ParameterFormats::format(ParameterFormats::Unit::Milliseconds, 80.0, 1), juce::String("80.0"));
            expectEquals(ParameterFormats::format(ParameterFormats::Unit::Normalised, 0.5, 3), juce::String("0.500"));
            expectEquals(ParameterFormats::format(ParameterFormats::Unit::Octaves, 2.0, 0), juce::String("2"));
        }

        beginTest("adaptive decimals print two places under 10, one under 100 and none from 100");
        {
            const auto ms = ParameterFormats::Unit::Milliseconds;
            const auto adaptive = ParameterFormats::adaptiveDecimals;

            expectEquals(ParameterFormats::format(ms, 0.0, adaptive), juce::String("0.00"));
            expectEquals(ParameterFormats::format(ms, 5.256, adaptive), juce::String("5.26"));
            expectEquals(ParameterFormats::format(ms, 9.996, adaptive), juce::String("10.0"));
            expectEquals(ParameterFormats::format(ms, 45.26, adaptive), juce::String("45.3"));
            expectEquals(ParameterFormats::format(ms, 99.96, adaptive), juce::String("100"));
            expectEquals(ParameterFormats::format(ms, 450.4, adaptive), juce::String("450"));
            expectEquals(ParameterFormats::format(ms, 16000.0, adaptive), juce::String("16000"));
        }

        beginTest("a float parameter prints its value and its unit, and reads both back");
        {
            const auto selfRef = ParameterFormats::makeSelfRef();
            auto parameter = makeFloatParameter(selfRef, ParameterFormats::decibels(selfRef, 2));

            // getText/getValueForText/getValue are private overrides on AudioParameterFloat -- JUCE
            // means them to be reached through the base interface a host holds, so that is what the
            // test holds too.
            juce::AudioProcessorParameter& hostView = *parameter;

            expectEquals(parameter->getLabel(), juce::String("dB"));
            expectEquals(hostView.getText(hostView.getValue(), 0), juce::String("-12.00"));

            hostView.setValueNotifyingHost(hostView.getValueForText("-6 dB"));
            expectWithinAbsoluteError(parameter->get(), -6.0f, 0.01f);
        }

        beginTest("unparseable text leaves a float parameter's value where it was");
        {
            const auto selfRef = ParameterFormats::makeSelfRef();
            auto parameter = makeFloatParameter(selfRef, ParameterFormats::decibels(selfRef, 2));
            juce::AudioProcessorParameter& hostView = *parameter;

            hostView.setValueNotifyingHost(hostView.getValueForText("-6"));
            const float before = parameter->get();

            // A tolerance rather than exact equality, because the value goes out through
            // convertTo0to1 and back through convertFrom0to1 every time. What is being caught is a
            // jump to the default or to the range floor -- 54 dB away, not a last-bit wobble.
            for (const auto& text : { "abc", "", "1/8", "not a number" })
            {
                hostView.setValueNotifyingHost(hostView.getValueForText(text));
                expectWithinAbsoluteError(parameter->get(), before, 0.01f, juce::String("moved on: ") + text);
            }
        }

        beginTest("a millisecond parameter reads a note value at the cached tempo");
        {
            TempoSource tempo;
            const auto selfRef = ParameterFormats::makeSelfRef();

            juce::NormalisableRange<float> range(0.0f, 16000.0f, 0.01f);
            auto parameter = std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("time"), "Time", range, 100.0f,
                                                                        ParameterFormats::milliseconds(selfRef, tempo, 2));
            selfRef->store(parameter.get());
            juce::AudioProcessorParameter& hostView = *parameter;

            expectEquals(parameter->getLabel(), juce::String("ms"));

            // Never fed a playhead, so the fallback tempo is what a note value resolves against.
            hostView.setValueNotifyingHost(hostView.getValueForText("1/8"));
            expectWithinAbsoluteError(parameter->get(), 250.0f, 0.01f);

            hostView.setValueNotifyingHost(hostView.getValueForText("80 ms"));
            expectWithinAbsoluteError(parameter->get(), 80.0f, 0.01f);
        }

        beginTest("an integer parameter prints and parses without a decimal point");
        {
            const auto selfRef = ParameterFormats::makeSelfRef();
            auto parameter = std::make_unique<juce::AudioParameterInt>(juce::ParameterID("cent"), "Cent", -100, 100, 0,
                                                                       ParameterFormats::integerUnit(selfRef, ParameterFormats::Unit::Cents));
            selfRef->store(parameter.get());
            juce::AudioProcessorParameter& hostView = *parameter;

            expectEquals(parameter->getLabel(), juce::String("ct"));
            expectEquals(hostView.getText(hostView.getValue(), 0), juce::String("0"));

            hostView.setValueNotifyingHost(hostView.getValueForText("-37 ct"));
            expectEquals(parameter->get(), -37);
            expectEquals(hostView.getText(hostView.getValue(), 0), juce::String("-37"));

            // Refused, so the value stays; a note value has no meaning in cents.
            hostView.setValueNotifyingHost(hostView.getValueForText("1/8"));
            expectEquals(parameter->get(), -37);
        }

        beginTest("a decibel floor prints as an infinity, and only at the floor");
        {
            using Unit = ParameterFormats::Unit;

            expectEquals(ParameterFormats::format(Unit::Decibels, -60.0, 2), juce::String("-inf"));

            // One step above still prints as a number. Without this the case would also pass if
            // every decibel value had started printing "-inf".
            expectEquals(ParameterFormats::format(Unit::Decibels, -59.99, 2), juce::String("-59.99"));
            expectEquals(ParameterFormats::format(Unit::Decibels, 0.0, 2), juce::String("0.00"));

            // Below the floor is unreachable through a parameter, which clamps -- but format() takes
            // a bare double, so it has to answer something sane rather than "-70.00".
            expectEquals(ParameterFormats::format(Unit::Decibels, -70.0, 2), juce::String("-inf"));
        }

        beginTest("no other unit turns its own floor into an infinity");
        {
            for (const auto unit : allUnits())
            {
                if (unit == ParameterFormats::Unit::Decibels)
                    continue;

                expectEquals(ParameterFormats::format(unit, -60.0, 2), juce::String("-60.00"),
                             "unit " + ParameterFormats::label(unit) + " borrowed the decibel case");
            }
        }

        beginTest("the spellings of negative infinity a decibel field accepts");
        {
            using Unit = ParameterFormats::Unit;

            for (const auto* text : { "-inf", "-INF", "-inf dB", "-infdb", "-infinity", "-Infinity dB" })
            {
                const auto parsed = ParameterFormats::parse(Unit::Decibels, text, 120.0);

                expect(parsed.has_value(), juce::String("did not parse: ") + text);

                if (parsed.has_value())
                    expectWithinAbsoluteError(*parsed, -60.0, 1.0e-9);
            }

            // The unicode sign, on input only -- the field never prints it.
            const auto unicodeParsed = ParameterFormats::parse(Unit::Decibels,
                                                               "-" + juce::String::charToString(0x221e), 120.0);
            expect(unicodeParsed.has_value(), "the unicode infinity sign was refused");

            // Unsigned is refused on purpose: on a level field it is as likely to mean the ceiling.
            expect(! ParameterFormats::parse(Unit::Decibels, "inf", 120.0).has_value());
            expect(! ParameterFormats::parse(Unit::Decibels, "+inf", 120.0).has_value());

            // And it means nothing on any other unit, so it must not be read as a number there.
            expect(! ParameterFormats::parse(Unit::Milliseconds, "-inf", 120.0).has_value());
            expect(! ParameterFormats::parse(Unit::Hertz, "-inf", 120.0).has_value());
        }

        beginTest("every decibel parameter's floor is the value that prints as an infinity");
        {
            // The link the format code cannot make itself: it states -60 as a fact about the decibel
            // scale rather than reading it from any parameter, so this is what stops a parameter
            // being declared with a different floor and quietly never showing silence.
            using Unit = ParameterFormats::Unit;

            expectEquals(ParameterFormats::format(Unit::Decibels, ParameterConfigs::ampEnvSustainMinDb, 2),
                         juce::String("-inf"), "ampEnvSustain's floor no longer reads as silence");
            expectEquals(ParameterFormats::format(Unit::Decibels, ParameterConfigs::oscVolumeMinDb, 2),
                         juce::String("-inf"), "oscVolume's floor no longer reads as silence");

            // Both floors must also actually BE silence, which is the property the printed text
            // claims. juce::Decibels::decibelsToGain returns exactly 0 at the floor it is given.
            expectEquals(juce::Decibels::decibelsToGain(ParameterConfigs::ampEnvSustainMinDb,
                                                        ParameterConfigs::ampEnvSustainMinDb), 0.0f);
            expectEquals(juce::Decibels::decibelsToGain(ParameterConfigs::oscVolumeMinDb,
                                                        ParameterConfigs::oscVolumeMinDb), 0.0f);
        }
    }

private:
    /** Every Unit, so a case added to the enum shows up as an untested one rather than silently passing. */
    static std::vector<ParameterFormats::Unit> allUnits()
    {
        return { ParameterFormats::Unit::Milliseconds,
                 ParameterFormats::Unit::Decibels,
                 ParameterFormats::Unit::Semitones,
                 ParameterFormats::Unit::Cents,
                 ParameterFormats::Unit::Octaves,
                 ParameterFormats::Unit::Hertz,
                 ParameterFormats::Unit::Normalised };
    }

    /** A decibel-ranged parameter sitting at -12, with its own cell published the way the registry does. */
    static std::unique_ptr<juce::AudioParameterFloat> makeFloatParameter(const ParameterFormats::SelfRef& selfRef,
                                                                        const juce::AudioParameterFloatAttributes& attributes)
    {
        juce::NormalisableRange<float> range(-60.0f, 0.0f, 0.01f);
        auto parameter = std::make_unique<juce::AudioParameterFloat>(juce::ParameterID("level"), "Level", range, -12.0f, attributes);
        selfRef->store(parameter.get());

        return parameter;
    }

    /** Asserts a note value's duration, naming the text in the failure so a sweep stays readable. */
    void expectNoteValue(const juce::String& text, double bpm, double expectedMs)
    {
        const auto parsed = ParameterFormats::parse(ParameterFormats::Unit::Milliseconds, text, bpm);

        expect(parsed.has_value(), "did not parse: " + text);

        if (parsed.has_value())
            expectWithinAbsoluteError(*parsed, expectedMs, 1.0e-9, text + " at " + juce::String(bpm) + " BPM");
    }
};

static ParameterFormatsTests parameterFormatsTests;
