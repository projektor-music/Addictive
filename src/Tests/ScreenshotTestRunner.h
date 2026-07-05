/*
  ==============================================================================

    ScreenshotTestRunner.h
    Created: 5 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "PluginProcessor.h"

//==============================================================================

// Headless UI screenshot regression harness (docs/plans/2026-07-04_testing-system.md §6).
// Renders every ConfigKeys::XxxType component key off-screen via createComponentSnapshot(),
// diffs the render against a stored baseline PNG under tests/screenshots/, and reports a
// pass/fail/new verdict per key.
//
// Idle state only for now: hover/select rendering was deliberately deferred until the console/
// command system (§12) exists to drive component state directly through real config changes --
// components intentionally have no test-only setters for hovering/pressed, since config and
// component implementation stay separated (see Known Issues in the plan).
class ScreenshotTestRunner
{
public:
    enum class Outcome { Pass, Fail, New };

    struct Result
    {
        juce::String componentType;    // e.g. "HeaderComponent"
        juce::String keyName;          // e.g. "ModulationHeader"
        Outcome outcome = Outcome::New;
        double percentDifferent = 0.0; // meaningful only for Pass/Fail

        // Populated only when details were requested -- paths of the extra images written
        // for human/agent review.
        juce::File newRenderFile;
        juce::File diffOverlayFile;
    };

    ScreenshotTestRunner();
    ~ScreenshotTestRunner();

    // Runs every registered key whose keyName matches onlyKeyName (all of them if empty).
    // writeDetails additionally writes the new-render PNG (and, when a baseline existed, a
    // diff-overlay PNG) to tests/screenshots/ for each entry run.
    std::vector<Result> runAll(const juce::String& onlyKeyName = {}, bool writeDetails = false);

    // Re-renders keyName and overwrites its baseline PNG (creating the folder/file on a
    // first-ever capture). Returns false if no registered key matches.
    bool approve(const juce::String& keyName);

private:
    struct Entry
    {
        juce::String componentType;
        juce::String keyName;
        int width = 0;
        int height = 0;
        std::function<std::unique_ptr<juce::Component>()> build;
    };

    // Backs the TextLabelDraggableType/TuningType entries, which need a real
    // juce::RangedAudioParameter& -- never used for anything audio-related here, and its
    // editor (GUI) is never created.
    std::unique_ptr<AddictiveAudioProcessor> processor;

    std::vector<Entry> entries;

    void registerEntries();
    static juce::Image renderEntry(const Entry& entry);

    static juce::File screenshotDir(const Entry& entry);
    static juce::File baselineFile(const Entry& entry);
    static juce::File newRenderFile(const Entry& entry);
    static juce::File diffOverlayFile(const Entry& entry);

    // Returns -1.0 if the images differ in size (treated as a full mismatch, 100%).
    static double percentPixelsDiffering(const juce::Image& a, const juce::Image& b);
    static juce::Image buildDiffOverlay(const juce::Image& baseline, const juce::Image& rendered);

    Result diffEntry(const Entry& entry, bool writeDetails) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScreenshotTestRunner)
};
