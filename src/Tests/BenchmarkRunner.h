/*
  ==============================================================================

    BenchmarkRunner.h
    Created: 6 Oct 2026 8:40:17pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <map>
#include <vector>

//==============================================================================

/**
    Headless CPU benchmark: renders bench cases through a real processor and times processBlock().

    Report-only by design; nothing here passes or fails on speed. Its numbers mean something only in a
    Release build, which is why scripts/run_benchmark.py builds Release.
*/
class BenchmarkRunner
{
public:
    /** One case's timing. Read `error` first: when it is set, nothing else is meaningful. */
    struct Result
    {
        // The case's "name" field, and the key the baseline is matched on.
        juce::String name;

        // Position within the case file's "tests" array, which is what --index takes.
        int index = 0;

        // The voice limit the processor held after loading, so a preset that silently failed to load reads as 8, not 32.
        int voiceLimit = 0;

        // Median over repetitions of total processBlock() time divided by audio duration, times 100.
        double cpuPercent = 0.0;

        // Median over repetitions of each repetition's slowest block divided by that block's duration, times 100.
        double worstBlockPercent = 0.0;

        // Non-empty only when the case could not be run: a missing preset or settings file.
        juce::String error;
    };

    /**
        Times every case in the file, or only the one at `onlyIndex` when that is >= 0.

        Each case renders once untimed, then `repetitions` timed renders, each on a freshly
        constructed processor. `repetitions` below 1 is treated as 1.
    */
    std::vector<Result> run(const juce::File& caseFile, int onlyIndex, int repetitions);

    /** Writes `results` (skipping errored ones) as the baseline JSON, creating the parent folder. Returns whether the write succeeded. */
    static bool writeBaseline(const juce::File& destination, const std::vector<Result>& results, int repetitions);

    /** Reads a baseline keyed by case name, with only `cpuPercent` and `worstBlockPercent` filled. Empty for a missing or unparseable file. */
    static std::map<juce::String, Result> loadBaseline(const juce::File& file);

private:
    /** One note-on or note-off at an absolute sample position within the render. */
    struct ScheduledEvent
    {
        int sample = 0;
        int note = 60;
        bool isNoteOn = true;
    };

    /** One case as parsed from the JSON; every field except the files has a default. */
    struct BenchCase
    {
        juce::String name;
        juce::File preset;
        juce::File settings;

        // MIDI notes, started in array order.
        std::vector<int> notes;

        // Milliseconds between consecutive note-ons; 0 starts every note at sample zero.
        double noteIntervalMs = 0.0;

        // Milliseconds each note is held; 0 holds it to the end of the render.
        double noteLengthMs = 0.0;

        // Seconds of audio per repetition.
        double duration = 4.0;

        double sampleRate = 44100.0;
    };

    /** One timed repetition's two figures, before the median is taken. */
    struct Timing
    {
        double cpuPercent = 0.0;
        double worstBlockPercent = 0.0;
        int voiceLimit = 0;
    };

    static constexpr int renderBlockSize = 512;

    /** Parses the file's "tests" array. Empty for a missing or unparseable file. */
    static std::vector<BenchCase> loadCases(const juce::File& file);

    /** Expands a case's notes into events sorted by sample, note-offs before note-ons at the same sample, dropping any past the render's end. */
    static std::vector<ScheduledEvent> schedule(const BenchCase& benchCase);

    /** Constructs a processor, loads the case through RenderFixture::prepare(), and times one full render. */
    static Timing timeRender(const BenchCase& benchCase);

    /** Middle value of `values`, or the mean of the two middle values for an even count; 0 when empty. */
    static double median(std::vector<double> values);
};
