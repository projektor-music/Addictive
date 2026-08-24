/*
  ==============================================================================

    ParameterFormatsTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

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
