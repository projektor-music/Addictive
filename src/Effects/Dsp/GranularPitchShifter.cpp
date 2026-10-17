/*
  ==============================================================================

    GranularPitchShifter.cpp
    Created: 17 Oct 2026 9:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "GranularPitchShifter.h"

#include <cmath>

//==============================================================================

void GranularPitchShifter::prepare(const double sampleRate)
{
    buffer.assign((size_t) std::ceil(bufferSeconds * sampleRate) + 4, 0.0f);
    grainSamples = grainSeconds * sampleRate;
    reset();
}

void GranularPitchShifter::reset() noexcept
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writeIndex = 0;
    readOffset = 0.0;
}

void GranularPitchShifter::setSemitones(const float semitones) noexcept
{
    ratio = std::exp2((double) semitones / 12.0);
}

float GranularPitchShifter::readBehind(const double delay) const noexcept
{
    const auto size = (double) buffer.size();
    double position = (double) writeIndex - delay;

    while (position < 0.0)
        position += size;

    const auto index = (size_t) position;
    const auto fraction = (float) (position - (double) index);
    const float a = buffer[index % buffer.size()];
    const float b = buffer[(index + 1) % buffer.size()];

    return a + fraction * (b - a);
}

float GranularPitchShifter::process(const float input) noexcept
{
    if (buffer.empty() || grainSamples <= 0.0)
        return input;

    buffer[(size_t) writeIndex] = input;

    float output = 0.0f;

    // Each head's delay sweeps across one grain; its Hann weight is zero where the sweep wraps, so the jump is silent.
    for (int head = 0; head < 2; ++head)
    {
        double phase = readOffset + (head == 0 ? 0.0 : grainSamples * 0.5);

        if (phase >= grainSamples)
            phase -= grainSamples;

        const double weight = std::sin(juce::MathConstants<double>::pi * phase / grainSamples);
        output += (float) (weight * weight) * readBehind(1.0 + phase);
    }

    readOffset += 1.0 - ratio;

    while (readOffset < 0.0)
        readOffset += grainSamples;

    while (readOffset >= grainSamples)
        readOffset -= grainSamples;

    writeIndex = (writeIndex + 1) % (int) buffer.size();
    return output;
}
