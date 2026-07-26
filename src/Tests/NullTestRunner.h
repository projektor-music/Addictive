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

/**
    Headless audio-rendering regression harness.

    Each case is rendered through a real, freshly-constructed processor and diffed against a
    baseline WAV. Freshly-constructed matters: a case must not be able to inherit state from the one
    before it, which is the whole basis for trusting the comparison. Nothing here touches the editor
    or any GUI.

    Not real-time and not meant to be: rendering is a plain loop over blocks with no audio device,
    so it allocates freely and runs as fast as the CPU allows.

    Deliberately not built: an --all matrix mode over every preset crossed with every settings file.
    Its note, duration and sample-rate defaults and its baseline-naming scheme were never pinned
    down, and guessing them would bake arbitrary values into every baseline it generated. Explicit
    hand-authored case files come first; the matrix mode only becomes worth building once enough of
    those exist to show what the defaults should be.
*/
class NullTestRunner
{
public:
    /** New means no baseline existed, so nothing was compared -- it is neither a pass nor a failure. */
    enum class Outcome { Pass, Fail, New };

    /** One window's worst sample-level disagreement, used to point at *where* a render diverged. */
    struct WindowDiff
    {
        int windowIndex = 0;
        double peakDifference = 0.0;
    };

    /**
        One case's outcome. Several fields are conditionally populated, so read `outcome` first.
    */
    struct Result
    {
        // The case's own "name" field. Display only -- nothing looks a case up by it.
        juce::String name;

        // Position within the case file's "tests" array, which is what --index and --approve take.
        int index = 0;

        Outcome outcome = Outcome::New;

        // Root-mean-square difference against the baseline. Meaningful only for Pass and Fail;
        // stays 0 for New, which is indistinguishable from a perfect match without `outcome`.
        double rms = 0.0;

        // The ten worst-diffing windows, worst first. Populated only when details were requested
        // AND a baseline existed.
        std::vector<WindowDiff> worstWindows;

        // Where this run's audio was written. Populated only when details were requested.
        juce::File newRenderFile;

        // Non-empty only when the case could not be run at all -- a missing preset or settings
        // file. An empty string is not a claim that the render was correct, only that it happened.
        juce::String error;
    };

    /**
        Runs every case in the file, or just the one at `onlyIndex` when that is >= 0.

        `writeDetails` additionally writes each new render to disk and computes the worst-diffing
        windows for any case that has a baseline. It changes what is reported, never what is
        rendered, so a detailed run and a plain one must produce identical outcomes.

        A missing preset or settings file is reported as a failed Result rather than thrown.
    */
    std::vector<Result> run(const juce::File& testCaseFile, int onlyIndex = -1, bool writeDetails = false);

    /**
        Re-renders one case and overwrites its baseline WAV, creating the folder on a first capture.

        Destructive and unconditional: it does not check whether the case currently passes, so
        approving a genuine regression is a real possibility. That is the caller's decision to make.
    */
    bool approve(const juce::File& testCaseFile, int index);

    /**
        Fixture-authoring helper: writes a fresh processor's default state out as a plain-text XML
        preset.

        Not part of the pass/fail surface. It exists to bootstrap a starting point a developer then
        hand-edits, the same way every other fixture is authored. Overwrites `destination`.
    */
    static bool writeDefaultPreset(const juce::File& destination);

private:
    /**
        One case as parsed out of the JSON file. Every field except the file paths has a default, so
        a case file only has to state what it wants to differ from them.
    */
    struct TestCase
    {
        juce::String name;
        juce::File preset;
        juce::File settings;

        // MIDI note number to sound. 60 is middle C.
        int note = 60;

        // Seconds of audio to render.
        double duration = 1.0;

        // Hz. Independent of any audio device, since nothing is opened.
        double sampleRate = 44100.0;

        // Samples per diff window. 0 means "auto", which resolves to the render block size --
        // aligning windows with block boundaries, so a block-boundary artifact lands inside one
        // window rather than straddling two.
        int diffWindowSize = 0;

        juce::File baseline;
    };

    static constexpr int renderBlockSize = 512;

    /** Parses the file's "tests" array. Returns an empty vector for a missing or unparseable file. */
    static std::vector<TestCase> loadTestCases(const juce::File& file);

    /**
        Renders one case: constructs a processor, loads the case's preset and settings into it,
        sounds the note, and returns the audio.

        Constructs a whole processor per call, so it is expensive and must stay off any hot path.
        Loads user settings through the global settings manager, which means a render also mutates
        process-wide state.
    */
    static juce::AudioBuffer<float> render(const TestCase& testCase);

    /**
        Reads a WAV. Returns an empty buffer and sets `outSampleRate` to 0 if the file cannot be
        read -- the only signal that anything went wrong, since nothing is thrown.
    */
    static juce::AudioBuffer<float> loadWav(const juce::File& file, double& outSampleRate);

    /** Writes a WAV, creating the parent directory. Returns whether the write succeeded. */
    static bool writeWav(const juce::AudioBuffer<float>& buffer, double sampleRate, const juce::File& file);

    /**
        Root-mean-square difference between two buffers, over their overlapping region only.

        Buffers of different lengths or channel counts are compared over the shorter of each, so a
        truncated render scores against the part it does share rather than being rejected outright.
        Returns 0 when there is no overlap at all -- indistinguishable from a perfect match.
    */
    static double rmsDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b);

    /**
        The ten worst-diffing windows, worst first, by peak sample difference within each window.

        Peak rather than RMS on purpose: this answers "where did it diverge", and a single bad sample
        is exactly what an RMS over the whole render hides. Same overlap-only comparison as
        rmsDifference(). Returns fewer than ten windows if the render is shorter than that, and none
        when `windowSize` is not positive.
    */
    static std::vector<WindowDiff> worstWindows(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b, int windowSize);

    /**
        Renders one case and scores it, producing its Result.

        Order matters here: the new render is written before the baseline check, so a case with no
        baseline still leaves audio on disk to look at. A missing input file short-circuits to a
        failed Result without rendering.
    */
    Result diffCase(const TestCase& testCase, int index, bool writeDetails) const;
};
