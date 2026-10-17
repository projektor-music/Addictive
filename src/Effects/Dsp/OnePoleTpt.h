/*
  ==============================================================================

    OnePoleTpt.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    One channel of a first-order zero-delay (trapezoidal) low/high pass.

    setup() and process() are audio-thread safe and allocate nothing; magnitudeDb() is pure.
*/
class OnePoleTpt
{
public:
    /** Zeroes the integrator state. */
    void reset() noexcept { state = 0.0; }

    /** Sets the cutoff, clamped to 10 Hz .. 0.49 x sampleRate. Keeps the state. */
    void setup(double cutoffHz, double sampleRate) noexcept;

    /** Both responses of one sample; they sum back to the input. */
    struct Outputs
    {
        float lowPass;
        float highPass;
    };

    /** One sample. */
    [[nodiscard]] Outputs process(float input) noexcept;

    /** The exact digital magnitude, in dB, of the low pass (or the high pass) at `hz`. */
    [[nodiscard]] static double magnitudeDb(bool highPass, double cutoffHz, double sampleRate, double hz) noexcept;

private:
    double G = 0.0, state = 0.0;
};
