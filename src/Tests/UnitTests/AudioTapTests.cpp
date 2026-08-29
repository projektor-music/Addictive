/*
  ==============================================================================

    AudioTapTests.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <atomic>
#include <thread>
#include <vector>

#include "Core/Analysis/AudioTap.h"
#include "Tests/AllocationCounter.h"

//==============================================================================

/**
    Pins AudioTap's ring arithmetic, its channel averaging and its tearing protocol.

    These tests are the reason the tap was built as its own step with no consumer. Every failure
    mode here produces a *plausible picture* rather than a crash -- a window off by one wrap, a
    trace that averages two channels into half its real level, a torn frame drawn as if it were
    coherent -- and each of those is nearly impossible to recognise from inside an oscilloscope
    that is itself new. Read backwards, that is the argument: a failure in this file is
    unambiguous, and a failure discovered later is not.

    Everything runs headless. `push()` is called from the test thread as a stand-in for the audio
    thread, which is legitimate because the class's contract is about there being exactly one
    producer, not about which thread it is.

    **The tearing protocol is pinned through `isReadStillValid()` rather than through
    `readLatestMono()`**, and that is a deliberate limitation rather than a shortcut. The check
    happens inside a single call, so no single-threaded test can interleave a push into the middle
    of a read, and a threaded one could only hit the exact boundary by luck. Testing the rule
    directly is what keeps the slack from drifting by a sample unnoticed; the threaded case below
    then covers the end-to-end path the rule sits in.

    Content is a monotonic ramp almost everywhere, because it is the one pattern where every
    interesting failure is visible in the values themselves: a wrap read in the wrong order, a
    window taken from the wrong end of the ring, and an off-by-one in the start position all
    produce numbers that are not consecutive. A constant signal would hide all three.

    Not covered here: the sample rate is a plain atomic getter with no arithmetic of its own, and
    the capacity policy that decides how long the ring should be is the engine's, not the tap's.
*/
class AudioTapTests : public juce::UnitTest
{
public:
    AudioTapTests() : juce::UnitTest("AudioTap", "Core") {}

    void runTest() override
    {
        beginTest("a pushed ramp reads back in order");
        {
            AudioTap tap;
            tap.prepare(1, 64, 48000.0);

            pushRamp(tap, 0.0f, 32);

            std::vector<float> window(32, -1.0f);
            expect(tap.readLatestMono(window.data(), 32), "a read well inside the ring should succeed");
            expect(isRamp(window, 0.0f), "the window should be the samples that were pushed, in order");
        }

        beginTest("an unprepared tap refuses every read");
        {
            AudioTap tap;

            std::vector<float> window(8, sentinel);
            expect(! tap.readLatestMono(window.data(), 8), "a read before prepare() should be refused");

            // The destination must be left alone rather than zeroed: a caller keeping its previous
            // frame on a false return would otherwise have that frame silently wiped.
            expect(window[0] == sentinel, "a refused read must not touch the destination");
            expectEquals(tap.getCapacityPerChannel(), 0);
            expectEquals(tap.getNumChannels(), 0);
        }

        beginTest("a window longer than the history is silent at its oldest end");
        {
            AudioTap tap;
            tap.prepare(1, 64, 48000.0);

            // Eight samples pushed, sixteen asked for. The eight that do not exist belong at the
            // START of the window, because that is where its oldest end is. This is the case that
            // catches the counter underflowing instead: an underflow lands on ring slots holding
            // unrelated samples, which reads as real audio rather than as silence.
            pushRamp(tap, 1.0f, 8);

            std::vector<float> window(16, -1.0f);
            expect(tap.readLatestMono(window.data(), 16), "a short history is not a failed read");

            for (int sample = 0; sample < 8; ++sample)
                expectEquals(window[(size_t) sample], 0.0f);

            for (int sample = 8; sample < 16; ++sample)
                expectEquals(window[(size_t) sample], (float) (sample - 7));
        }

        beginTest("a read after wrapping returns the most recent samples in order");
        {
            AudioTap tap;
            tap.prepare(1, 8, 48000.0);

            // Twenty samples through an eight-sample ring, split so the third call straddles the
            // wrap point rather than landing on it.
            pushRamp(tap, 0.0f, 5);
            pushRamp(tap, 5.0f, 7);
            pushRamp(tap, 12.0f, 8);

            std::vector<float> full(8, -1.0f);
            expect(tap.readLatestMono(full.data(), 8), "a full-capacity read should succeed");
            expect(isRamp(full, 12.0f), "the whole ring should hold the last eight samples in order");

            std::vector<float> partial(5, -1.0f);
            expect(tap.readLatestMono(partial.data(), 5), "a short read should succeed");
            expect(isRamp(partial, 15.0f),
                   "a short read should end where the full read does, not begin where it begins");
        }

        beginTest("a block longer than the ring keeps only its most recent samples");
        {
            AudioTap tap;
            tap.prepare(1, 8, 48000.0);

            // One call carrying more than the whole ring. The earlier samples would be overwritten
            // within this same call anyway, so only the last eight are stored -- but the write
            // position still has to advance by the full twenty, or the next read starts in the
            // wrong place.
            pushRamp(tap, 0.0f, 20);

            std::vector<float> window(8, -1.0f);
            expect(tap.readLatestMono(window.data(), 8), "an oversized block should not break the ring");
            expect(isRamp(window, 12.0f), "the ring should hold the block's last eight samples");
        }

        beginTest("a read larger than the ring is refused");
        {
            AudioTap tap;
            tap.prepare(1, 8, 48000.0);
            pushRamp(tap, 0.0f, 8);

            std::vector<float> window(16, sentinel);
            expect(! tap.readLatestMono(window.data(), 9), "a read past capacity should be refused");
            expect(window[0] == sentinel, "a refused read must not touch the destination");

            expect(! tap.readLatestMono(window.data(), 0), "a zero-length read should be refused");
            expect(! tap.readLatestMono(nullptr, 4), "a null destination should be refused");
        }

        beginTest("channels are averaged, not summed");
        {
            AudioTap tap;
            tap.prepare(2, 16, 48000.0);

            pushConstantPair(tap, 1.0f, 3.0f, 16);

            std::vector<float> window(16, -1.0f);
            expect(tap.readLatestMono(window.data(), 16), "a two-channel read should succeed");

            for (const float sample : window)
                expectEquals(sample, 2.0f);
        }

        beginTest("identical channels come back unchanged");
        {
            // The property that makes today's mono producer indistinguishable from a summing one:
            // if this returned 1.0f the average would be a sum, and every level in the plugin's
            // future stereo views would read twice as loud as it is.
            AudioTap tap;
            tap.prepare(2, 16, 48000.0);

            pushConstantPair(tap, 0.5f, 0.5f, 16);

            std::vector<float> window(16, -1.0f);
            expect(tap.readLatestMono(window.data(), 16), "a two-channel read should succeed");

            for (const float sample : window)
                expectEquals(sample, 0.5f);
        }

        beginTest("a producer supplying fewer channels is not diluted");
        {
            // A one-channel push into a two-channel ring duplicates the supplied channel rather
            // than leaving the second row at whatever it held. Left undone, the average would be
            // half the real level -- which looks like a quiet patch, not like a bug.
            AudioTap tap;
            tap.prepare(2, 16, 48000.0);

            std::vector<float> mono(16, 0.75f);
            const float* channels[] = { mono.data() };
            tap.push(channels, 1, 16);

            std::vector<float> window(16, -1.0f);
            expect(tap.readLatestMono(window.data(), 16), "an under-supplied push should still read");

            for (const float sample : window)
                expectEquals(sample, 0.75f);
        }

        beginTest("the tearing rule accepts exactly the slack the ring has");
        {
            // Decision 4, pinned directly. The reader may be overtaken by up to
            // capacity - numSamples samples and still hold a coherent window; one more than that
            // and part of what it copied has been overwritten.
            expect(AudioTap::isReadStillValid(1000, 1000, 64, 16), "a writer that did not move cannot tear");
            expect(AudioTap::isReadStillValid(1000, 1048, 64, 16), "48 samples of slack is the boundary");
            expect(! AudioTap::isReadStillValid(1000, 1049, 64, 16), "one past the boundary must be rejected");

            // A full-capacity read has no slack at all, which is the case most likely to be broken
            // by a plausible-looking off-by-one in the comparison.
            expect(AudioTap::isReadStillValid(1000, 1000, 64, 64), "an unmoved writer is valid at full capacity");
            expect(! AudioTap::isReadStillValid(1000, 1001, 64, 64), "any write at all tears a full-capacity read");
        }

        beginTest("push() and readLatestMono() perform no heap allocation");
        {
            AudioTap tap;

            // prepare() is the one call that allocates, and it is deliberately outside the counter:
            // it runs on the message thread, and measuring it would only confirm the thing its own
            // contract already states.
            tap.prepare(2, 4096, 48000.0);

            std::vector<float> left(512, 0.25f);
            std::vector<float> right(512, 0.5f);
            const float* channels[] = { left.data(), right.data() };

            std::vector<float> window(1024, 0.0f);

            // Warmed before measuring, so any first-call cost inside the class would be caught by
            // the steady-state count rather than excused by it.
            tap.push(channels, 2, 512);
            (void) tap.readLatestMono(window.data(), 1024);

            int pushAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                tap.push(channels, 2, 512);
                pushAllocations = counter.getCount();
            }

            int readAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                (void) tap.readLatestMono(window.data(), 1024);
                readAllocations = counter.getCount();
            }

            expectEquals(pushAllocations, 0);
            expectEquals(readAllocations, 0);

            // The harness's own self-check, repeated here rather than borrowed from
            // OvertoneEngineAllocationTests: run_unit_tests.py --filter AudioTap executes this
            // suite alone, and without a local self-check a global operator new replacement that
            // had stopped taking effect would turn both counts above into a silent pass.
            int sanityAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                auto* leaked = new float[64];
                sanityAllocations = counter.getCount();
                delete[] leaked;
            }

            expect(sanityAllocations > 0, "the allocation harness itself is not counting");
        }

        beginTest("a concurrent writer never yields an accepted frame that is torn");
        {
            // The end-to-end half of decision 4. It cannot assert that any particular read is
            // rejected -- that depends on timing this test does not control -- so it asserts the
            // property that actually matters and that a broken protocol violates: every window
            // reported as coherent IS coherent. The ramp is what makes that checkable, since a
            // frame stitched together from two different wraps is not consecutive.
            AudioTap tap;
            constexpr int capacity = 4096;
            constexpr int windowLength = 1024;
            tap.prepare(1, capacity, 48000.0);

            // Filled before the reader starts, so no accepted frame contains the leading silence a
            // short history produces -- that is a different case, tested above, and allowing it
            // here would make "consecutive" false for a correct read.
            pushRamp(tap, 0.0f, capacity);

            std::atomic<bool> writing { true };
            std::atomic<float> nextValue { (float) capacity };

            std::thread writer([&tap, &writing, &nextValue]
            {
                std::vector<float> block(256, 0.0f);

                while (writing.load(std::memory_order_relaxed))
                {
                    float value = nextValue.load(std::memory_order_relaxed);

                    for (auto& sample : block)
                        sample = value++;

                    nextValue.store(value, std::memory_order_relaxed);

                    const float* channels[] = { block.data() };
                    tap.push(channels, 1, (int) block.size());
                }
            });

            std::vector<float> window((size_t) windowLength, 0.0f);
            int accepted = 0;
            int rejected = 0;

            for (int attempt = 0; attempt < 2000; ++attempt)
            {
                if (tap.readLatestMono(window.data(), windowLength))
                {
                    ++accepted;

                    if (! isConsecutive(window))
                    {
                        expect(false, "an accepted frame was torn");
                        break;
                    }
                }
                else
                {
                    ++rejected;
                }
            }

            writing.store(false, std::memory_order_relaxed);
            writer.join();

            // Not an assertion about the accept/reject ratio, which is timing-dependent: only that
            // the loop did something, so a change that made every read fail outright cannot pass
            // this test by never checking a frame.
            expect(accepted + rejected == 2000, "every attempt should be counted");
            expect(accepted > 0, "no frame was ever accepted, so nothing was actually checked");

            // Kept in the log rather than asserted on -- it is the one number that says how hard
            // the protocol was exercised on this machine.
            logMessage("accepted " + juce::String(accepted) + " frames, rejected " + juce::String(rejected));
        }
    }

private:
    // A value no test ever pushes, so "the destination was left alone" is checkable rather than
    // being confused with a legitimately read sample.
    static constexpr float sentinel = -12345.0f;

    /** Pushes `numSamples` consecutive floats starting at `firstValue` into a one-channel tap. */
    void pushRamp(AudioTap& tap, const float firstValue, const int numSamples)
    {
        std::vector<float> block((size_t) numSamples, 0.0f);

        for (int sample = 0; sample < numSamples; ++sample)
            block[(size_t) sample] = firstValue + (float) sample;

        const float* channels[] = { block.data() };
        tap.push(channels, 1, numSamples);
    }

    /** Pushes `numSamples` of `left` and `right` into a two-channel tap. */
    void pushConstantPair(AudioTap& tap, const float left, const float right, const int numSamples)
    {
        std::vector<float> leftBlock((size_t) numSamples, left);
        std::vector<float> rightBlock((size_t) numSamples, right);

        const float* channels[] = { leftBlock.data(), rightBlock.data() };
        tap.push(channels, 2, numSamples);
    }

    /** True when `window` is `firstValue`, `firstValue + 1`, and so on. */
    [[nodiscard]] static bool isRamp(const std::vector<float>& window, const float firstValue)
    {
        for (size_t sample = 0; sample < window.size(); ++sample)
            if (window[sample] != firstValue + (float) sample)
                return false;

        return true;
    }

    /** True when every adjacent pair in `window` differs by exactly one. */
    [[nodiscard]] static bool isConsecutive(const std::vector<float>& window)
    {
        for (size_t sample = 1; sample < window.size(); ++sample)
            if (window[sample] - window[sample - 1] != 1.0f)
                return false;

        return true;
    }
};

static AudioTapTests audioTapTests;
