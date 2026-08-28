/*
  ==============================================================================

    ScreenshotTestRunner.h
    Created: 5 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/ApvtsEditableParameter.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Headless UI screenshot regression harness.

    Each registered component key is rendered off-screen through a component snapshot, diffed
    against a stored baseline PNG, and given a per-key verdict. No window is opened and no plugin
    editor is created, which is what lets it run without a display.

    Idle state only, and that is a decision rather than a gap. Capturing hover or select states
    would mean giving components test-only setters for their press/hover flags, which is refused:
    config and component implementation stay separated, and a test-only mutation path would be the
    one hole in that. Those states wait until the planned command system can drive them the honest
    way -- through real config changes, exactly as a user would.

    A component's rendered size comes from its entry, not from its config's fixed size, because the
    runner sets the size explicitly. A component under test that must keep its own fixed size needs
    a resizable wrapper as its entry instead.
*/
class ScreenshotTestRunner
{
public:
    /** New means no baseline existed, so nothing was compared -- neither a pass nor a failure. */
    enum class Outcome { Pass, Fail, New };

    /** One key's outcome. Several fields are conditionally populated, so read `outcome` first. */
    struct Result
    {
        // The component family, which is also the baseline's containing folder.
        juce::String componentType;

        // The config key, which is also the baseline's filename stem and what --key matches on.
        juce::String keyName;

        Outcome outcome = Outcome::New;

        // Share of pixels differing beyond the per-channel tolerance. Meaningful only for Pass and
        // Fail; stays 0 for New, which is indistinguishable from a perfect match without `outcome`.
        // A size mismatch is reported as a full 100% rather than as an error.
        double percentDifferent = 0.0;

        // Where this run's render was written. Populated only when details were requested.
        juce::File newRenderFile;

        // Where the diff overlay was written. Populated only when details were requested AND the
        // entry actually failed -- a passing entry never gets one, since there would be nothing to
        // look at. Stays empty on a size mismatch, which has no overlay to draw.
        juce::File diffOverlayFile;

        // The baseline's size and this run's render size, as (width, height). Both are populated
        // whenever a baseline existed; baselineSize stays (0, 0) for New. A difference between them
        // is what forces percentDifferent to a flat 100%, so reporting them is the only way a
        // reader learns that the entry changed size rather than changed pixels.
        juce::Point<int> baselineSize;
        juce::Point<int> renderedSize;
    };

    /** What a run produced, or why it never started. Exactly one of the two is ever populated. */
    struct Report
    {
        std::vector<Result> results;

        // Empty when the run happened. Otherwise a complete, printable message: the suite failed
        // its uniqueness validation, or the requested key did not resolve to exactly one entry.
        juce::String error;
    };

    /** Which entries a --key/--approve argument selected, or why it selected none. */
    struct KeyResolution
    {
        // Indices into registration order. Empty whenever `error` is set.
        std::vector<int> indices;

        // Empty on success. An ambiguous bare name names its candidates here, because picking one
        // of them is the whole fix.
        juce::String error;
    };

    /** Constructs the shared processor the parameter-bound entries need. Creates no editor. */
    ScreenshotTestRunner();

    ~ScreenshotTestRunner();

    /**
        Runs every registered key, or only the entry `onlyKeyName` resolves to.

        `writeDetails` additionally writes each new render, plus a diff overlay where a baseline
        existed. It changes what is written and reported, never what is rendered, so a detailed run
        and a plain one must produce identical outcomes.

        Entries are independent by construction: the global scale is reset to the reference size
        before each one, so an entry that deliberately exercises a downscale cannot leak into the
        next. That makes results order-independent.

        Refuses to run at all when the suite fails uniqueness validation, or when `onlyKeyName` is
        ambiguous or matches nothing -- the reason arrives in `Report::error`, never as a silently
        empty result list.
    */
    Report runAll(const juce::String& onlyKeyName = {}, bool writeDetails = false);

    /**
        Re-renders the entry `keyName` resolves to and overwrites its baseline PNG, creating the
        folder on a first capture.

        Destructive and unconditional: it does not check whether the key currently passes, so
        approving a genuine regression is a real possibility.

        Returns an empty string on success, otherwise the reason -- an unresolved or ambiguous name,
        a suite that failed validation, or a baseline that could not be written. Resolution is the
        same as runAll()'s, so an ambiguous name approves nothing rather than approving whichever
        entry happens to come first.
    */
    juce::String approve(const juce::String& keyName);

    /**
        Every registered entry's qualified "ComponentType::keyName", in registration order.

        This is the form the runner prints and the form both --key and --approve accept, so a name
        copied out of a run's output resolves unambiguously.
    */
    [[nodiscard]] juce::StringArray registeredKeyNames() const;

    /**
        Empty when every entry's bare key name is unique across `qualifiedNames`; otherwise a message
        naming every colliding entry.

        A run must fail on a non-empty result. This is deliberately not a jassert: a jassert compiles
        out of Release and reads as a developer trap, where a duplicate is an error a run reports.

        The collision is not hypothetical and the naming instinct causes it -- a keyName usually
        mirrors the ConfigKeys enumerator it is built from, and two component types sharing one
        config key is normal under co-location. Baseline *files* survive it, since they sit in
        per-component-type folders, which is what makes it invisible until an --approve silently
        does nothing.
    */
    static juce::String duplicateKeyNameError(const juce::StringArray& qualifiedNames);

    /**
        Resolves one --key/--approve argument against `qualifiedNames`.

        A qualified "ComponentType::keyName" always resolves to at most one entry. A bare name
        resolves only while it is unique; once two entries share it, it is an error listing the
        candidates rather than a silent first match -- the defect this replaced.

        `query` must not be empty; "run everything" is the caller's own case, not a resolution.
    */
    static KeyResolution resolveKey(const juce::StringArray& qualifiedNames, const juce::String& query);

    /**
        Share of pixels differing between two images, as a percentage.

        A pixel counts as differing only when a channel is off by more than the per-channel
        tolerance, which absorbs the sub-value noise text antialiasing produces between runs.

        Returns -1.0 when the images differ in size. Callers treat that as a full mismatch rather
        than as an error -- a resized component is a real regression, not a broken comparison.

        Public, like buildDiffOverlay(), because both are pure functions of their two images: the
        unit suite drives them directly, and neither can observe or disturb a runner's state.
    */
    static double percentPixelsDiffering(const juce::Image& a, const juce::Image& b);

    /**
        Builds an image marking where the two differ, for a human or agent to look at.

        Uses the same per-channel tolerance as the comparison, so the overlay always agrees with the
        reported percentage.

        Returns a null image when the two differ in size, because there is no meaningful overlay to
        draw across two different rectangles. Check isValid() before using the result: a size
        mismatch is an ordinary path here, not an exceptional one, since percentPixelsDiffering()
        reports one as 100% differing -- which fails the entry, which is exactly when a caller
        reaches for an overlay.
    */
    static juce::Image buildDiffOverlay(const juce::Image& baseline, const juce::Image& rendered);

private:
    /**
        One thing to screenshot: what to call it, how big to render it, and how to build it.

        `build` is a factory rather than a stored component, so each run gets a fresh instance and
        one entry cannot inherit another's state. It may also set global state -- the scale step, for
        instance -- to put the component into the situation being captured.

        `afterSize` exists for the states a constructor cannot reach. Anything that depends on the
        component's bounds -- an opened menu positions itself against its trigger -- has to run after
        renderEntry() has sized it, and `build` runs before that. Optional; most entries need nothing.
    */
    struct Entry
    {
        juce::String componentType;
        juce::String keyName;
        int width = 0;
        int height = 0;
        std::function<std::unique_ptr<juce::Component>()> build;
        std::function<void(juce::Component&)> afterSize;
    };

    // Exists only to hand out real parameters to the entries that need one to construct. Nothing
    // audio-related happens to it, and its editor is never created.
    std::unique_ptr<AddictiveAudioProcessor> processor;

    // Stands in for the one the editor owns, since no editor exists here. It never ticks -- the
    // runner has no message loop -- which is exactly what a headless idle-state render wants: every
    // component is photographed in whatever state it was posed into, with nothing repolling behind
    // the camera. Declared after the processor: it is built from that registry.
    std::unique_ptr<DomainStateWatcher> domainStateWatcher;

    // Editables handed to the entries that build a ParameterPopupComponent. Held by the runner
    // rather than by the entry's lambda, because the popup keeps a reference to the one it was
    // built with and outlives the call that built it. Declared after the processor, whose
    // parameters they wrap.
    std::vector<std::unique_ptr<ApvtsEditableParameter>> popupEditables;

    std::vector<Entry> entries;

    /**
        Builds the entry list. Called once from the constructor; calling it again would duplicate
        every entry rather than replace them.
    */
    void registerEntries();

    /**
        Builds and snapshots one entry, returning the image in a fixed pixel format.

        Resets the global scale step to the reference size first, so whatever the previous entry's
        build lambda did to it cannot affect this one. The format conversion is what makes the
        comparison and the written PNG independent of whatever format the snapshot came back in.
    */
    static juce::Image renderEntry(const Entry& entry);

    /** The folder holding an entry's images, named after its component type. May not exist yet. */
    static juce::File screenshotDir(const Entry& entry);

    /** The approved baseline's path. Its absence is what makes an entry New rather than failing. */
    static juce::File baselineFile(const Entry& entry);

    /** Where this run's render is written under --details. Overwritten each run. */
    static juce::File newRenderFile(const Entry& entry);

    /** Where the diff overlay is written under --details, when a baseline exists. */
    static juce::File diffOverlayFile(const Entry& entry);

    /**
        Renders one entry and scores it, producing its Result.

        Order matters here: the new render is written before the baseline check, so an entry with no
        baseline still leaves an image on disk to look at and approve.
    */
    Result diffEntry(const Entry& entry, bool writeDetails) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScreenshotTestRunner)
};
