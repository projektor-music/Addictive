/*
  ==============================================================================

    EffectsDspTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DelayTimeMapping.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/SvfCore.h"

#include <cmath>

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

        using Response = SvfCore::Response;
        constexpr double fs = 48000.0;

        beginTest("SVF low pass is 3 dB down at its cutoff");
        {
            expectWithinAbsoluteError(SvfCore::magnitudeDb(Response::LowPass, 1000.0, 0.7071, 0.0, fs, 1000.0), -3.01, 0.05);

            SvfCore filter;
            filter.setup(Response::LowPass, 1000.0, 0.7071, 0.0, fs);
            expectWithinAbsoluteError(steadyStateGainDb(filter, 1000.0, fs),
                                      SvfCore::magnitudeDb(Response::LowPass, 1000.0, 0.7071, 0.0, fs, 1000.0), 0.1);
        }

        beginTest("SVF bell reaches its gain at its centre");
        {
            expectWithinAbsoluteError(SvfCore::magnitudeDb(Response::Bell, 2000.0, 1.0, 6.0, fs, 2000.0), 6.0, 0.01);

            SvfCore filter;
            filter.setup(Response::Bell, 2000.0, 1.0, 6.0, fs);
            expectWithinAbsoluteError(steadyStateGainDb(filter, 2000.0, fs), 6.0, 0.1);
        }

        beginTest("SVF notch is deep at its centre");
        {
            expect(SvfCore::magnitudeDb(Response::Notch, 1000.0, 1.0, 0.0, fs, 1000.0) < -60.0);
        }

        beginTest("SVF shelves reach their gain far from the corner");
        {
            expectWithinAbsoluteError(SvfCore::magnitudeDb(Response::LowShelf, 1000.0, 0.7071, 6.0, fs, 20.0), 6.0, 0.2);
            expectWithinAbsoluteError(SvfCore::magnitudeDb(Response::HighShelf, 1000.0, 0.7071, 6.0, fs, 15000.0), 6.0, 0.2);
        }

        beginTest("SVF band pass peaks at 0 dB and the all pass is flat");
        {
            expectWithinAbsoluteError(SvfCore::magnitudeDb(Response::BandPass, 1000.0, 2.0, 0.0, fs, 1000.0), 0.0, 0.01);

            for (const double hz : { 100.0, 1000.0, 10000.0 })
                expectWithinAbsoluteError(SvfCore::magnitudeDb(Response::AllPass, 1000.0, 0.7071, 0.0, fs, hz), 0.0, 0.01);
        }
    }

private:
    /** 2 s of a unit sine at `hz` through `filter`; 20 log10 of the last 0.5 s's RMS x sqrt 2. */
    static double steadyStateGainDb(SvfCore& filter, const double hz, const double fs)
    {
        const int total = (int) (2.0 * fs);
        const int measured = (int) (0.5 * fs);
        double sumSquares = 0.0;

        filter.reset();

        for (int n = 0; n < total; ++n)
        {
            const float y = filter.process((float) std::sin(juce::MathConstants<double>::twoPi * hz * (double) n / fs));

            if (n >= total - measured)
                sumSquares += (double) y * (double) y;
        }

        return 20.0 * std::log10(std::sqrt(sumSquares / (double) measured) * std::sqrt(2.0));
    }
};

static EffectsDspTests effectsDspTests;
