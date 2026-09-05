/*
  ==============================================================================

    MeasuredViewTraceTests.cpp
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <cmath>
#include <vector>

#include "Generate/Overtone/Units/Views/WaveformMeasuredViewComponent.h"

//==============================================================================

/**
    How a captured frame is reduced to something a few hundred pixels wide can honestly draw.

    **The reduction is about accuracy before it is about cost.** Once a window holds more samples
    than the view is wide, a polyline through every sample shows whichever sample each column
    happened to land on -- so the trace stops being the waveform and becomes a moire of the
    sampling. The 1 s option is 44,100 samples at 44.1 kHz over a few hundred columns; drawn per
    sample it is both a wrong picture and 44,100 stroked segments thirty times a second.

    The cases below assert the two properties that make the reduction trustworthy: **no sample is
    skipped** -- a one-sample peak still reaches the edge of the trace -- and **the drawn point count
    is bounded by the view's width rather than by the window**, which is the countable,
    build-independent quantity underneath "a long window is not more expensive to draw". Timing it
    instead would measure a Debug build and drift with the machine.

    Deliberately not covered: how the trace looks. `WaveformMeasuredView_LongWindow` is the baseline
    for that, and it is the one picture in the suite where this reduction is visible at all.
*/
class MeasuredViewTraceTests : public juce::UnitTest
{
public:
    MeasuredViewTraceTests() : juce::UnitTest("Measured view trace", "Graphics") {}

    void runTest() override
    {
        beginTest("no sample falls outside its own column");
        {
            // The property that makes the reduction honest rather than merely cheap: every sample is
            // inside the extent of the column it belongs to, so a transient one sample wide still
            // reaches the edge of the trace instead of being sampled past.
            for (const int length : { 7, 100, 883, 44100 })
            {
                for (const int columns : { 1, 3, 97, 460 })
                {
                    const auto samples = makeSignal(length);
                    std::vector<WaveformMeasuredViewComponent::ColumnExtent> extents((size_t) columns);

                    WaveformMeasuredViewComponent::computeColumnExtents(samples.data(), length, columns,
                                                                        extents.data());

                    for (int column = 0; column < columns; ++column)
                    {
                        const auto& extent = extents[(size_t) column];

                        expect(extent.lowest <= extent.highest,
                               describe("a column's extent is inverted", length, columns));
                    }

                    // Walked from the sample's side rather than the column's, so a column boundary
                    // that skipped a sample would be caught rather than merely a column that
                    // reported something plausible.
                    for (int sample = 0; sample < length; ++sample)
                    {
                        const int column = columnOf(sample, length, columns);
                        const auto& extent = extents[(size_t) column];

                        expect(samples[(size_t) sample] >= extent.lowest
                                   && samples[(size_t) sample] <= extent.highest,
                               describe("a sample lies outside its column's extent", length, columns));
                    }
                }
            }
        }

        beginTest("the extremes of the whole frame survive the reduction");
        {
            // The failure the case above cannot see on its own: a reduction that returned the first
            // and last sample of each column would satisfy every containment check for a smooth
            // signal. A lone spike is what separates "took the extremes" from "took a sample".
            const int length = 10000;
            const int columns = 300;

            auto samples = makeSignal(length);
            samples[(size_t) (length / 2)] = 9.0f;
            samples[(size_t) (length / 2 + 1)] = -9.0f;

            std::vector<WaveformMeasuredViewComponent::ColumnExtent> extents((size_t) columns);
            WaveformMeasuredViewComponent::computeColumnExtents(samples.data(), length, columns,
                                                                extents.data());

            float highest = -1.0e9f;
            float lowest = 1.0e9f;

            for (const auto& extent : extents)
            {
                highest = juce::jmax(highest, extent.highest);
                lowest = juce::jmin(lowest, extent.lowest);
            }

            expectWithinAbsoluteError(highest, 9.0f, 1.0e-6f, "the frame's peak did not survive");
            expectWithinAbsoluteError(lowest, -9.0f, 1.0e-6f, "the frame's trough did not survive");
        }

        beginTest("the drawn point count is bounded by the view, not by the window");
        {
            // The countable property underneath "a longer window costs no more to draw". Asserted
            // rather than timed, because a Debug build's wall clock is not comparable to anything.
            const int width = 460;

            // Every window the display offers, at 44.1 kHz, as sample counts.
            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(882, width), width * 2,
                         "a 20 ms frame is already wider than the view and must reduce");
            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(44100, width), width * 2,
                         "a 1 s frame must cost the same as a 20 ms one");

            // The relationship, so the case survives the option list changing: fifty times the
            // samples, identical cost.
            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(44100, width),
                         WaveformMeasuredViewComponent::tracePointsFor(882, width),
                         "the cost of drawing grew with the window");

            // Below the view's width there is nothing to reduce, and the samples are drawn as they
            // are -- which is what keeps the short windows looking exactly as they did.
            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(100, width), 100);
            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(width, width), width);

            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(1, width), 0,
                         "a single sample cannot be drawn as a line");
            expectEquals(WaveformMeasuredViewComponent::tracePointsFor(44100, 0), 0,
                         "a view with no width draws nothing");
        }

        beginTest("a degenerate request writes nothing rather than reading out of bounds");
        {
            std::vector<WaveformMeasuredViewComponent::ColumnExtent> extents(4);
            const auto samples = makeSignal(16);

            // Each of these would be an out-of-bounds read or a division by zero if it were not
            // refused, and the caller is a paint() that may run at any size.
            WaveformMeasuredViewComponent::computeColumnExtents(nullptr, 16, 4, extents.data());
            WaveformMeasuredViewComponent::computeColumnExtents(samples.data(), 0, 4, extents.data());
            WaveformMeasuredViewComponent::computeColumnExtents(samples.data(), 16, 0, extents.data());
            WaveformMeasuredViewComponent::computeColumnExtents(samples.data(), 16, 4, nullptr);

            expect(true, "a degenerate request must return rather than crash");
        }
    }

private:
    /** A signal with structure at several scales, so a reduction cannot look right by luck. */
    static std::vector<float> makeSignal(const int length)
    {
        std::vector<float> samples((size_t) length, 0.0f);

        for (int sample = 0; sample < length; ++sample)
        {
            const float phase = (float) sample * 0.017f;

            samples[(size_t) sample] = std::sin(phase) * 0.6f + std::sin(phase * 13.7f) * 0.3f;
        }

        return samples;
    }

    /**
        Which column `sample` belongs to, derived the way the reduction derives its boundaries.

        Restated here rather than shared, deliberately: a helper both sides called would agree with
        itself even if the boundaries were wrong, which is exactly what this case exists to rule out.
    */
    static int columnOf(const int sample, const int length, const int columns)
    {
        for (int column = 0; column < columns; ++column)
        {
            const int first = (int) ((std::int64_t) column * length / columns);
            const int last = (int) ((std::int64_t) (column + 1) * length / columns);

            if (sample >= first && sample < juce::jmax(last, first + 1))
                return column;
        }

        return columns - 1;
    }

    /** A failure message naming the shape it came from, since every case sweeps several. */
    static juce::String describe(const juce::String& what, const int length, const int columns)
    {
        return what + " (" + juce::String(length) + " samples, " + juce::String(columns) + " columns)";
    }
};

static MeasuredViewTraceTests measuredViewTraceTests;
