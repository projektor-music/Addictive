/*
  ==============================================================================

    OnePoleTpt.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <complex>

//==============================================================================
/**
    One channel of a first-order zero-delay (trapezoidal) low/high pass.

    setup() and process() are audio-thread safe and allocate nothing; response() and magnitudeDb() are pure.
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

    /** The prewarped integrator gain for one cutoff, clamped as setup() clamps it. */
    [[nodiscard]] static double gainFor(double cutoffHz, double sampleRate) noexcept;

    /** The low pass's (or the high pass's) response for prewarped gain `g` at `s = j tan(pi f / fs)`. */
    [[nodiscard]] static std::complex<double> response(bool highPass, double g, std::complex<double> s) noexcept;

    /** The exact digital complex response of the low pass (or the high pass) at `hz`; magnitudeDb() is its magnitude in dB. */
    [[nodiscard]] static std::complex<double> response(bool highPass, double cutoffHz, double sampleRate, double hz) noexcept;

    /** The exact digital magnitude, in dB, of the low pass (or the high pass) at `hz`. */
    [[nodiscard]] static double magnitudeDb(bool highPass, double cutoffHz, double sampleRate, double hz) noexcept;

private:
    double G = 0.0, state = 0.0;
};
