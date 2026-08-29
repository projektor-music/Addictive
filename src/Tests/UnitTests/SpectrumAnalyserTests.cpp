/*
  ==============================================================================

    SpectrumAnalyserTests.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <vector>

#include "Core/Analysis/SpectrumAnalyser.h"

//==============================================================================

/**
    Pins the analyser's bin arithmetic, its dB scale and the asymmetry of its smoothing.

    **The smoothing asymmetry is the case this suite exists for.** It is the one piece of the
    measured spectrum that is a design decision rather than a textbook transform, and it is
    invisible in any single frame: fast attack and slow decay look identical to symmetric smoothing
    until you watch a bin over time. A screenshot cannot see it and an ear cannot judge it, so a
    test counting frames is the only thing standing over it.

    Everything else here guards the failures that would produce a *plausible* spectrum. A bin
    mapping off by one still draws a believable curve; a dB reference off by 6 draws the same shape
    a little lower; a floor that is not clamped draws nothing at all once a bin reaches silence and
    the state fills with negative infinity. None of those announces itself.

    Signals are generated at bin centres where the intent is "this frequency, exactly", because a
    sine at a bin centre is the one case where windowing does not spread energy into its
    neighbours — which makes "the neighbours are far below it" a meaningful assertion rather than a
    tolerance fight.

    Not covered: how the view maps bins to pixels, which is the view's own log axis and is not this
    class's business.
*/
class SpectrumAnalyserTests : public juce::UnitTest
{
public:
    SpectrumAnalyserTests() : juce::UnitTest("SpectrumAnalyser", "Core") {}

    void runTest() override
    {
        beginTest("bin 0 is DC and the last bin is exactly Nyquist");
        {
            // The mapping every other assertion here rests on, and the reason binCount is
            // fftSize/2 + 1 rather than fftSize/2: dropping Nyquist's own bin would put the last
            // bin one spacing short, which draws a spectrum that looks right and is not.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);

            expectWithinAbsoluteError(analyser.getBinFrequency(0), 0.0, 1.0e-9);
            expectWithinAbsoluteError(analyser.getBinFrequency(SpectrumAnalyser::binCount - 1),
                                      sampleRate * 0.5, 1.0e-9);

            // Evenly spaced, checked in the middle so a mapping that happened to fit both ends
            // cannot pass.
            const double spacing = sampleRate / (double) SpectrumAnalyser::fftSize;
            expectWithinAbsoluteError(analyser.getBinFrequency(100), 100.0 * spacing, 1.0e-9);
        }

        beginTest("an unprepared analyser reports no frequencies and sits at the floor");
        {
            SpectrumAnalyser analyser;

            expectWithinAbsoluteError(analyser.getBinFrequency(10), 0.0, 1.0e-9);
            expectEquals(analyser.getSampleRate(), 0.0);

            // Floor-valued from construction, so a view painting before the first process() draws
            // the same picture silence produces rather than uninitialised memory.
            expectEquals((int) analyser.getMagnitudesDb().size(), SpectrumAnalyser::binCount);
            expectWithinAbsoluteError(analyser.getMagnitudesDb()[500], floorDb, 0.001f);
        }

        beginTest("a full-scale sine at a bin centre reads 0 dB in that bin");
        {
            // The dB reference made checkable. It is derived from the window's own sum rather than
            // authored, so this assertion is also what stops a future window change moving the
            // whole scale by a few dB without anything noticing.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);

            const int bin = 64;
            const auto samples = sineAtBin(bin, 1.0f);
            analyser.process(samples.data(), (int) samples.size());

            expectWithinAbsoluteError(analyser.getMagnitudesDb()[(size_t) bin], 0.0f, 0.5f);
        }

        beginTest("a half-scale sine reads 6 dB lower");
        {
            // Relative rather than absolute, so this stays true even if the reference is ever
            // deliberately redefined: halving an amplitude is -6.02 dB whatever 0 dB means.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);

            const int bin = 64;

            const auto loud = sineAtBin(bin, 1.0f);
            analyser.process(loud.data(), (int) loud.size());
            const float loudDb = analyser.getMagnitudesDb()[(size_t) bin];

            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);
            const auto quiet = sineAtBin(bin, 0.5f);
            analyser.process(quiet.data(), (int) quiet.size());
            const float quietDb = analyser.getMagnitudesDb()[(size_t) bin];

            expectWithinAbsoluteError(loudDb - quietDb, 6.02f, 0.3f);
        }

        beginTest("a sine lands in its own bin and not in distant ones");
        {
            // A bin-mapping error is the failure this catches, and it is one that draws a
            // completely believable spectrum: every partial simply sits somewhere else.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);

            const int bin = 200;
            const auto samples = sineAtBin(bin, 1.0f);
            analyser.process(samples.data(), (int) samples.size());

            const auto& magnitudes = analyser.getMagnitudesDb();

            // Its immediate neighbours are not asserted against: a Hann window deliberately spreads
            // energy one bin either side, so requiring them to be low would be asserting the window
            // is not doing its job.
            expect(magnitudes[(size_t) bin] > -1.0f, "the sine's own bin should be near full scale");
            expect(magnitudes[(size_t) (bin + 10)] < -40.0f, "energy ten bins away should be far down");
            expect(magnitudes[(size_t) (bin - 10)] < -40.0f, "energy ten bins away should be far down");
            expect(magnitudes[(size_t) (bin + 400)] < -60.0f, "a distant bin should be near silence");
        }

        beginTest("silence clamps at the floor rather than running to negative infinity");
        {
            // The guard that keeps the state usable. log10(0) is -inf, and one infinity folded into
            // a smoothed bin would never decay back out of it -- the bin would be dead for the rest
            // of the session, drawing nothing while everything around it worked.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);

            const std::vector<float> silence((size_t) SpectrumAnalyser::fftSize, 0.0f);
            analyser.process(silence.data(), (int) silence.size());

            for (const float value : analyser.getMagnitudesDb())
            {
                expect(std::isfinite(value), "a magnitude ran to infinity");
                expectWithinAbsoluteError(value, floorDb, 0.001f);
            }
        }

        beginTest("a rising bin crosses the same dB distance in far fewer frames than a falling one");
        {
            // Decision 9, and the only test that pins it.
            //
            // **Both directions are measured across the SAME dB distance**, which took a correction
            // to get right: the first version counted frames from 0 dB down to -40 dB and compared
            // that against a rise from the floor, and it failed on correct behaviour. The dB scale
            // compresses -- -40 dB is only 40 of the 100 dB a decay has to cover, and the last
            // stretch to the floor is where nearly all of a slow decay's time goes. Comparing a
            // short fall against a long rise measures the scale, not the smoothing.
            //
            // Both are therefore timed to the halfway mark: the rise from the floor up past -50 dB,
            // and the fall from a saturated bin back down past it.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, attackMs, decayMs, floorDb);

            const int bin = 64;
            const auto tone = sineAtBin(bin, 1.0f);
            const std::vector<float> silence((size_t) SpectrumAnalyser::fftSize, 0.0f);

            const int framesToRise = framesUntil(analyser, tone, bin, crossedUp);

            expect(framesToRise > 0 && framesToRise <= 3,
                   "a rising bin should cross halfway within a few frames, but took "
                       + juce::String(framesToRise));

            // Saturated first, so the fall starts from a settled full-scale reading rather than
            // from wherever the rise loop happened to stop. Without this the fall covers a shorter
            // distance than the rise did and the comparison is unequal again, in the other
            // direction.
            for (int frame = 0; frame < 30; ++frame)
                analyser.process(tone.data(), (int) tone.size());

            const int framesToFall = framesUntil(analyser, silence, bin, crossedDown);

            expect(framesToFall >= framesToRise * 4,
                   "decay should be markedly slower than attack over the same distance: rose in "
                       + juce::String(framesToRise) + " frames, fell in " + juce::String(framesToFall));

            logMessage("attack " + juce::String(framesToRise) + " frames, decay "
                       + juce::String(framesToFall) + " frames, over the same 50 dB");
        }

        beginTest("symmetric smoothing would fail the asymmetry test");
        {
            // The control, and it is what stops every assertion above passing for the wrong reason:
            // a bug that used one coefficient in both directions still produces a spectrum that
            // rises and falls, and only a run with the constants deliberately equal shows it.
            //
            // Both set to the SLOW constant, so if the attack branch were ignored the rise would
            // take about as long as the decay did -- which is exactly the transient smearing the
            // asymmetry exists to avoid.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, decayMs, decayMs, floorDb);

            const int bin = 64;
            const auto tone = sineAtBin(bin, 1.0f);

            const int framesToRise = framesUntil(analyser, tone, bin, crossedUp);

            expect(framesToRise > 4,
                   "with a slow attack the rise should take many frames, but took "
                       + juce::String(framesToRise));
        }

        beginTest("an over-long block is analysed from its most recent samples");
        {
            // "A spectrum of recent audio" means the most recent, so an over-long block must be
            // taken from its tail. Fed silence followed by a tone, the answer must be the tone.
            SpectrumAnalyser analyser;
            analyser.prepare(sampleRate, frameInterval, 0.0, 0.0, floorDb);

            const int bin = 64;
            const auto tone = sineAtBin(bin, 1.0f);

            std::vector<float> padded((size_t) SpectrumAnalyser::fftSize, 0.0f);
            padded.insert(padded.end(), tone.begin(), tone.end());

            analyser.process(padded.data(), (int) padded.size());

            expectWithinAbsoluteError(analyser.getMagnitudesDb()[(size_t) bin], 0.0f, 0.5f);
        }
    }

private:
    static constexpr double sampleRate = 48000.0;

    // 30 Hz of refresh, matching the measured views. Named here rather than inlined so the frame
    // counts below are readable as durations.
    static constexpr double frameInterval = 1000.0 / 30.0;

    static constexpr double attackMs = 20.0;
    static constexpr double decayMs = 400.0;
    static constexpr float floorDb = -100.0f;

    // Halfway between the floor and full scale, used as the crossing point in BOTH directions so
    // the two frame counts describe the same distance travelled.
    static constexpr float halfwayDb = -50.0f;

    /** Predicates naming the halfway crossing, so both directions read as one comparison. */
    static bool crossedUp(const float db)   { return db > halfwayDb; }
    static bool crossedDown(const float db) { return db < halfwayDb; }

    /** A sine sitting exactly on `bin`'s centre frequency, so the window spreads it minimally. */
    [[nodiscard]] static std::vector<float> sineAtBin(const int bin, const float amplitude)
    {
        std::vector<float> samples((size_t) SpectrumAnalyser::fftSize, 0.0f);

        for (int sample = 0; sample < SpectrumAnalyser::fftSize; ++sample)
        {
            const double phase = 2.0 * juce::MathConstants<double>::pi * bin * sample
                                 / (double) SpectrumAnalyser::fftSize;
            samples[(size_t) sample] = amplitude * (float) std::sin(phase);
        }

        return samples;
    }

    /**
        How many process() calls of `block` it takes for `bin` to satisfy `predicate`.

        Bounded rather than unbounded: a smoothing bug that never converges would otherwise hang the
        suite instead of failing it.
    */
    template <typename Predicate>
    [[nodiscard]] static int framesUntil(SpectrumAnalyser& analyser, const std::vector<float>& block,
                                         const int bin, Predicate predicate)
    {
        constexpr int frameLimit = 500;

        for (int frame = 1; frame <= frameLimit; ++frame)
        {
            analyser.process(block.data(), (int) block.size());

            if (predicate(analyser.getMagnitudesDb()[(size_t) bin]))
                return frame;
        }

        return frameLimit;
    }
};

static SpectrumAnalyserTests spectrumAnalyserTests;
