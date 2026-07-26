/*
  ==============================================================================

    NullTestRunner.h
    Created: 5 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================

// Headless audio rendering regression harness. Loads a JSON test-case file, renders each case
// through a real, freshly-constructed AddictiveAudioProcessor (never touches PluginEditor/GUI),
// and diffs the render against a baseline WAV under tests/audio/baselines/.
//
// --all matrix mode (every preset x every settings file) is deliberately not built yet: its
// note/duration/sampleRate defaults and baseline-naming scheme were never pinned down, and
// guessing them would bake arbitrary values into every baseline it generated. Explicit,
// hand-authored test-case files are the real first deliverable -- a batch runner covering at
// least two OvertoneGenerator cases -- and the matrix mode only becomes worth building once
// enough of those exist to show what the defaults should be.
class NullTestRunner
{
public:
    enum class Outcome { Pass, Fail, New };

    struct WindowDiff
    {
        int windowIndex = 0;
        double peakDifference = 0.0;
    };

    struct Result
    {
        juce::String name;     // the test case's "name" field, for display only
        int index = 0;         // position within the tests array
        Outcome outcome = Outcome::New;
        double rms = 0.0;              // meaningful only for Pass/Fail
        std::vector<WindowDiff> worstWindows;   // populated only when details were requested
        juce::File newRenderFile;      // populated only when details were requested

        juce::String error;    // non-empty if the case failed to load/render (bad preset/settings path)
    };

    // Runs every test case in testCaseFile's "tests" array (or just the one at onlyIndex, if >= 0).
    // writeDetails additionally writes the new render to tests/audio/ and computes the 10
    // worst-scoring windows for any case that has a baseline to diff against.
    std::vector<Result> run(const juce::File& testCaseFile, int onlyIndex = -1, bool writeDetails = false);

    // Re-renders one case from testCaseFile and overwrites its baseline WAV (creating the
    // folder/file on a first-ever capture).
    bool approve(const juce::File& testCaseFile, int index);

    // Fixture-authoring helper, not part of the pass/fail CLI surface: constructs a fresh
    // AddictiveAudioProcessor (all parameters at their defaults) and saves its state as a
    // plain-text XML preset. Bootstraps a starting-point preset a developer can then hand-edit,
    // the same way any other test fixture under tests/presets/ is authored.
    static bool writeDefaultPreset(const juce::File& destination);

private:
    struct TestCase
    {
        juce::String name;
        juce::File preset;
        juce::File settings;
        int note = 60;
        double duration = 1.0;
        double sampleRate = 44100.0;
        int diffWindowSize = 0;   // 0 == "auto" -> the render block size
        juce::File baseline;
    };

    static constexpr int renderBlockSize = 512;

    static std::vector<TestCase> loadTestCases(const juce::File& file);
    static juce::AudioBuffer<float> render(const TestCase& testCase);

    static juce::AudioBuffer<float> loadWav(const juce::File& file, double& outSampleRate);
    static bool writeWav(const juce::AudioBuffer<float>& buffer, double sampleRate, const juce::File& file);

    static double rmsDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b);
    static std::vector<WindowDiff> worstWindows(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int windowSize);

    Result diffCase(const TestCase& testCase, int index, bool writeDetails) const;
};
