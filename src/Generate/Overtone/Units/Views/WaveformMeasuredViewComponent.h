/*
  ==============================================================================

    WaveformMeasuredViewComponent.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "Graphics/Configs/ConfigKeys.h"

#include "Core/Analysis/AudioTap.h"

#include "WaveformViewComponent.h"
#include "WaveformMeasuredViewConfig.h"

//==============================================================================
/**
    A triggered oscilloscope over the generator's actual output: what the plugin is hearing, drawn
    on a time axis.

    **It is the counterpart to the computed view, and the pair only makes sense as a pair.** The
    computed view draws what the harmonic arrays describe; this draws what comes out after the
    envelope, the output module and every modulator have had their say. A patch whose computed trace
    is at full height and whose measured trace is flat is muted, or its envelope has closed -- and
    seeing those two pictures disagree is the whole reason the block carries both.

    **The axis is time, not phase**, which is the other half of that contrast. A window is a
    duration in milliseconds chosen by the user, so the same patch drawn an octave higher shows
    twice as many cycles. The computed view's axis is one period regardless of pitch.

    **Why a user-chosen window rather than a detected period**: the harmonic ratio array exists
    precisely to allow an inharmonic series, and the planned remap insert is what will start writing
    arbitrary ratios into it -- so cycle detection would work today and silently degrade exactly
    when that lands. Triggering survives inharmonic content because it needs a crossing, never a
    period; the trace is simply less stable there, which is honest rather than broken.

    **Two vertical scale modes, and Absolute does NOT mean what it means in the computed view.**
    Normalised divides by the frame's own peak, as it does there. Absolute divides by **full scale**
    -- a fixed +/-1 -- because this signal has already passed through the output module and the
    envelope, so the default sawtooth's peak would be a yardstick from a different measurement
    entirely. Full scale is what a real scope shows, and it is what makes clipping visible. Neither
    reference is wrong for the other's job, and both headers say so.

    **The trace is a polyphonic sum and is unreadable above one or two voices.** That is an accepted
    cost of tapping after the voice summation rather than a defect: the tap sees the generator's
    output, which is what makes it comparable against a scope later in the chain.

    **Channels are averaged to mono**, which its producer being mono makes a distinction without a
    difference today. It matters as a contract: the first stereo tap will show a null where
    out-of-phase content cancels, and that null is not audible as one.

    Threading and refresh: message thread only. It owns a juce::Timer rather than subscribing to a
    shared editor tick, because the timer's lifetime then tracks the view's own -- a block showing
    the computed view runs nothing, with no subscription to manage and no "is anyone looking at
    this" bookkeeping. The timer runs only while the view is showing.

    **A failed read keeps the previous frame and repaints nothing.** AudioTap::readLatestMono()
    returning false means the writer lapped the reader mid-copy, which is ordinary; redrawing stale
    data as though the read had succeeded would turn a non-event into a visible stutter.

    `tap` is held by reference and must outlive this component.
*/
class WaveformMeasuredViewComponent  : public WaveformViewComponent,
                                       private juce::Timer
{
public:
    /**
        Resolves `key`'s config and sizes the working buffers to the tap's ceiling.

        Does not start the timer -- that follows visibility, so a view built into a block showing a
        different view costs nothing. The buffers are sized from
        Constants::analysisTapCapacitySamples rather than from the tap's current capacity, so they
        are correct before the tap has been prepared and never need resizing afterwards.

        Throws if `key` was never registered.

        @param key          Key for this view's own style and behaviour config.
        @param tapReference The tap this view reads. Must outlive this component.
    */
    WaveformMeasuredViewComponent(ConfigKeys::WaveformMeasuredViewType key,
                                  const AudioTap& tapReference);

    /** Stops the timer. Required: juce::Timer must not outlive the object it calls back into. */
    ~WaveformMeasuredViewComponent() override;

    /** True: this view offers Normalised and Absolute, and Absolute means full scale here. */
    [[nodiscard]] bool supportsScaleModes() const override { return true; }

    /** True: its axis is time, so how much of it to show is the user's choice. */
    [[nodiscard]] bool supportsTimeBase() const override { return true; }

    /** Which scale mode the trace is currently drawn in. */
    [[nodiscard]] ScaleMode getScaleMode() const override { return scaleMode; }

    /**
        Switches scale mode and repaints.

        Public for the same reason the computed view's is: a headless test can pose a mode without
        opening a menu, which it cannot do. Silent when the mode is already the one asked for.

        @param mode The scale mode to draw the trace in from now on.
    */
    void setScaleMode(ScaleMode mode) override;

    /** How long a window the trace currently draws, in milliseconds. */
    [[nodiscard]] double getWindowMilliseconds() const override { return windowMilliseconds; }

    /**
        Sets the window the trace draws, in milliseconds.

        Clamped to Constants::analysisMaxWindowMilliseconds, because that is what the tap's ring was
        sized for -- a longer window would leave the trigger no history to search back through, and
        would shorten its search silently rather than failing. Takes effect on the next tick.

        @param milliseconds The window length to draw from now on.
    */
    void setWindowMilliseconds(double milliseconds) override;

    /** "Measured" -- what the generator is actually putting out, as opposed to what it describes. */
    [[nodiscard]] juce::String getDisplayName() const override { return "Measured"; }

    /**
        Polls the tap once and redraws, outside the timer.

        Exists for the headless screenshot harness, which never runs a timer: it is the only way to
        put a deterministic frame on screen. Safe to call at any time; it does the same work a tick
        does, including keeping the previous frame on a failed read.
    */
    void refreshNow() override;

    void paint(juce::Graphics&) override;

    /** One pixel column's vertical extent: the lowest and highest sample that lands in it. */
    struct ColumnExtent
    {
        float lowest = 0.0f;
        float highest = 0.0f;
    };

    /**
        Reduces `length` samples to one lowest/highest pair per column, writing `columns` of them.

        What a scope and every DAW draw, and the reason is accuracy before it is speed. Once the
        window holds more samples than the view is wide, a polyline with one point per sample shows
        whichever sample each column happened to land on -- so the trace stops being the waveform and
        becomes a moire of the sampling. A 1 s window at 44.1 kHz is 44,100 points fighting over a few
        hundred columns. Taking each column's true extremes instead draws the real envelope, and the
        point count stops depending on the window at all.

        Every input sample lies within its own column's extent, so nothing is skipped -- a peak one
        sample wide still reaches the edge of the trace rather than being sampled past.

        Writes nothing and reads nothing when `columns` or `length` is not positive, so a caller may
        hand it a degenerate view without checking first.

        @param samples The captured frame.
        @param length  How many of `samples` are live.
        @param columns How many pairs to write; the view's pixel width.
        @param out     Buffer of at least `columns` entries, fully overwritten.
    */
    static void computeColumnExtents(const float* samples, int length, int columns, ColumnExtent* out);

    /**
        How many points the trace draws for a frame of `length` samples in a view `width` wide.

        Bounded by the width rather than by the window, which is the property the column reduction
        exists to provide: a longer window costs no more to draw than a short one.

        @param length How many samples the frame holds.
        @param width  The view's pixel width.
    */
    [[nodiscard]] static int tracePointsFor(int length, int width);

    /**
        How many samples one capture reads, and how many of them it draws.

        `historySamples` is what is copied out of the tap; `windowSamples` is the part of it the
        trace shows. The difference is the older history the trigger searches backwards through.
        Both are zero when nothing can be served.
    */
    struct ReadPlan
    {
        int windowSamples = 0;
        int historySamples = 0;
    };

    /**
        Works out how much of the tap one capture may take, and how much of that is drawn.

        Answers zeros when nothing can be served -- an unprepared tap, or a ring too small to leave
        any slack -- so a caller tests the result rather than the inputs.

        **It never asks for the whole ring**, which is the reason this is a named rule rather than
        two lines inside the capture. A read is certified against the ring's spare room, so asking
        for every sample makes the read uncertifiable and the view freezes; reserving
        Constants::analysisReadSlackMilliseconds is what makes "a faster host draws a shorter
        window" actually true instead of merely claimed.

        Static and pure so its composition with AudioTap's own certification rule can be asserted
        directly. That is the only way to see this class of failure, since each half is correct
        alone.

        @param windowMilliseconds How much time the trace is asked to show.
        @param sampleRate         The tap's rate. Zero or less yields zeros.
        @param capacity           The ring's length per channel, in samples.
    */
    [[nodiscard]] static ReadPlan planRead(double windowMilliseconds, double sampleRate, int capacity);

    /**
        Whether this view is currently sampling the tap.

        False while it is off screen, which is the point of the timer following visibility: a view
        nobody is looking at costs nothing. **True is what a showing view must report** -- one that
        is on screen and not capturing is a frozen picture, which is precisely the state this class
        shipped in until 2026-09-05.
    */
    [[nodiscard]] bool isCapturing() const { return isTimerRunning(); }

    /** Starts the timer while showing and stops it otherwise, so a hidden view costs nothing. */
    void visibilityChanged() override;

    /**
        Re-evaluates the timer when this view gains or loses a parent.

        Required IN ADDITION to visibilityChanged(), not instead of it, and the ordering inside
        juce::Component is the whole reason: addAndMakeVisible() calls setVisible() **before** it
        attaches the child, so the visibility callback always fires while the view still has no
        parent -- and isShowing() walks to a null parent, finds no peer and answers false. Every
        caller in this plugin adds these views that way, so without this hook the timer never
        started at all and both measured views drew a permanently empty frame.
    */
    void parentHierarchyChanged() override;

private:
    /** Starts or stops the timer so it matches isShowing(). The one place that decision is made. */
    void updateTimerState();

    /** Reads the tap, finds the trigger point, copies the window into `frame`, and repaints. */
    void captureFrame();

    void timerCallback() override;

    const WaveformMeasuredViewConfig& config;

    // The one connection to the rest of the plugin, and it is a read. This view has no write path
    // to anything by design.
    const AudioTap& tap;

    // Both sized once at construction to the analysis ceiling and never resized, so a tick performs
    // no allocation. `history` is what the trigger searches; `frame` is the part of it being drawn.
    std::vector<float> history;
    std::vector<float> frame;

    // One entry per pixel column, reused across paints and grown only when the view widens, so a
    // paint allocates nothing at a steady size.
    std::vector<ColumnExtent> columnExtents;

    // How much of `frame` is live. The rest is stale from an earlier, longer window and is not drawn.
    int frameLength = 0;

    // The drawn frame's own peak, recomputed only when a frame is captured -- a property of the
    // data, the same way the computed view stores its cycle's peak rather than measuring per paint.
    float framePeak = 0.0f;

    ScaleMode scaleMode = ScaleMode::Normalised;

    double windowMilliseconds = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformMeasuredViewComponent)
};
