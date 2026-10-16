/*
  ==============================================================================

    EffectsDspTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DelayTimeMapping.h"
#include "Core/Parameters/EffectConfigs.h"

//==============================================================================
/**
    The effects' DSP math whose answer does not depend on how it is implemented.

    Starts with the delay's time mapping: what one 0..1 Time value means in each time mode, and that
    its text survives a round trip in every mode.
*/
class EffectsDspTests : public juce::UnitTest
{
public:
    EffectsDspTests() : juce::UnitTest("Effects DSP", "Core") {}

    void runTest() override
    {
        constexpr double bpm = 120.0, sampleRate = 48000.0, tolerance = 1.0e-6;

        beginTest("Delay time reads 250 ms, 1/8, 256 samples and 220 Hz at its centre");
        {
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Milliseconds, 0.5f, bpm, sampleRate), 0.25, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Synced, 0.5f, bpm, sampleRate), 0.25, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Samples, 0.5f, bpm, sampleRate), 256.0 / sampleRate, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Frequency, 0.5f, bpm, sampleRate), 1.0 / 220.0, tolerance);
        }

        beginTest("Delay time reaches each mode's bounds");
        {
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Milliseconds, 0.0f, bpm, sampleRate), 0.0001, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Milliseconds, 1.0f, bpm, sampleRate), 5.0, tolerance);

            // 1/64T is two thirds of a sixteenth of a beat; 4 Bars is sixteen beats, 8 s at 120 BPM.
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Synced, 0.0f, bpm, sampleRate),
                                      (4.0 / 64.0) * (2.0 / 3.0) * 60.0 / bpm, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Synced, 1.0f, bpm, sampleRate), 8.0, tolerance);

            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Samples, 0.0f, bpm, sampleRate), 1.0 / sampleRate, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Samples, 1.0f, bpm, sampleRate), 4096.0 / sampleRate, tolerance);

            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Frequency, 0.0f, bpm, sampleRate), 0.1, tolerance);
            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Frequency, 1.0f, bpm, sampleRate), 1.0 / 5000.0, tolerance);

            expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Synced, 1.0f, 20.0, sampleRate),
                                      DelayTimeMapping::maxSeconds, tolerance);
        }

        beginTest("Delay time text round-trips in every mode");
        {
            for (const auto mode : { DelayTimeMode::Milliseconds, DelayTimeMode::Synced,
                                     DelayTimeMode::Samples, DelayTimeMode::Frequency })
            {
                for (const float value : { 0.0f, 0.25f, 0.5f, 0.75f, 1.0f })
                {
                    const auto text = DelayTimeMapping::format(mode, value);
                    const auto parsed = DelayTimeMapping::parse(mode, text);

                    expect(parsed.has_value(), "could not read back " + text);

                    if (! parsed.has_value())
                        continue;

                    // Within the display's rounding means the parsed value prints the same text.
                    expectEquals(DelayTimeMapping::format(mode, *parsed), text);

                    if (mode == DelayTimeMode::Synced)
                        expectEquals(DelayTimeMapping::divisionIndex(*parsed), DelayTimeMapping::divisionIndex(value));
                }
            }
        }
    }
};

static EffectsDspTests effectsDspTests;
