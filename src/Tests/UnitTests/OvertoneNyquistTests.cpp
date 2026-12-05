/*
  ==============================================================================

    OvertoneNyquistTests.cpp
    Created: 6 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "Tests/UnitTests/TestVoiceRig.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Holds the harmonic count to "the highest audible harmonic plus one" now that a ratio array can be
    non-monotonic in h.

    Until the remap insert existed, the count stopped at the FIRST harmonic above Nyquist. That was
    correct and cheap while the ratios were non-decreasing -- which the defaults are, and which
    nothing could break. A ratio-targeting curve breaks it: a curve that pushes harmonic 5 above
    Nyquist while leaving harmonic 6 below it makes the early exit silence a partial that should
    sound, with nothing to report the mistake.

    **The fix is deliberately not "scan all 512 and return 512".** The count is renderVoiceHarmonics()'s
    per-sample loop bound, so inflating it would make every high note pay for 512 harmonics of work
    when twenty are audible -- a real per-sample regression traded for a retune-time correctness
    problem. Scanning all 512 at retune time and returning highest-audible + 1 costs nothing per
    sample and keeps the bound tight in the common case. Gaps in the middle are already handled: the
    per-harmonic isAudibleNow path in retuneHarmonics() zeroes a silenced harmonic's state.

    Tested from two directions, because neither alone is enough:

    - **The rule is a pure static** and is checked as arithmetic against ratio arrays a curve could
      produce. That is the same split tunedSemitoneOffset() and wrappedPhaseCycles() already make.
    - **The wiring is checked through rendered audio**, because the count is private and nothing
      reports it. A harmonic above a gap either sounds or it does not, and the old early exit is
      distinguishable from the new scan by exactly that.

    The no-regression case matters most and is listed first: with monotonic ratios the two must agree
    exactly, or every recorded null baseline moves.
*/
class OvertoneNyquistTests : public juce::UnitTest
{
public:
    OvertoneNyquistTests() : juce::UnitTest("OvertoneEngine Nyquist count", "Generate") {}

    void runTest() override
    {
        beginTest("with monotonic ratios the scan agrees with the early exit it replaced, exactly");
        {
            HarmonicArray harmonicSeries;

            for (int element = 0; element < Constants::harmonicAmount; ++element)
                harmonicSeries[(size_t) element] = DomainStateConfigs::harmonicRatioDefault(element);

            // Every fundamental from the bottom of MIDI to well above the top, so the count is
            // exercised at 512, at 1, and everywhere between.
            for (const double fundamental : { 8.0, 27.5, 110.0, 261.6255653005986, 440.0, 1760.0,
                                              8000.0, 21000.0, 30000.0 })
            {
                for (const double sampleRate : { 44100.0, 48000.0, 96000.0 })
                {
                    expectEquals(OvertoneEngine::audibleHarmonicCount(harmonicSeries, fundamental,
                                                                      0.0, false, sampleRate),
                                 earlyExitCount(harmonicSeries, fundamental, 0.0, false, sampleRate),
                                 "monotonic ratios must count identically at " + juce::String(fundamental)
                                     + " Hz, " + juce::String(sampleRate));
                }
            }
        }

        beginTest("a constant offset and a locked fundamental both still agree with the early exit");
        {
            HarmonicArray harmonicSeries;

            for (int element = 0; element < Constants::harmonicAmount; ++element)
                harmonicSeries[(size_t) element] = DomainStateConfigs::harmonicRatioDefault(element);

            // The lock is the one place the old order assumption was already broken -- element 0
            // exempt sits at the fundamental itself -- so it is worth pinning that the two forms
            // still agree there rather than assuming the general case covered it.
            for (const double offsetRatio : { -0.5, -0.05, 0.0, 0.05, 0.5, 4.0 })
            {
                for (const bool locked : { false, true })
                {
                    expectEquals(OvertoneEngine::audibleHarmonicCount(harmonicSeries, 261.6255653005986,
                                                                      offsetRatio, locked, 44100.0),
                                 earlyExitCount(harmonicSeries, 261.6255653005986, offsetRatio,
                                                locked, 44100.0),
                                 "offset " + juce::String(offsetRatio)
                                     + (locked ? " locked" : " unlocked"));
                }
            }
        }

        beginTest("a harmonic below Nyquist above one that is not is counted, not cut off");
        {
            // The shape a ratio curve produces and nothing else could: harmonic 5 shoved far above
            // Nyquist while harmonic 6 stays low. The early exit returns 4 here; the scan returns 6.
            // Everything from harmonic 7 up is out of band as well, so the case is about the GAP
            // rather than about how far the scan happens to run.
            HarmonicArray ratios;

            for (int element = 0; element < Constants::harmonicAmount; ++element)
                ratios[(size_t) element] = element < 4 ? (float) (element + 1) : 400.0f;

            ratios[5] = 6.0f;

            const double fundamental = 440.0;
            const double sampleRate = 44100.0;

            expectEquals(OvertoneEngine::audibleHarmonicCount(ratios, fundamental, 0.0, false, sampleRate), 6);
            expectEquals(earlyExitCount(ratios, fundamental, 0.0, false, sampleRate), 4,
                         "the case is only meaningful if the early exit actually got it wrong");
        }

        beginTest("the count is the highest audible plus one, never the array's length");
        {
            // Only the first eight ratios are reachable; everything above sits far past Nyquist. A
            // scan that returned 512 would be correct and would cost renderVoiceHarmonics() 504 silent
            // harmonics on every sample of every voice.
            HarmonicArray ratios;

            for (int element = 0; element < Constants::harmonicAmount; ++element)
                ratios[(size_t) element] = element < 8 ? (float) (element + 1) : 5000.0f;

            expectEquals(OvertoneEngine::audibleHarmonicCount(ratios, 440.0, 0.0, false, 44100.0), 8);

            // And one gap at the very top, to show the "+1" is on the highest AUDIBLE index rather
            // than on the last one scanned.
            ratios[9] = 2.0f;
            expectEquals(OvertoneEngine::audibleHarmonicCount(ratios, 440.0, 0.0, false, 44100.0), 10);
        }

        beginTest("a fundamental above Nyquist counts nothing at all");
        {
            HarmonicArray harmonicSeries;

            for (int element = 0; element < Constants::harmonicAmount; ++element)
                harmonicSeries[(size_t) element] = DomainStateConfigs::harmonicRatioDefault(element);

            // Not a hypothetical: octave up plus a large frequency offset reaches it, and the scan
            // must answer zero rather than reading past the end or returning a count of silence.
            expectEquals(OvertoneEngine::audibleHarmonicCount(harmonicSeries, 30000.0, 0.0, false, 44100.0), 0);
            expectEquals(OvertoneEngine::audibleHarmonicCount(harmonicSeries, 22050.0, 0.0, false, 44100.0), 0);
        }

        beginTest("a harmonic above a Nyquist gap actually sounds");
        {
            // The rendered half of the fix. Only harmonic 6 carries any volume, and harmonic 5 sits
            // far above Nyquist -- so under the early exit the count stopped at 4, harmonic 6 was
            // never reached, and this rendered silence.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            const auto volumeHandle = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
            const auto ratioHandle  = domainState.resolve(DomainStateConfigs::harmonicRatioID);

            for (int element = 0; element < Constants::harmonicAmount; ++element)
            {
                domainState.set(volumeHandle, element, element == 5 ? 1.0f : 0.0f);
                domainState.set(ratioHandle, element, element == 5 ? 6.0f : 400.0f);
            }

            TestVoiceRig engine(processor.getParameterRegistry(), domainState,
                            processor.getModulationRouter());
            engine.prepareToPlay(44100.0, 512, Constants::maxVoices);

            juce::AudioBuffer<float> block;
            render(engine, block, 69);

            expect(block.getMagnitude(0, block.getNumSamples()) > 0.0f,
                   "harmonic 6 was silenced by the harmonic below it being above Nyquist");
        }

        beginTest("a note whose every harmonic is above Nyquist renders silence, not noise");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            const auto volumeHandle = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
            const auto ratioHandle  = domainState.resolve(DomainStateConfigs::harmonicRatioID);

            for (int element = 0; element < Constants::harmonicAmount; ++element)
            {
                domainState.set(volumeHandle, element, 1.0f);
                domainState.set(ratioHandle, element, 400.0f);
            }

            TestVoiceRig engine(processor.getParameterRegistry(), domainState,
                            processor.getModulationRouter());
            engine.prepareToPlay(44100.0, 512, Constants::maxVoices);

            juce::AudioBuffer<float> block;
            render(engine, block, 100);

            expectEquals(block.getMagnitude(0, block.getNumSamples()), 0.0f,
                         "a voice with nothing below Nyquist must be silent");
        }

        beginTest("a phase offset jumping at a square's edges never silences the note");
        {
            // The reported gap: a bright square modulating by PM steps the offset past Nyquist in one
            // sample per edge, and a fade held from that one step muted the whole note between edges.
            constexpr int halfPeriod = 674;
            const auto peaks = renderModulatedSine([](const int n) { return (n / halfPeriod) % 2 == 0 ? 0.0 : 0.8; },
                                                   halfPeriod / 2);

            expectGreaterThan(*std::min_element(peaks.begin(), peaks.end()), 0.5);
        }

        beginTest("a harmonic that would alias on every sample fades out");
        {
            const auto peaks = renderModulatedSine([](const int n) { return 0.7 * (double) n; }, 512);

            expectLessThan(peaks.back(), 0.01);
        }
    }

private:
    using HarmonicArray = std::array<float, Constants::harmonicAmount>;

    /**
        The count the old implementation produced: stop at the first harmonic that does not fit.

        Kept here rather than deleted with the code it describes, because "the new scan agrees with
        the old exit wherever the old exit was right" is the assertion that protects every recorded
        null baseline -- and it cannot be made against an implementation that no longer exists.

        @param ratios            the per-harmonic frequency ratios.
        @param fundamental       the fundamental those ratios multiply.
        @param offsetRatio       the offset every unlocked harmonic receives.
        @param fundamentalLocked whether element 0 is exempt from the offset.
        @param sampleRate        the rate whose half is Nyquist.
    */
    static int earlyExitCount(const HarmonicArray& ratios, const double fundamental,
                              const double offsetRatio, const bool fundamentalLocked,
                              const double sampleRate)
    {
        int count = 0;

        for (int h = 0; h < Constants::harmonicAmount; ++h)
        {
            const double offset = (fundamentalLocked && h == 0) ? 0.0 : offsetRatio;
            const double frequency = fundamental * ((double) ratios[(size_t) h] + offset);

            if (frequency < sampleRate / 2.0)
                count = h + 1;
            else
                break;
        }

        return count;
    }

    /**
        A unit sine at A4 rendered through the modulated kernel under `offsetAt(sample)`, in cycles, for 400 segments.

        @return the peak of every window of `window` samples.
    */
    template <typename Offset>
    static std::vector<double> renderModulatedSine(Offset&& offsetAt, const int window)
    {
        constexpr int chunk = Constants::modulationChunkSamples;

        AddictiveAudioProcessor processor;
        auto& domainState = processor.getDomainStateRegistry();
        const auto volumeHandle = domainState.resolve(DomainStateConfigs::harmonicVolumeID);

        for (int element = 0; element < Constants::harmonicAmount; ++element)
            domainState.set(volumeHandle, element, element == 0 ? 1.0f : 0.0f);

        TestVoiceRig rig(processor.getParameterRegistry(), domainState, processor.getModulationRouter());
        rig.prepareToPlay(44100.0, 512, Constants::maxVoices);

        juce::AudioBuffer<float> block;
        render(rig, block, 69);

        std::array<float, chunk> gains {};
        std::array<double, chunk> offset {}, output {};
        gains.fill(1.0f);

        std::vector<double> peaks;
        double peak = 0.0;

        for (int n = 0; n < 400 * chunk; n += chunk)
        {
            for (int s = 0; s < chunk; ++s)
                offset[(size_t) s] = offsetAt(n + s);

            rig.getEngine().beginSegment();
            rig.getEngine().renderVoice(0, gains.data(), offset.data(), output.data(), chunk);

            for (int s = 0; s < chunk; ++s)
            {
                peak = std::max(peak, std::abs(output[(size_t) s]));

                if ((n + s + 1) % window == 0)
                {
                    peaks.push_back(peak);
                    peak = 0.0;
                }
            }
        }

        return peaks;
    }

    /** Renders one block with a note-on at sample 0, which is the path a host takes. */
    static void render(TestVoiceRig& engine, juce::AudioBuffer<float>& block, const int noteNumber)
    {
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, noteNumber, 1.0f), 0);

        block.setSize(1, 512, false, false, true);
        block.clear();
        engine.render(block, midi);
    }
};

static OvertoneNyquistTests overtoneNyquistTests;
