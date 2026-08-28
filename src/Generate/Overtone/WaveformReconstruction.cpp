/*
  ==============================================================================

    WaveformReconstruction.cpp
    Created: 28 Aug 2026 11:33:21pm
    Author:  Projektor

  ==============================================================================
*/

#include "WaveformReconstruction.h"

//==============================================================================

namespace WaveformReconstruction
{
    // Harmonic e occupies bin e + 1, so the topmost harmonic must land strictly below the bin at
    // half the transform size -- the one a real-only inverse conjugates with itself, which can
    // therefore hold no phase. Asserted rather than left implied because if either number moves
    // the failure is a silently wrong picture, not a crash.
    static_assert(Constants::harmonicAmount < cycleSamples / 2,
                  "every harmonic needs a bin below the self-conjugate one, or it loses its phase");

    void reconstruct(const HarmonicArray& volumes, const HarmonicArray& phases,
                     int activeCount, Cycle& out)
    {
        const int count = juce::jlimit(0, Constants::harmonicAmount, activeCount);

        // JUCE wants 2 * size floats even though only the first half of the spectrum is read: some
        // of its engines use the tail as scratch. Zeroing the whole thing is also what silences
        // every bin no harmonic is written into, DC included.
        std::array<float, 2 * cycleSamples> spectrum{};

        for (int element = 0; element < count; ++element)
        {
            // The bin's value is not the harmonic's amplitude, and both factors below are the
            // inverse transform's conventions rather than anything about the waveform.
            //
            // The transform normalizes by 1/N and rebuilds the negative half of the spectrum by
            // conjugating the positive half, so one written bin comes back out as
            // (2/N) * Re(X * e^(i*2*pi*h*n/N)) -- a COSINE of magnitude 2|X|/N. Two corrections
            // follow: |X| is the amplitude times N/2, and the angle is turned back a quarter
            // cycle, because a partial here is defined as a sine.
            const float magnitude = 0.5f * volumes[(size_t) element] * (float) cycleSamples;
            const float angle     = juce::MathConstants<float>::twoPi * phases[(size_t) element];

            const size_t bin = (size_t) (element + 1);
            spectrum[2 * bin]     =  magnitude * std::sin(angle);
            spectrum[2 * bin + 1] = -magnitude * std::cos(angle);
        }

        // Constructed per call rather than kept alive, which costs one twiddle-table allocation per
        // reconstruction. That is deliberate for now: it keeps this function stateless and safe to
        // call from anywhere, and reconstructions happen on parameter edits rather than per frame.
        // A caller that finds the allocation matters should own the transform and hand it in.
        const juce::dsp::FFT transform(fftOrder);
        transform.performRealOnlyInverseTransform(spectrum.data());

        std::copy(spectrum.begin(), spectrum.begin() + cycleSamples, out.begin());
    }

    float peakOf(const Cycle& cycle)
    {
        float peak = 0.0f;

        for (const float sample : cycle)
            peak = juce::jmax(peak, std::abs(sample));

        return peak;
    }
}
