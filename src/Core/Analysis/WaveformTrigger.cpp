/*
  ==============================================================================

    WaveformTrigger.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include "WaveformTrigger.h"

#include <algorithm>
#include <cmath>

//==============================================================================

namespace WaveformTrigger
{
    int findStart(const float* samples, const int numSamples, const int windowLength,
                  const float hysteresisFraction) noexcept
    {
        if (samples == nullptr || numSamples <= 0 || windowLength <= 0 || windowLength > numSamples)
            return -1;

        // The newest start that still leaves a whole window ahead of it, and therefore both the
        // upper bound of the search and the answer when nothing qualifies.
        const int newestStart = numSamples - windowLength;

        // Measured across the whole buffer rather than across the window that will be drawn, because
        // the window is not known until the search has finished -- taking the peak from it would
        // make the threshold depend on the result it is used to compute.
        float peak = 0.0f;

        for (int sample = 0; sample < numSamples; ++sample)
            peak = std::max(peak, std::abs(samples[sample]));

        const float band = peak * std::clamp(hysteresisFraction, 0.0f, 1.0f);

        // Scanned forwards while remembering the last qualifying crossing, which reaches the same
        // answer as searching backwards from `newestStart` and is far easier to state: "has fallen
        // below the band since the previous trigger" is a fact about the past, so the state machine
        // wants to run in the direction the audio did.
        bool armed = false;
        int newestCrossing = newestStart;

        for (int sample = 0; sample <= newestStart; ++sample)
        {
            const float value = samples[sample];

            if (value < -band)
            {
                armed = true;
            }
            else if (armed && value >= 0.0f)
            {
                newestCrossing = sample;

                // Disarmed on trigger, so the next crossing needs its own dip below the band. This
                // one line is the whole of the hysteresis: without it, every wiggle of a high
                // harmonic across zero counts, and the trace lands half a cycle away as often as not.
                armed = false;
            }
        }

        // Silence and DC never arm -- silence has no sample below zero at all, and a DC offset never
        // returns below the band -- so both land here with the newest drawable window, which is the
        // right picture of both.
        return newestCrossing;
    }
}
