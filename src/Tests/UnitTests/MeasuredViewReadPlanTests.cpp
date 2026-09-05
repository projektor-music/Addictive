/*
  ==============================================================================

    MeasuredViewReadPlanTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <vector>

#include "Core/Analysis/AudioTap.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

/**
    The composition of two rules that are each correct alone: how many samples the measured view
    asks the tap for, and whether the tap can then certify that read as untorn.

    **Testing either half proves nothing.** `AudioTap::isReadStillValid()` is right -- a read
    covering the whole ring genuinely cannot be certified, because the writer only has to advance one
    sample to have reached back into it. The view's arithmetic was right too -- a window plus its
    trigger headroom, clamped so it fits the ring. Composed, they produced a view that froze: at
    192 kHz the 50 ms option asked for (50 + 50) x 192 = 19,200 samples against a 19,200-sample ring,
    leaving zero slack, so every read was refused and the trace never moved again.

    That shipped with `AudioTapTests` green, `WaveformTriggerTests` green and every measured-view
    screenshot baseline green, because nothing put the two rules together. It is the same shape as
    the 2026-09-04 tension-drag finding: when a behaviour composes two mappings, test the
    composition, not the halves.

    Swept across every rate a host is likely to run rather than at 44.1 kHz alone. The defect existed
    only at the top of that range, which is exactly why a single-rate case would have missed it.
*/
class MeasuredViewReadPlanTests : public juce::UnitTest
{
public:
    MeasuredViewReadPlanTests() : juce::UnitTest("Measured view read plan", "Core") {}

    void runTest() override
    {
        // The rates in common use, up to the one the ring is sized for. 192 kHz is not an
        // afterthought here: it is the only rate at which the original defect appeared.
        const std::vector<double> rates { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 };

        beginTest("every offered window leaves the tap enough slack to certify the read");
        {
            for (const double rate : rates)
            {
                for (const double window : offeredWindows())
                {
                    const auto plan = WaveformMeasuredViewComponent::planRead(window, rate, capacity);

                    expect(plan.historySamples >= 2, describe("nothing readable at all", rate, window));

                    // The claim, stated through the tap's own rule rather than restated as
                    // arithmetic: a writer that advanced a generous block during the copy must
                    // still leave the read certifiable.
                    expect(AudioTap::isReadStillValid(0, (std::uint64_t) largestBlock,
                                                      capacity, plan.historySamples),
                           describe("a block-sized write during the copy invalidates the read",
                                    rate, window));
                }
            }
        }

        beginTest("the drawn window never exceeds what was read, and is never empty");
        {
            for (const double rate : rates)
            {
                for (const double window : offeredWindows())
                {
                    const auto plan = WaveformMeasuredViewComponent::planRead(window, rate, capacity);

                    expect(plan.windowSamples >= 2, describe("nothing to draw", rate, window));
                    expect(plan.windowSamples <= plan.historySamples,
                           describe("the trace draws more than was read", rate, window));
                }
            }
        }

        beginTest("a faster host shortens the window rather than refusing the read");
        {
            // The documented degradation, asserted rather than merely claimed in a comment. The
            // longest window at the highest rate is where the ring runs out; what must not happen
            // there is the read failing.
            const double longest = offeredWindows().back();

            const auto atBase = WaveformMeasuredViewComponent::planRead(longest, 44100.0, capacity);
            const auto atTop = WaveformMeasuredViewComponent::planRead(longest,
                                                                       Constants::analysisMaxSampleRate,
                                                                       capacity);

            expect(atTop.windowSamples >= 2, "the longest window is unservable at the top rate");
            expect(AudioTap::isReadStillValid(0, (std::uint64_t) largestBlock, capacity,
                                              atTop.historySamples),
                   "the longest window at the top rate cannot be certified");

            // Compared as durations, since sample counts at two different rates are not comparable
            // numbers. The top rate may draw less time; it must never draw more.
            const double drawnAtBase = (double) atBase.windowSamples * 1000.0 / 44100.0;
            const double drawnAtTop = (double) atTop.windowSamples * 1000.0 / Constants::analysisMaxSampleRate;

            expect(drawnAtTop <= drawnAtBase + 1.0,
                   "a faster host somehow draws more time than a slower one");
        }

        beginTest("a tap that cannot serve a read says so instead of guessing");
        {
            expectEquals(WaveformMeasuredViewComponent::planRead(20.0, 0.0, capacity).historySamples, 0,
                         "an unprepared tap must not produce a plan");
            expectEquals(WaveformMeasuredViewComponent::planRead(20.0, 44100.0, 0).historySamples, 0,
                         "a ring of nothing must not produce a plan");
            expectEquals(WaveformMeasuredViewComponent::planRead(20.0, 44100.0, 8).historySamples, 0,
                         "a ring smaller than the reserved slack must not produce a plan");
        }
    }

private:
    static constexpr int capacity = Constants::analysisTapCapacitySamples;

    // Larger than any block a host is known to ask for, so passing the validity check here means
    // passing it in practice with room to spare.
    static constexpr int largestBlock = 8192;

    /**
        The windows the display actually offers, plus the shared ceiling itself.

        Read from the shipping config rather than restated, so adding an option to the menu puts it
        under this file's assertions automatically -- which is the whole reason this is a test rather
        than a comment beside the option list.
    */
    static std::vector<double> offeredWindows()
    {
        auto windows = ConfigFactory::getInstance()
                           .getWaveformDisplayConfig(ConfigKeys::WaveformDisplayComponent)
                           .getTimeOptionsMilliseconds();

        windows.push_back(Constants::analysisMaxWindowMilliseconds);

        return windows;
    }

    /** A failure message naming the rate and window it came from, since every case sweeps both. */
    static juce::String describe(const juce::String& what, const double rate, const double window)
    {
        return what + " (" + juce::String(rate, 0) + " Hz, " + juce::String(window, 1) + " ms)";
    }
};

static MeasuredViewReadPlanTests measuredViewReadPlanTests;
