/*
  ==============================================================================

    SpectrumAnalyser.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include "SpectrumAnalyser.h"

#include <algorithm>
#include <cmath>

//==============================================================================

namespace
{
    /**
        A one-pole coefficient that moves a value most of the way to its target in `timeConstant`.

        Zero or negative means instant, which is the honest reading of "no smoothing" rather than a
        special case bolted on: a time constant of nothing is reached immediately.
    */
    float coefficientFor(const double frameIntervalMilliseconds, const double timeConstantMilliseconds)
    {
        if (timeConstantMilliseconds <= 0.0 || frameIntervalMilliseconds <= 0.0)
            return 1.0f;

        return (float) (1.0 - std::exp(-frameIntervalMilliseconds / timeConstantMilliseconds));
    }
}

//==============================================================================

// Asserted rather than assumed, which is the lesson the inverse transform left behind: the
// reconstruction found that a real-only inverse silently drops the phase of the bin at half the
// transform size, and the general shape of that mistake is trusting a size relationship instead of
// stating it.
static_assert(SpectrumAnalyser::fftSize == (1 << SpectrumAnalyser::fftOrder),
              "The transform size and its order have drifted apart");
static_assert(SpectrumAnalyser::binCount == SpectrumAnalyser::fftSize / 2 + 1,
              "The bin count must span DC through Nyquist inclusive");

SpectrumAnalyser::SpectrumAnalyser()
{
    // Floor-valued from the start, so a view that paints before the first process() draws the same
    // picture silence produces rather than whatever the allocator handed back.
    smoothedDb.assign((size_t) binCount, floor);
}

void SpectrumAnalyser::prepare(const double newSampleRate, const double frameIntervalMilliseconds,
                               const double attackMilliseconds, const double decayMilliseconds,
                               const float floorDb)
{
    sampleRate = newSampleRate;
    floor = floorDb;

    attackCoefficient = coefficientFor(frameIntervalMilliseconds, attackMilliseconds);
    decayCoefficient = coefficientFor(frameIntervalMilliseconds, decayMilliseconds);

    transform = std::make_unique<juce::dsp::FFT>(fftOrder);

    // normalise = false, because the reference below is computed from the window's actual sum --
    // letting JUCE normalise as well would scale the window twice and put the whole spectrum off by
    // a constant nothing would think to look for.
    window = std::make_unique<juce::dsp::WindowingFunction<float>>(
        (size_t) fftSize, juce::dsp::WindowingFunction<float>::hann, false);

    // 2 * fftSize, as performFrequencyOnlyForwardTransform() requires: the second half is scratch
    // space some FFT engines need rather than data this class writes.
    scratch.assign((size_t) fftSize * 2, 0.0f);

    // The window's sum, measured by running it over a buffer of ones rather than by assuming Hann's
    // mean is 0.5. Halved because a real sine's energy splits between its positive and negative
    // frequency, so only half of it lands in the bin being read. This is what makes a full-scale
    // sine read 0 dB, and it stays true if the window is ever changed.
    {
        std::vector<float> ones((size_t) fftSize, 1.0f);
        window->multiplyWithWindowingTable(ones.data(), (size_t) fftSize);

        float sum = 0.0f;

        for (const float value : ones)
            sum += value;

        magnitudeReference = std::max(sum * 0.5f, 1.0e-9f);
    }

    // Reset rather than kept: a rate or smoothing change makes the held values describe a different
    // measurement, and decaying out of them would show a spectrum that was never measured.
    smoothedDb.assign((size_t) binCount, floor);
}

double SpectrumAnalyser::getBinFrequency(const int bin) const noexcept
{
    if (sampleRate <= 0.0 || bin < 0 || bin >= binCount)
        return 0.0;

    return bin * sampleRate / (double) fftSize;
}

void SpectrumAnalyser::process(const float* samples, const int numSamples) noexcept
{
    if (transform == nullptr || samples == nullptr || numSamples <= 0)
        return;

    // The LAST fftSize samples of an over-long block, because a spectrum of recent audio means the
    // most recent. A shorter block is zero-padded, which is a real measurement of a quieter signal
    // rather than an error worth refusing.
    const int used = std::min(numSamples, fftSize);
    const int offset = numSamples - used;

    std::fill(scratch.begin(), scratch.end(), 0.0f);
    std::copy(samples + offset, samples + offset + used, scratch.begin());

    window->multiplyWithWindowingTable(scratch.data(), (size_t) fftSize);

    // onlyCalculateNonNegativeFrequencies: the negative half of a real signal's spectrum is the
    // mirror of the positive half, so computing it would be arithmetic nobody reads.
    transform->performFrequencyOnlyForwardTransform(scratch.data(), true);

    for (int bin = 0; bin < binCount; ++bin)
    {
        const float magnitude = scratch[(size_t) bin] / magnitudeReference;

        // Clamped before the log rather than after, so an all-zero bin cannot reach it -- log10(0)
        // is negative infinity, and one infinity in the state would never decay back out of it.
        const float target = std::max(floor, juce::Decibels::gainToDecibels(magnitude, floor));

        float& held = smoothedDb[(size_t) bin];

        // The asymmetry, and the whole of decision 9: a bin that is rising uses the fast constant so
        // a transient stays legible, and a bin that is falling uses the slow one so a steady tone
        // stops flickering. One coefficient for both would have to choose between the two.
        const float coefficient = target > held ? attackCoefficient : decayCoefficient;

        held += coefficient * (target - held);
    }
}
