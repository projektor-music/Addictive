/*
  ==============================================================================

    SvfCore.h
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <complex>

//==============================================================================
/**
    One channel of Simper's linear trapezoidal state-variable filter, every response from one structure.

    setup() and process() are audio-thread safe and allocate nothing; magnitudeDb() is pure.
*/
class SvfCore
{
public:
    /** Which response the mixing coefficients pick out of the structure. */
    enum class Response { LowPass, HighPass, BandPass, Notch, AllPass, Bell, LowShelf, HighShelf };

    /** Zeroes the two integrator states. */
    void reset() noexcept;

    /** Sets the response; `cutoffHz` is clamped to 10 Hz .. 0.49 x sampleRate, `q` to 0.025..40. Keeps the state. */
    void setup(Response response, double cutoffHz, double q, double gainDb, double sampleRate) noexcept;

    /** One sample. */
    [[nodiscard]] float process(float input) noexcept;

    /** g, k, m0, m1, m2 for one setting, shared by setup() and magnitudeDb() so the curve is the filter. */
    struct Coefficients
    {
        double g = 0.0, k = 1.0, m0 = 1.0, m1 = 0.0, m2 = 0.0;
    };

    /** The coefficients for one setting, after clamping. */
    [[nodiscard]] static Coefficients coefficientsFor(Response response, double cutoffHz, double q, double gainDb,
                                                      double sampleRate) noexcept;

    /** The response of prepared `c` at `s = j tan(pi f / fs)`. */
    [[nodiscard]] static std::complex<double> response(const Coefficients& c, std::complex<double> s) noexcept;

    /** The exact digital complex response of `response` at `hz`; magnitudeDb() is its magnitude in dB. */
    [[nodiscard]] static std::complex<double> response(Response response, double cutoffHz, double q, double gainDb,
                                                       double sampleRate, double hz) noexcept;

    /** The exact digital magnitude, in dB, of `response` at `hz`. */
    [[nodiscard]] static double magnitudeDb(Response response, double cutoffHz, double q, double gainDb,
                                            double sampleRate, double hz) noexcept;

private:
    double a1 = 0.0, a2 = 0.0, a3 = 0.0, m0 = 1.0, m1 = 0.0, m2 = 0.0;
    double ic1eq = 0.0, ic2eq = 0.0;
};
