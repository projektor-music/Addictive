/*
  ==============================================================================

    GranularPitchShifter.h
    Created: 17 Oct 2026 9:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <vector>

//==============================================================================
/**
    A two-grain granular pitch shifter, one channel.

    Two read heads sit half a grain apart behind the write head, each weighted by a Hann window of its own phase, so the
    weights always sum to 1. Audio-thread safe and allocation-free after prepare().
*/
class GranularPitchShifter
{
public:
    static constexpr double grainSeconds = 0.08;
    static constexpr double bufferSeconds = 0.2;

    /** Allocates the buffer. Message thread. */
    void prepare(double sampleRate);

    /** Zeroes the buffer and restarts the grains. */
    void reset() noexcept;

    /** Sets the shift; the ratio is 2^(semitones / 12). */
    void setSemitones(float semitones) noexcept;

    /** One sample. */
    [[nodiscard]] float process(float input) noexcept;

private:
    /** The buffer's sample `delay` behind the write head, linearly interpolated. */
    [[nodiscard]] float readBehind(double delay) const noexcept;

    std::vector<float> buffer;
    int writeIndex = 0;
    /** Grain phase 0..grainSamples, advancing by (1 - ratio) per sample. */
    double readOffset = 0.0;
    double ratio = 1.0, grainSamples = 0.0;
};
