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

void WaveformMeasuredViewComponent::captureFrame()
{
    const int capacity = tap.getCapacityPerChannel();
    const double sampleRate = tap.getSampleRate();

    // An unprepared tap is not an error state to report: the plugin genuinely has no audio yet, and
    // the flat line the untouched frame already draws is the right picture of that.
    if (capacity <= 0 || sampleRate <= 0.0)
        return;

    // Two samples is the shortest thing that can be drawn as a line at all. The upper clamp is the
    // ring itself, which a window can only reach if the host's rate is above the ceiling the ring
    // was sized for -- in which case the window shortens rather than the read failing.
    const int windowSamples = std::clamp((int) std::lround(windowMilliseconds * sampleRate / 1000.0),
                                         2, capacity);

    // The trigger needs history OLDER than what is drawn, to search backwards through for a
    // crossing. Without it the search has nowhere to move and every frame starts at the newest
    // sample, which is exactly the untriggered sliding this view exists to avoid.
    const int headroomSamples = (int) std::lround(Constants::analysisTriggerHeadroomMilliseconds
                                                  * sampleRate / 1000.0);
    const int historySamples = std::min(capacity, windowSamples + headroomSamples);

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
    else
    {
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

    // Load-bearing in absolute mode rather than defensive: a signal louder than full scale genuinely
    // draws past the box, and this is what keeps it off the block's neighbours in the row.
    juce::Graphics::ScopedSaveState saved(g);
    g.reduceClipRegion(content);

    const auto& traceRole = ConfigFactory::getInstance().getStateColorConfig(config.getTraceKey());
    g.setColour(ColorManager::getInstance().get(traceRole.getBase()));
    g.strokePath(trace, juce::PathStrokeType(config.getTraceThickness(), juce::PathStrokeType::curved,
                                             juce::PathStrokeType::rounded));
}
