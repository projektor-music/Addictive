/*
  ==============================================================================

    WaveformMeasuredViewComponent.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "WaveformMeasuredViewComponent.h"

#include <algorithm>
#include <cmath>

#include "Core/Analysis/WaveformTrigger.h"
#include "Core/Managers/ColorManager.h"
#include "Core/Util/Constants.h"
#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

WaveformMeasuredViewComponent::WaveformMeasuredViewComponent(const ConfigKeys::WaveformMeasuredViewType key,
                                                             const AudioTap& tapReference)
    : config(ConfigFactory::getInstance().getWaveformMeasuredViewConfig(key)),
      tap(tapReference)
{
    // Sized from the ceiling rather than from tap.getCapacityPerChannel(), which is zero until the
    // host has prepared the tap -- and this view can be built, laid out and painted before that
    // happens. Sizing once here is also what keeps a tick allocation-free.
    history.assign((size_t) Constants::analysisTapCapacitySamples, 0.0f);
    frame.assign((size_t) Constants::analysisTapCapacitySamples, 0.0f);

    windowMilliseconds = std::min(config.getDefaultWindowMilliseconds(),
                                  Constants::analysisMaxWindowMilliseconds);
}

WaveformMeasuredViewComponent::~WaveformMeasuredViewComponent()
{
    // Required rather than tidy: a running juce::Timer calls back into this object, so one left
    // running past the destructor calls into freed memory on its next tick.
    stopTimer();
}

void WaveformMeasuredViewComponent::visibilityChanged()
{
    updateTimerState();
}

void WaveformMeasuredViewComponent::parentHierarchyChanged()
{
    updateTimerState();
}

void WaveformMeasuredViewComponent::updateTimerState()
{
    // The timer follows visibility, which is decision 5's whole argument for the view owning one
    // rather than subscribing to a shared editor tick: a block showing a different view runs
    // nothing, and there is no subscription to manage or "is anyone looking at this" bookkeeping.
    //
    // Reached from BOTH callbacks, and that is not belt and braces -- it is the fix for a view that
    // never ticked at all. juce::Component::addAndMakeVisible() calls setVisible() before attaching
    // the child, so the visibility callback always arrives while this view still has no parent, and
    // isShowing() answers false every time. The hierarchy callback is the one that arrives after the
    // parent is set, and it is what actually starts the timer in practice.
    if (isShowing())
    {
        if (! isTimerRunning())
            startTimerHz(config.getRefreshHz());
    }
    else
    {
        stopTimer();
    }
}

void WaveformMeasuredViewComponent::timerCallback()
{
    captureFrame();
}

void WaveformMeasuredViewComponent::refreshNow()
{
    captureFrame();
}

void WaveformMeasuredViewComponent::computeColumnExtents(const float* samples, const int length,
                                                        const int columns, ColumnExtent* out)
{
    if (samples == nullptr || out == nullptr || length <= 0 || columns <= 0)
        return;

    for (int column = 0; column < columns; ++column)
    {
        // Boundaries derived from the column index rather than by stepping a running position, so
        // the columns tile the frame exactly and the last one reaches its final sample. In 64-bit
        // because length * columns overflows an int at a 1 s window on a wide view.
        const int first = (int) ((std::int64_t) column * length / columns);
        const int last = (int) ((std::int64_t) (column + 1) * length / columns);

        // A column narrower than one sample still owns the sample under it, which is what keeps
        // this correct when the frame is shorter than the view is wide.
        const int from = juce::jmin(first, length - 1);
        const int to = juce::jmax(last, from + 1);

        float lowest = samples[from];
        float highest = samples[from];

        for (int sample = from + 1; sample < to && sample < length; ++sample)
        {
            lowest = juce::jmin(lowest, samples[sample]);
            highest = juce::jmax(highest, samples[sample]);
        }

        out[column] = { lowest, highest };
    }
}

int WaveformMeasuredViewComponent::tracePointsFor(const int length, const int width)
{
    if (length < 2 || width <= 0)
        return 0;

    // Two per column once the frame outgrows the view -- the column's floor and its ceiling. Below
    // that the samples are drawn as they are, since there is nothing to reduce.
    return length <= width ? length : width * 2;
}

WaveformMeasuredViewComponent::ReadPlan WaveformMeasuredViewComponent::planRead(const double windowMilliseconds,
                                                                                const double sampleRate,
                                                                                const int capacity)
{
    if (sampleRate <= 0.0 || capacity < 2)
        return {};

    // Reserved before anything else is measured, so every number below is bounded by what can
    // actually be read rather than by what the ring holds. Asking for the whole ring leaves the
    // validity check no room at all and refuses every read -- see the constant's own comment for
    // the case that shipped.
    const int slackSamples = (int) std::lround(Constants::analysisReadSlackMilliseconds
                                                   * sampleRate / 1000.0);
    const int readableSamples = capacity - slackSamples;

    if (readableSamples < 2)
        return {};

    // Two samples is the shortest thing that can be drawn as a line at all. The upper clamp is what
    // is readable, which a window reaches only if the host's rate is above the one the ring was
    // sized for -- and there the window genuinely shortens rather than the read failing.
    const int windowSamples = std::clamp((int) std::lround(windowMilliseconds * sampleRate / 1000.0),
                                         2, readableSamples);

    // The trigger needs history OLDER than what is drawn, to search backwards through for a
    // crossing. Without it the search has nowhere to move and every frame starts at the newest
    // sample, which is exactly the untriggered sliding this view exists to avoid.
    const int headroomSamples = (int) std::lround(Constants::analysisTriggerHeadroomMilliseconds
                                                      * sampleRate / 1000.0);

    return { windowSamples, std::min(readableSamples, windowSamples + headroomSamples) };
}

void WaveformMeasuredViewComponent::captureFrame()
{
    const int capacity = tap.getCapacityPerChannel();
    const double sampleRate = tap.getSampleRate();

    // An unprepared tap is not an error state to report: the plugin genuinely has no audio yet, and
    // the flat line the untouched frame already draws is the right picture of that.
    if (capacity <= 0 || sampleRate <= 0.0)
        return;

    const auto plan = planRead(windowMilliseconds, sampleRate, capacity);

    if (plan.historySamples < 2)
        return;

    const int windowSamples = plan.windowSamples;
    const int historySamples = plan.historySamples;

    // The one place decision 4 becomes visible. False means the writer lapped this read mid-copy,
    // which is ordinary -- so the previous frame stands and nothing repaints. Redrawing stale data
    // as though the read had succeeded would turn a non-event into a visible stutter.
    if (! tap.readLatestMono(history.data(), historySamples))
        return;

    const int start = WaveformTrigger::findStart(history.data(), historySamples, windowSamples,
                                                 config.getHysteresisFraction());

    // Only an unservable request answers -1, which the clamps above have already ruled out. Treated
    // as "keep the previous frame" anyway rather than asserted, because a view that drew garbage on
    // an arithmetic slip is worse than one that holds still.
    if (start < 0)
        return;

    std::copy(history.begin() + start, history.begin() + start + windowSamples, frame.begin());
    frameLength = windowSamples;

    // Stored beside the frame rather than measured per paint, for the same reason the computed view
    // stores its cycle's peak: it is a property of the captured data, not of the drawing.
    framePeak = 0.0f;

    for (int sample = 0; sample < frameLength; ++sample)
        framePeak = std::max(framePeak, std::abs(frame[(size_t) sample]));

    repaint();
}

void WaveformMeasuredViewComponent::setScaleMode(const ScaleMode mode)
{
    if (scaleMode == mode)
        return;

    scaleMode = mode;

    // Only the divisor changed, so nothing is re-captured -- the frame is the same audio drawn
    // against a different reference.
    repaint();
}

void WaveformMeasuredViewComponent::setWindowMilliseconds(const double milliseconds)
{
    // Clamped rather than trusted: the ring was sized for this ceiling, and a longer window would
    // eat the headroom the trigger searches instead of failing outright. Silent shortening is
    // exactly the kind of degradation that reads as a design choice, so it is prevented here.
    const double clamped = std::clamp(milliseconds, 1.0, Constants::analysisMaxWindowMilliseconds);

    if (juce::approximatelyEqual(windowMilliseconds, clamped))
        return;

    windowMilliseconds = clamped;

    // Not re-captured here: the next tick redraws at the new length anyway, and capturing from a
    // click handler would put a tap read on the menu's callback for no benefit.
}

void WaveformMeasuredViewComponent::paint(juce::Graphics& g)
{
    // getLocalBounds() and no inset of its own: the host hands this view the content box its padding
    // already carved out, the same contract the computed view follows.
    const auto content = getLocalBounds();

    if (content.getWidth() <= 0 || content.getHeight() <= 0)
        return;

    const auto plot = content.toFloat();
    const float centreY = plot.getCentreY();
    const float halfHeight = plot.getHeight() * 0.5f;

    // Absolute is full scale here, NOT the computed view's default-sawtooth peak. This signal has
    // already passed through the envelope and the output module, so that reference would be a
    // yardstick from a different measurement; full scale is what a real scope shows and is where
    // clipping becomes visible.
    const float reference = scaleMode == ScaleMode::Absolute ? 1.0f : framePeak;

    // A silent frame draws a flat centre line rather than dividing by zero. Any positive divisor
    // gives that same line for an all-zero frame, so 1 is a placeholder for a number that cannot
    // matter -- not a fallback scale.
    const float divisor = reference > 0.0f ? reference : 1.0f;

    juce::Path trace;

    // Before the first successful capture there is nothing to draw and nothing to draw it from, so
    // the centre line stands in. It is the same picture silence produces, which is correct: an
    // unprepared tap and a silent instrument look alike because they are alike.
    if (frameLength < 2)
    {
        trace.startNewSubPath(plot.getX(), centreY);
        trace.lineTo(plot.getRight(), centreY);
    }
    else if (frameLength <= content.getWidth())
    {
        // Fewer samples than columns: drawn as they are, because there is nothing to reduce and
        // interpolating between them is the picture the eye expects at these window lengths.
        trace.preallocateSpace(frameLength * 3);

        for (int sample = 0; sample < frameLength; ++sample)
        {
            const float x = plot.getX() + plot.getWidth()
                            * ((float) sample / (float) (frameLength - 1));
            const float y = centreY - halfHeight * (frame[(size_t) sample] / divisor);

            if (sample == 0)
                trace.startNewSubPath(x, y);
            else
                trace.lineTo(x, y);
        }
    }
    else
    {
        // One vertical segment per column, spanning the samples that land in it. See
        // computeColumnExtents() for why this is about accuracy before it is about cost: a polyline
        // through every sample shows whichever one each column happened to hit, which at a long
        // window is a moire rather than a waveform.
        const int columns = content.getWidth();

        // Resized rather than allocated per paint. It only grows when the view does, so a steady
        // window costs nothing after the first frame at a given size.
        if ((int) columnExtents.size() < columns)
            columnExtents.resize((size_t) columns);

        computeColumnExtents(frame.data(), frameLength, columns, columnExtents.data());

        trace.preallocateSpace(columns * 6);

        for (int column = 0; column < columns; ++column)
        {
            const float x = plot.getX() + (float) column;
            const float highY = centreY - halfHeight * (columnExtents[(size_t) column].highest / divisor);
            const float lowY = centreY - halfHeight * (columnExtents[(size_t) column].lowest / divisor);

            if (column == 0)
                trace.startNewSubPath(x, highY);
            else
                trace.lineTo(x, highY);

            trace.lineTo(x, lowY);
        }
    }

    // Load-bearing in absolute mode rather than defensive: a signal louder than full scale genuinely
    // draws past the box, and this is what keeps it off the block's neighbours in the row.
    juce::Graphics::ScopedSaveState saved(g);
    g.reduceClipRegion(content);

    const auto& traceRole = ConfigFactory::getInstance().getStateColorConfig(config.getTraceKey());
    g.setColour(ColorManager::getInstance().get(traceRole.getBase()));
    g.strokePath(trace, juce::PathStrokeType(config.getTraceThickness(), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
