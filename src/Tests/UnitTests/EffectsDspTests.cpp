/*
  ==============================================================================

    EffectsDspTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include <memory>

#include <complex>

#include "Core/Parameters/DelayTimeMapping.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Chorus/ChorusCore.h"
#include "Effects/Compressor/CompressorCurve.h"
#include "Effects/Delay/DelayCore.h"
#include "Effects/Distortion/DistortionShapers.h"
#include "Effects/Canvas/EffectUi.h"
#include "Effects/Reverb/ReverbCore.h"
#include "Effects/Reverb/ReverbVoicings.h"
#include "Effects/Dsp/GranularPitchShifter.h"
#include "Effects/Dsp/SvfCore.h"
#include "Effects/Eq/EqBand.h"
#include "Effects/Dsp/FilterResponse.h"
#include "Effects/Filter/FilterEffect.h"
#include "Generate/Overtone/Inserts/DisperserInsert.h"
#include "Generate/Overtone/Inserts/FilterInsert.h"

#include <algorithm>
#include <cmath>
#include <vector>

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
        beginTest("FilterResponse is the product of the pole and every stage, at every type and slope");
        {
            constexpr double sampleRate = 44100.0, cutoff = 1200.0;
            constexpr float resonance = 30.0f, peakDb = 9.0f;

            for (const auto type : { FilterType::LowPass, FilterType::HighPass, FilterType::BandPass, FilterType::Notch, FilterType::Peak })
            {
                for (const auto slope : FilterResponse::slopesFor(type))
                {
                    const FilterResponse filter(type, slope, cutoff, resonance, peakDb, sampleRate);
                    const double gainDb = type == FilterType::Peak ? FilterResponse::stageGainDb(slope, peakDb) : 0.0;

                    for (int step = 0; step < 200; ++step)
                    {
                        const double hz = 20.0 * std::pow(1000.0, (double) step / 199.0);

                        std::complex<double> expected = 1.0;

                        if (FilterResponse::usesPole(slope))
                            expected *= OnePoleTpt::response(type == FilterType::HighPass, cutoff, sampleRate, hz);

                        for (int stage = 0; stage < FilterResponse::stageCount(slope); ++stage)
                        {
                            const auto [response, q] = FilterResponse::stageSetup(type, slope, stage, resonance);
                            expected *= SvfCore::response(response, cutoff, q, gainDb, sampleRate, hz);
                        }

                        expectWithinAbsoluteError(std::abs(filter.at(hz) - expected), 0.0, 1.0e-9);
                    }
                }
            }
        }

        beginTest("a disperser stage falls from 0 to -2 pi, and only ever touches phase");
        {
            constexpr double sampleRate = 44100.0, frequency = 800.0, q = 2.0;

            double previous = 0.0;

            for (int step = 0; step < 400; ++step)
            {
                const double phase = DisperserInsert::stagePhase(frequency, q, sampleRate, 5.0 * std::pow(4000.0, (double) step / 399.0));

                expect(phase <= previous + 1.0e-9, "the stage's phase rose");
                previous = phase;
            }

            expectWithinAbsoluteError(DisperserInsert::stagePhase(frequency, q, sampleRate, 1.0), 0.0, 0.01);
            expectWithinAbsoluteError(DisperserInsert::stagePhase(frequency, q, sampleRate, frequency), -juce::MathConstants<double>::pi, 0.001);
            expectWithinAbsoluteError(DisperserInsert::stagePhase(frequency, q, sampleRate, 22000.0), -juce::MathConstants<double>::twoPi, 0.05);

            auto hz = std::make_unique<std::array<double, Constants::harmonicAmount>>();
            auto gains = std::make_unique<std::array<float, Constants::harmonicAmount>>();
            auto phases = std::make_unique<std::array<float, Constants::harmonicAmount>>();
            auto onsets = std::make_unique<std::array<float, Constants::harmonicAmount>>();

            (*hz)[0] = 40.0;
            (*hz)[1] = 8000.0;

            const VoiceResponseInput input { *hz, 2, sampleRate, 60.0 };

            InsertParams params;
            params.values[DisperserInsert::Frequency] = (float) (std::log(frequency / 20.0) / std::log(1000.0));
            params.values[DisperserInsert::Pinch] = 0.2f;

            const auto run = [&](const InsertDepths depths)
            {
                gains->fill(1.0f);
                phases->fill(0.0f);
                onsets->fill(0.0f);
                VoiceResponse response { *gains, *phases, *onsets };
                DisperserInsert().applyToVoice(input, depths, params, response);
            };

            run({ 0.0f, 0.0f, 0.0f });

            expectEquals((*phases)[1], 0.0f, "Amount 0 moved a phase");

            run({ 0.0f, 1.0f, 0.0f });

            expectEquals((*gains)[1], 1.0f, "the disperser touched a volume");
            expect((*phases)[1] < (*phases)[0], "a harmonic above Frequency was not delayed more");

            run({ 0.0f, 1.0f, 0.0f, true });

            expectEquals((*phases)[1], 0.0f, "Phase Cycles still moved a phase");
            expect((*onsets)[1] > (*onsets)[0] + 1.0f, "Phase Cycles did not delay the high harmonic more");
        }

        beginTest("the filter insert's magnitude, blend, phase, key track and Peak");
        {
            constexpr double sampleRate = 44100.0, note = 36.0;
            const double c2 = 440.0 * std::pow(2.0, (note - 69.0) / 12.0);

            auto hz = std::make_unique<std::array<double, Constants::harmonicAmount>>();

            for (int h = 0; h < 50; ++h)
                (*hz)[(size_t) h] = c2 * (h + 1);

            const auto cutoffNormalised = (float) (std::log(800.0 / 20.0) / std::log(1000.0));

            const auto paramsFor = [cutoffNormalised](const FilterType type, const float mix)
            {
                InsertParams params;
                params.values[FilterInsert::Cutoff] = cutoffNormalised;
                params.values[FilterInsert::Mix] = mix;
                params.values[FilterInsert::Output] = 0.5f;
                params.options[FilterInsert::Type] = (int) type;
                params.options[FilterInsert::Slope] = (int) FilterSlope::Slope24;
                return params;
            };

            const VoiceResponseInput input { *hz, 50, sampleRate, 60.0 };

            auto gains = std::make_unique<std::array<float, Constants::harmonicAmount>>();
            auto phases = std::make_unique<std::array<float, Constants::harmonicAmount>>();
            auto onsets = std::make_unique<std::array<float, Constants::harmonicAmount>>();

            const auto run = [&](const InsertParams& params, const InsertDepths depths)
            {
                gains->fill(1.0f);
                phases->fill(0.0f);
                VoiceResponse response { *gains, *phases, *onsets };
                FilterInsert().applyToVoice(input, depths, params, response);
            };

            const FilterResponse reference(FilterType::LowPass, FilterSlope::Slope24, 800.0, 0.0f, 0.0f, sampleRate);

            run(paramsFor(FilterType::LowPass, 1.0f), { 1.0f, 1.0f, 0.0f });

            for (int h = 0; h < 50; ++h)
            {
                const auto expected = reference.at((*hz)[(size_t) h]);
                expectWithinAbsoluteError((*gains)[(size_t) h], (float) std::abs(expected), 1.0e-3f);
                expectWithinAbsoluteError((*phases)[(size_t) h], (float) (std::arg(expected) / juce::MathConstants<double>::twoPi), 1.0e-4f);
            }

            run(paramsFor(FilterType::LowPass, 0.0f), { 1.0f, 1.0f, 0.0f });

            expectWithinAbsoluteError((*gains)[30], 1.0f, 1.0e-5f);
            expectWithinAbsoluteError((*phases)[30], 0.0f, 1.0e-5f);

            expectWithinAbsoluteError(std::log2(FilterInsert::cutoffHz(0.5f, 1.0f, 72.0, sampleRate) / FilterInsert::cutoffHz(0.5f, 1.0f, 60.0, sampleRate)),
                                      1.0, 1.0e-6);
            expectWithinAbsoluteError(FilterInsert::cutoffHz(0.5f, 0.0f, 72.0, sampleRate), FilterInsert::cutoffHz(0.5f, 0.0f, 60.0, sampleRate), 1.0e-9);

            const FilterResponse peak(FilterType::Peak, FilterSlope::Slope24, 800.0, 0.0f, FilterInsert::peakGainDb, sampleRate);

            expectWithinAbsoluteError(20.0 * std::log10(std::abs(peak.at(800.0))), (double) FilterInsert::peakGainDb, 0.01);
        }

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

        beginTest("Delay normalisedForMs inverts Milliseconds");
        {
            for (const float ms : { 0.1f, 1.0f, 250.0f, 1000.0f, 5000.0f })
                expectWithinAbsoluteError(DelayTimeMapping::seconds(DelayTimeMode::Milliseconds, DelayTimeMapping::normalisedForMs(ms),
                                                                    bpm, sampleRate) * 1000.0,
                                          (double) ms, 0.01);

            expectEquals(DelayTimeMapping::normalisedForMs(0.0f), 0.0f);
            expectEquals(DelayTimeMapping::normalisedForMs(9000.0f), 1.0f);
        }

        using Response = SvfCore::Response;
        constexpr double fs = 48000.0;

        beginTest("Filter display is flat at 0 % mix");
        {
            for (const double hz : { 50.0, 1000.0, 15000.0 })
                expectWithinAbsoluteError(FilterEffect::displayResponseDb(FilterType::LowPass, FilterSlope::Slope24, 1000.0, 0.0f,
                                                                          0.0f, 0.0f, 0.0f, fs, hz),
                                          0.0, tolerance);
        }

        beginTest("Filter display at full mix and no drive is the stages' sum");
        {
            for (const double hz : { 50.0, 1000.0, 15000.0 })
            {
                double summed = 0.0;

                for (int stage = 0; stage < FilterEffect::stageCount(FilterSlope::Slope24); ++stage)
                {
                    const auto [response, q] = FilterEffect::stageSetup(FilterType::LowPass, FilterSlope::Slope24, stage, 40.0f);
                    summed += SvfCore::magnitudeDb(response, 1000.0, q, 0.0, fs, hz);
                }

                expectWithinAbsoluteError(FilterEffect::displayResponseDb(FilterType::LowPass, FilterSlope::Slope24, 1000.0, 40.0f,
                                                                          0.0f, 0.0f, 100.0f, fs, hz),
                                          summed, tolerance);
            }
        }

        beginTest("Filter display lifts by the drive's gain");
        {
            const double driven = FilterEffect::displayResponseDb(FilterType::LowPass, FilterSlope::Slope24, 1000.0, 0.0f,
                                                                  0.0f, 12.0f, 100.0f, fs, 100.0);
            const double clean = FilterEffect::displayResponseDb(FilterType::LowPass, FilterSlope::Slope24, 1000.0, 0.0f,
                                                                 0.0f, 0.0f, 100.0f, fs, 100.0);
            const double lift = 20.0 * std::log10(std::tanh(std::pow(10.0, 12.0 / 20.0) * 0.5) / 0.5);
            expectWithinAbsoluteError(driven - clean, lift, tolerance);
        }

        beginTest("Each Low Pass and High Pass slope falls by its order per octave");
        {
            for (const auto slope : FilterEffect::slopesFor(FilterType::LowPass))
            {
                const auto lowPassDb = [slope](const double hz)
                {
                    return FilterEffect::displayResponseDb(FilterType::LowPass, slope, 100.0, 0.0f, 0.0f, 0.0f, 100.0f, fs, hz);
                };
                const auto highPassDb = [slope](const double hz)
                {
                    return FilterEffect::displayResponseDb(FilterType::HighPass, slope, 10000.0, 0.0f, 0.0f, 0.0f, 100.0f, fs, hz);
                };

                // Three and four octaves from the cutoff: past the knee, and above the display's -240 dB floor at 48 dB.
                const double expected = (double) FilterEffect::slopeDb(slope);
                expectWithinAbsoluteError(lowPassDb(1600.0) - lowPassDb(800.0), -expected, 1.5);
                expectWithinAbsoluteError(highPassDb(1250.0) - highPassDb(625.0), expected, 1.5);
            }
        }

        beginTest("A type runs the nearest slope it offers");
        {
            expect(FilterEffect::effectiveSlope(FilterType::BandPass, FilterSlope::Slope6) == FilterSlope::Slope12);
            expect(FilterEffect::effectiveSlope(FilterType::Notch, FilterSlope::Slope18) == FilterSlope::Slope24);
            expect(FilterEffect::effectiveSlope(FilterType::Peak, FilterSlope::Slope48) == FilterSlope::Slope24);
            expect(FilterEffect::effectiveSlope(FilterType::LowPass, FilterSlope::Slope36) == FilterSlope::Slope36);
            expect(FilterEffect::effectiveSlope(FilterType::HighPass, FilterSlope::Slope6) == FilterSlope::Slope6);
        }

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

        const auto band = [](const EqBandType type, const EqSlope slope, const double hz, const double gainDb, const double q)
        {
            EqBand::Settings settings;
            settings.type = type;
            settings.slope = slope;
            settings.frequency = hz;
            settings.gainDb = gainDb;
            settings.q = q;
            return settings;
        };

        beginTest("EQ 24 dB low cut is 3 dB down at its corner and 24 dB down an octave below");
        {
            const auto settings = band(EqBandType::LowCut, EqSlope::Slope24, 100.0, 0.0, 0.7071);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, fs, 100.0), -3.01, 0.1);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, fs, 50.0), -24.1, 0.5);
        }

        beginTest("EQ 6 dB cut is first order");
        {
            const auto settings = band(EqBandType::LowCut, EqSlope::Slope6, 1000.0, 0.0, 0.7071);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, fs, 1000.0), -3.01, 0.05);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, fs, 100.0), -20.0, 0.3);
        }

        beginTest("EQ 48 dB high cut is 48 dB down an octave above");
        {
            // 96 kHz keeps the bilinear warp an octave above 1 kHz inside the tolerance; at 48 kHz it adds 1.2 dB.
            const auto settings = band(EqBandType::HighCut, EqSlope::Slope48, 1000.0, 0.0, 0.7071);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, 96000.0, 2000.0), -48.2, 1.0);
        }

        beginTest("EQ tilt reaches half its gain at each extreme");
        {
            const auto settings = band(EqBandType::TiltShelf, EqSlope::Slope12, 1000.0, 12.0, 0.7071);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, fs, 20.0), -6.0, 0.3);
            expectWithinAbsoluteError(EqBand::magnitudeDb(settings, fs, 15000.0), 6.0, 0.3);
        }

        beginTest("EQ band renders what its formula says");
        {
            const auto settings = band(EqBandType::Bell, EqSlope::Slope12, 2000.0, 6.0, 2.0);

            for (const double hz : { 2000.0, 500.0 })
            {
                EqBand eq;
                eq.setup(settings, fs);
                expectWithinAbsoluteError(steadyStateGainDb(eq, hz, fs), EqBand::magnitudeDb(settings, fs, hz), 0.1);
            }
        }

        beginTest("Compressor curve sits on the ratio above its knee");
        {
            CompressorCurve::Settings settings;
            settings.thresholdDb = -20.0f;
            settings.ratio = 4.0f;
            settings.kneeDb = 0.0f;
            expectWithinAbsoluteError(CompressorCurve::downwardDb(settings, -8.0f), -17.0f, 0.001f);
            expectWithinAbsoluteError(CompressorCurve::downwardDb(settings, -30.0f), -30.0f, 0.001f);
        }

        beginTest("Compressor soft knee meets its formula at the threshold");
        {
            CompressorCurve::Settings settings;
            settings.thresholdDb = -20.0f;
            settings.ratio = 4.0f;
            settings.kneeDb = 12.0f;
            expectWithinAbsoluteError(CompressorCurve::downwardDb(settings, -20.0f), -21.125f, 0.001f);
        }

        beginTest("Upward compression lifts quiet signal and leaves silence alone");
        {
            CompressorCurve::Settings settings;
            settings.upThresholdDb = -40.0f;
            settings.upRatio = 2.0f;
            expectWithinAbsoluteError(CompressorCurve::upwardBoostDb(settings, -60.0f), 10.0f, 0.001f);
            expectWithinAbsoluteError(CompressorCurve::upwardBoostDb(settings, -95.0f), 0.0f, 0.001f);
        }

        beginTest("Compressor attack reaches 63 % of a step in its attack time");
        {
            float gain = 0.0f;

            for (int step = 0; step < 480; ++step)
                gain = CompressorCurve::smooth(CompressorMode::Clean, gain, -20.0f, 10.0f, 100.0f, fs);

            expectWithinAbsoluteError(gain, -12.64f, 0.5f);
        }

        beginTest("Hard clip is a pure clip at half character, softens below and folds above");
        {
            expectEquals(DistortionShapers::hardClip(2.0f, 0.5f), 1.0f);
            expectEquals(DistortionShapers::hardClip(0.3f, 0.0f), 0.3f);

            for (const float edge : { 0.75f, 1.25f })
                expect(std::abs(DistortionShapers::hardClip(edge - 1.0e-5f, 0.25f) - DistortionShapers::hardClip(edge + 1.0e-5f, 0.25f)) < 1.0e-4f);

            expectWithinAbsoluteError(DistortionShapers::hardClip(1.0f, 1.0f), 1.0f, 1.0e-6f);
            expectWithinAbsoluteError(DistortionShapers::hardClip(2.0f, 1.0f), 0.5f, 1.0e-6f);
            expectWithinAbsoluteError(DistortionShapers::hardClip(3.0f, 1.0f), 1.0f, 1.0e-6f);
            expectWithinAbsoluteError(DistortionShapers::hardClip(-2.0f, 1.0f), -0.5f, 1.0e-6f);
        }

        beginTest("Wavefold folds back at one");
        {
            expectWithinAbsoluteError(DistortionShapers::wavefold(1.5f, 0.5f), 0.5f, 1.0e-6f);
            expectWithinAbsoluteError(DistortionShapers::wavefold(-1.5f, 0.5f), -0.5f, 1.0e-6f);
        }

        beginTest("Tube is asymmetric at zero character");
        {
            expect(! juce::exactlyEqual(DistortionShapers::tube(-0.8f, 0.0f), -DistortionShapers::tube(0.8f, 0.0f)));
            expect(std::abs(DistortionShapers::tube(-3.0f, 0.0f)) < DistortionShapers::tube(3.0f, 0.0f));
        }

        beginTest("Asymmetric is uneven at zero character");
        {
            expectEquals(DistortionShapers::asymmetric(3.0f, 0.0f), 1.0f);
            expect(std::abs(DistortionShapers::asymmetric(-3.0f, 0.0f)) < 0.5f);
        }

        beginTest("Asymmetric is silent at rest");
        {
            for (const float c : { 0.0f, 0.5f, 1.0f })
                expectWithinAbsoluteError(DistortionShapers::asymmetric(0.0f, c), 0.0f, 1.0e-7f);
        }

        beginTest("Soft clip halves one at zero character");
        {
            expectWithinAbsoluteError(DistortionShapers::softClip(1.0f, 0.0f), 0.5f, 1.0e-6f);
        }

        beginTest("A chorus with no depth is a plain delay of its base time");
        {
            ChorusCore::Settings settings;
            settings.mode = ChorusMode::Classic;
            settings.depth = 0.0f;
            settings.drift = 0.0f;
            settings.feedback = 0.0f;
            settings.mix = 1.0f;
            settings.lowCutHz = 20.0f;
            settings.highCutHz = 20000.0f;
            settings.delayMs = 10.0f;

            ChorusCore core;
            core.prepare(fs, 1024, 1);

            std::vector<float> left(1024, 0.0f), right(1024, 0.0f);
            left[0] = right[0] = 1.0f;
            core.process(left.data(), right.data(), (int) left.size(), settings);

            const auto peakOf = [](const std::vector<float>& samples)
            {
                return (int) std::distance(samples.begin(), std::max_element(samples.begin(), samples.end(),
                                                                             [](float a, float b) { return std::abs(a) < std::abs(b); }));
            };

            expect(std::abs(peakOf(left) - 480) <= 1);
            expect(std::abs(peakOf(right) - 480) <= 1);
        }

        beginTest("Dimension's difference cancels in the mono sum");
        {
            const auto renderSum = [&](const float spread)
            {
                ChorusCore::Settings settings;
                settings.mode = ChorusMode::Dimension;
                settings.spread = spread;

                ChorusCore core;
                core.prepare(fs, 512, 1);

                std::vector<float> sum;

                for (int block = 0; block < 48; ++block)
                {
                    std::vector<float> left(512), right(512);

                    for (int n = 0; n < 512; ++n)
                        left[(size_t) n] = right[(size_t) n] = (float) std::sin(juce::MathConstants<double>::twoPi * 440.0 * (double) (block * 512 + n) / fs);

                    core.process(left.data(), right.data(), 512, settings);

                    for (int n = 0; n < 512; ++n)
                        sum.push_back(left[(size_t) n] + right[(size_t) n]);
                }

                return sum;
            };

            const auto wide = renderSum(1.0f);
            const auto narrow = renderSum(0.0f);
            float worst = 0.0f;

            for (size_t n = 0; n < wide.size(); ++n)
                worst = juce::jmax(worst, std::abs(wide[n] - narrow[n]));

            expect(worst < 1.0e-4f, "worst difference " + juce::String(worst));
        }

        const auto delayImpulse = [&](const DelayCore::Settings& settings, const int length)
        {
            DelayCore core;
            core.prepare(fs, length);

            std::vector<float> left((size_t) length, 0.0f), right((size_t) length, 0.0f);
            left[0] = right[0] = 1.0f;
            core.process(left.data(), right.data(), length, settings);
            return std::pair { left, right };
        };

        const auto plainDelay = [](const DelayMode mode, const double seconds, const float feedback)
        {
            DelayCore::Settings settings;
            settings.mode = mode;
            settings.secondsA = settings.secondsB = seconds;
            settings.feedbackA = settings.feedbackB = feedback;
            settings.modDepth = 0.0f;
            settings.mix = 1.0f;
            settings.lowCutHz = 20.0f;
            settings.highCutHz = 20000.0f;
            return settings;
        };

        const auto peakNear = [](const std::vector<float>& samples, const int centre)
        {
            int best = centre - 2;

            for (int n = centre - 2; n <= centre + 2; ++n)
                if (std::abs(samples[(size_t) n]) > std::abs(samples[(size_t) best]))
                    best = n;

            return std::pair { best, samples[(size_t) best] };
        };

        const auto loudestBetween = [](const std::vector<float>& samples, const int from, const int to)
        {
            float loudest = 0.0f;

            for (int n = from; n < to; ++n)
                loudest = juce::jmax(loudest, std::abs(samples[(size_t) n]));

            return loudest;
        };

        beginTest("A delay without feedback repeats once at its time");
        {
            const auto [left, right] = delayImpulse(plainDelay(DelayMode::Stereo, 0.1, 0.0f), 9600);

            for (const auto* side : { &left, &right })
            {
                expect(std::abs(peakNear(*side, 4800).second) > 0.9f);
                expect(loudestBetween(*side, 1, 4798) < 1.0e-3f);
                expect(loudestBetween(*side, 4811, (int) side->size()) < 1.0e-3f);
            }
        }

        beginTest("Ping-pong alternates sides");
        {
            const auto [left, right] = delayImpulse(plainDelay(DelayMode::PingPong, 0.05, 0.5f), 6000);

            expect(std::abs(peakNear(left, 2400).second) > 0.5f);
            expect(std::abs(peakNear(right, 2400).second) < 1.0e-3f);
            expect(std::abs(peakNear(right, 4800).second) > 0.2f);
            expect(std::abs(peakNear(left, 4800).second) < 1.0e-3f);
        }

        beginTest("Wide inverts the right repeat");
        {
            const auto [left, right] = delayImpulse(plainDelay(DelayMode::Wide, 0.05, 0.0f), 4800);

            expect(peakNear(left, 2400).second > 0.5f);
            expect(peakNear(right, 2400).second < -0.5f);
        }

        beginTest("Reverb line gain follows the decay formula");
        {
            expectWithinAbsoluteError(ReverbCore::lineGain(50.0, 2.0), 0.8414, 1.0e-4);
        }

        beginTest("Reverb tonality lists match the menu in every mode");
        {
            for (int mode = (int) ReverbMode::Room; mode <= (int) ReverbMode::Reverse; ++mode)
                expectEquals(ReverbVoicings::tonalityCount((ReverbMode) mode), (int) EffectUi::optionLabels(EffectType::Reverb, mode).size());
        }

        beginTest("Reverb tail falls 60 dB in its decay time");
        {
            ReverbCore::Settings settings;
            settings.mode = ReverbMode::Chamber;
            settings.tonality = 1;
            settings.decayMs = 1000.0f;
            settings.damping = 0.0f;
            settings.bassDecay = 1.0f;
            settings.modDepth = 0.0f;
            settings.mix = 1.0f;
            settings.balance = 1.0f;

            // The smallest room and no pre-delay, so the tail has built up by the 50 ms reference.
            settings.size = 0.0f;
            settings.preDelayMs = 0.0f;

            ReverbCore core;
            constexpr int block = 512, blocks = 188;
            core.prepare(fs, block);

            std::vector<float> energy;

            for (int index = 0; index < blocks; ++index)
            {
                std::vector<float> left(block, 0.0f), right(block, 0.0f);

                if (index == 0)
                    left[0] = right[0] = 1.0f;

                core.process(left.data(), right.data(), block, settings);

                for (int n = 0; n < block; ++n)
                    energy.push_back(left[(size_t) n] * left[(size_t) n] + right[(size_t) n] * right[(size_t) n]);
            }

            const int window = 480;
            const auto rmsDbAt = [&energy, window](const int start)
            {
                double sum = 0.0;

                for (int n = start; n < start + window; ++n)
                    sum += energy[(size_t) n];

                return 10.0 * std::log10(juce::jmax(1.0e-30, sum / window));
            };

            const int reference = 2400;
            const double threshold = rmsDbAt(reference) - 60.0;
            int lastAbove = reference;

            for (int start = reference; start + window <= (int) energy.size(); start += window)
                if (rmsDbAt(start) >= threshold)
                    lastAbove = start;

            const double fallSeconds = (double) (lastAbove + window - reference) / fs;
            expect(fallSeconds > 0.75 && fallSeconds < 1.25, "fell 60 dB after " + juce::String(fallSeconds) + " s");
        }

        beginTest("The shifter raises a sine an octave");
        {
            GranularPitchShifter shifter;
            shifter.prepare(fs);
            shifter.setSemitones(12.0f);

            const int start = (int) (0.3 * fs), length = (int) (0.5 * fs);
            int crossings = 0;
            float previous = 0.0f;

            for (int n = 0; n < start + length; ++n)
            {
                const float y = shifter.process((float) std::sin(juce::MathConstants<double>::twoPi * 440.0 * (double) n / fs));

                if (n > start && (previous < 0.0f) != (y < 0.0f))
                    ++crossings;

                previous = y;
            }

            const double hz = (double) crossings / 2.0 / 0.5;
            expectWithinAbsoluteError(hz, 880.0, 880.0 * 0.02);
        }

        beginTest("Gated taps cut at the end and reverse taps rise");
        {
            constexpr int taps = 48;
            const auto& snap = ReverbVoicings::tapVoicing(ReverbMode::Gated, 0);
            expect(ReverbVoicings::tapEnvelope(snap, taps - 1, taps) < 0.05f * ReverbVoicings::tapEnvelope(snap, 0, taps));

            const auto& swell = ReverbVoicings::tapVoicing(ReverbMode::Reverse, 0);

            for (int tap = 1; tap < taps; ++tap)
                expect(ReverbVoicings::tapEnvelope(swell, tap, taps) > ReverbVoicings::tapEnvelope(swell, tap - 1, taps));
        }
    }

private:
    /** 2 s of a unit sine at `hz` through `filter`, an SvfCore or an EqBand; 20 log10 of the last 0.5 s's RMS x sqrt 2. */
    template <typename Filter>
    static double steadyStateGainDb(Filter& filter, const double hz, const double fs)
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
