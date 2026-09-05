/*
  ==============================================================================

    SpectrumMeasuredViewComponent.h
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

#include "Graphics/Configs/ConfigKeys.h"

#include "Core/Analysis/AudioTap.h"
#include "Core/Analysis/SpectrumAnalyser.h"

#include "WaveformViewComponent.h"
#include "SpectrumMeasuredViewConfig.h"

//==============================================================================
/**
    A fixed 20 Hz - 22.5 kHz spectrum analyser over the generator's summed output, on a log
    frequency axis and a dB vertical one.

    **It is a measurement instrument, not a picture of the generator's data**, and that distinction
    is the whole reason its axis is what it is. A standard full-range axis is what lets the spectrum
    be read against another scope later in the signal chain, which is how a user works out what the
    effects and the mixer in between are doing to the sound. An axis private to this block could not
    be compared with anything.

    *Rejected:* a **harmonic-index axis** sharing the harmonic editor's X, which would have let the
    two stack as input-above / output-below on one aligned axis and is what the vision's original
    wording described. It loses because an index axis cannot be compared with anything else in the
    plugin. *Also rejected:* index with every voice overlaid, which is honest only when all voices
    are at one pitch.

    **The axis stays fixed even when the sample rate cannot reach the top of it.** At 44.1 kHz
    everything above 22.05 kHz is unreachable and that sliver simply reads empty. An axis that
    changed width with the host's rate would defeat the comparability the whole view exists for --
    so this is stated rather than hidden, because otherwise it looks like a bug.

    **There is no computed spectrum and there will not be one.** An Hz axis needs a fundamental; the
    harmonic arrays only say "harmonic h sits at ratio x f0", so with no note sounding there is no
    horizontal position to draw a partial at. Every candidate fix invented a reference-pitch concept
    existing for one view alone. **That absence is a held constraint**, stated here so a later
    session has to delete a sentence saying not to before reintroducing one.

    **Smoothing is asymmetric -- fast attack, slow decay -- and is what gives the view its
    character.** A raw frame redrawn at 30 Hz jitters several dB even on a steady tone. Both
    constants live on this view's config so they can be promoted to menu options later without a
    refactor. See SpectrumAnalyser for the arithmetic and the rejected alternatives.

    **Silence needs no special case.** The spectrum decays smoothly to the floor when the note
    stops; nothing freezes and nothing prints "no signal". Freezing the last measured frame was
    rejected for the reason it is always rejected -- it shows history when you asked what is
    happening now.

    **Channels are averaged to mono**, which its mono producer makes a distinction without a
    difference today. It matters as a contract: the first stereo tap will show a null where
    out-of-phase content cancels, and that null is not audible as one.

    **It answers false to both capability queries.** It has no scale modes -- its vertical axis is dB
    against a fixed floor -- and no time base, since its window is the transform's own length. The
    host therefore offers it neither folder, without knowing anything about this class.

    Threading and refresh: message thread only, on its own timer that follows visibility. A failed
    tap read keeps the previous frame and repaints nothing, exactly as the measured waveform does.

    `tap` is held by reference and must outlive this component.
*/
class SpectrumMeasuredViewComponent  : public WaveformViewComponent,
                                       private juce::Timer
{
public:
    /**
        Resolves `key`'s config and sizes the working buffer to one transform's worth of samples.

        Does not start the timer -- that follows visibility -- and does not prepare the analyser,
        which needs a sample rate the tap does not have until the host has prepared it. The first
        capture prepares it, and any later rate change re-prepares it.

        Throws if `key` was never registered.

        @param key          Key for this view's own style and behaviour config.
        @param tapReference The tap this view reads. Must outlive this component.
    */
    SpectrumMeasuredViewComponent(ConfigKeys::SpectrumMeasuredViewType key,
                                  const AudioTap& tapReference);

    /** Stops the timer. Required: juce::Timer must not outlive the object it calls back into. */
    ~SpectrumMeasuredViewComponent() override;

    /** "Spectrum" -- the third of the display's views. */
    [[nodiscard]] juce::String getDisplayName() const override { return "Spectrum"; }

    /**
        Polls the tap once and redraws, outside the timer.

        For the headless screenshot harness, which never runs one. Does the same work a tick does,
        including keeping the previous frame on a failed read.
    */
    void refreshNow() override;

    void paint(juce::Graphics&) override;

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

    /** Reads one transform's worth of samples from the tap and folds them into the analyser. */
    void captureFrame();

    void timerCallback() override;

    /**
        Where a frequency sits horizontally, in `plot`'s coordinates.

        **The one mapping, used by the trace and the gridlines alike.** Two copies would drift and
        the loser would lose silently -- a grid that disagreed with the curve it labels is worse
        than no grid, because it reads as authoritative.

        @param frequency The frequency in Hz.
        @param plot      The area being drawn into.
    */
    [[nodiscard]] float frequencyToX(double frequency, juce::Rectangle<float> plot) const;

    /**
        Where a decibel value sits vertically, in `plot`'s coordinates. 0 dB is the top edge and the
        config's floor is the bottom.

        @param decibels The value in dB.
        @param plot     The area being drawn into.
    */
    [[nodiscard]] float decibelsToY(float decibels, juce::Rectangle<float> plot) const;

    /** Draws the frequency and decibel gridlines, and the decade frequency labels. */
    void paintGrid(juce::Graphics& g, juce::Rectangle<float> plot) const;

    const SpectrumMeasuredViewConfig& config;

    // The one connection to the rest of the plugin, and it is a read. This view has no write path
    // to anything by design.
    const AudioTap& tap;

    SpectrumAnalyser analyser;

    // One transform's worth, sized once at construction so a tick allocates nothing.
    std::vector<float> history;

    // What the analyser was last prepared against. Compared per tick rather than assumed, because a
    // host may change rate under a running editor and every bin frequency depends on it.
    double preparedSampleRate = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectrumMeasuredViewComponent)
};
