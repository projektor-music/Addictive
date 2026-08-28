/*
  ==============================================================================

    WaveformDisplayComponent.h
    Created: 28 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/General/PanelComponent.h"

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"

#include "Generate/Overtone/WaveformReconstruction.h"

#include "WaveformDisplayConfig.h"

//==============================================================================
/**
    The generator row's third block: one cycle of the waveform the harmonic arrays currently
    describe, drawn on a phase axis.

    **It is the plugin's first purely read-only block, and that is worth stating explicitly**, since
    every other component bound to state so far also edits it. There is no gesture here at all: no
    click, no drag, no write path to the registry. It reads the harmonic volume and phase arrays,
    reconstructs, and draws.

    **The axis is phase, not time.** One trace is one period of the waveform however fast it is
    played, so nothing here knows a sample rate, a fundamental frequency or a note. That is what
    makes it correct before a note has ever been played, and it is why this view -- alone of the
    three the display will eventually offer -- needs nothing from the audio thread.

    **What it draws is computed from the settings, not measured from the sound.** It is a preview of
    what the arrays describe, so it ignores anything applied downstream of them: the output module's
    level, mute and polarity, the amplitude envelope, and every modulator. A patch drawn at full
    height can be silent, and that is correct rather than a bug.

    **The harmonic ratio array is not honoured** -- the reconstruction places each partial at an
    integer bin. Nothing can write a non-integer ratio today, so the picture is currently exact.

    Vertical scale is normalised: the trace is divided by the current cycle's own peak, so shape is
    readable at any level and a silent patch draws a flat centre line rather than dividing by zero.
    Nothing yet shows that one patch is louder than another.

    Threading and refresh: message thread only. The arrays are domain state, which has no push
    notification, so this POLLS two version counters through DomainStateWatcher and reconstructs
    when either has moved. **Reconstruction happens on the watch tick, never in paint()** -- a
    resize must not pay for a transform, and paint() can be called for reasons that have nothing to
    do with the data.

    `domainState` and `watcher` are both held by reference and must outlive this component.
*/
class WaveformDisplayComponent  : public PanelComponent
{
public:
    /**
        Resolves `key`'s config, passes its panel key up to the base class, resolves both
        domain-state handles, seeds the first cycle and registers the two watches.

        Takes one key, not two: the PanelConfig the base class needs is reached through
        WaveformDisplayConfig::getPanelKey() rather than being a second constructor argument, the
        same way OutputSectionComponent does it.

        Both handles are resolved here and kept, which is what the registry's contract asks for:
        resolve() is message-thread only and is the one function on it that hashes and compares a
        string, so resolving per poll would put that on a path running at interaction rate.

        Throws if `key` was never registered. Asserts if either domain-state entry is missing, which
        is a build-time mistake rather than a runtime one.
    */
    WaveformDisplayComponent(ConfigKeys::WaveformDisplayType key,
                             DomainStateRegistry& domainStateReference,
                             DomainStateWatcher& watcherReference);

    /** Unregisters both watches. Required: the watcher outlives this component. */
    ~WaveformDisplayComponent() override;

    void paint(juce::Graphics&) override;

private:
    /**
        Reads both arrays out of the registry, reconstructs the cycle into `cycle`, and repaints.

        The whole cost of a refresh lives here rather than in paint(), which is what keeps a resize
        or an overlapping-window repaint from running a transform. Called from the watcher, and only
        when an entry's version has actually moved -- plus once at construction, since a watch never
        fires on registration.
    */
    void refreshCycleFromState();

    const WaveformDisplayConfig& config;

    /**
        The block's only two connections to the rest of the plugin, and both are reads.

        `domainState` is where the arrays come from and `watcher` is how this learns they moved.
        Neither is ever written through: this component has no write path by design.
    */
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;

    // Resolved once in the constructor and kept for this component's life. Handles cannot be
    // invalidated: the registry's entry set is fixed at its construction.
    DomainStateRegistry::Handle volumeHandle;
    DomainStateRegistry::Handle phaseHandle;

    // The reconstructed cycle and its own peak, both recomputed only on a watch tick. The peak is
    // stored beside the cycle rather than recomputed per paint for the same reason the cycle is:
    // it is a property of the data, and the data only changes when the watcher says so.
    WaveformReconstruction::Cycle cycle{};
    float cyclePeak = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WaveformDisplayComponent)
};
