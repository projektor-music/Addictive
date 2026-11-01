/*
  ==============================================================================

    SvfCore.cpp
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "SvfCore.h"

#include <complex>

//==============================================================================

void SvfCore::reset() noexcept
{
    ic1eq = 0.0;
    ic2eq = 0.0;
}

SvfCore::Coefficients SvfCore::coefficientsFor(const Response response, const double cutoffHz, const double q,
                                               const double gainDb, const double sampleRate) noexcept
{
    const double fc = juce::jlimit(10.0, 0.49 * sampleRate, cutoffHz);
    const double clampedQ = juce::jlimit(0.025, 40.0, q);
    const double g = std::tan(juce::MathConstants<double>::pi * fc / sampleRate);
    const double k = 1.0 / clampedQ;
    const double a = std::pow(10.0, gainDb / 40.0);

    switch (response)
    {
        case Response::LowPass:   return { g, k, 0.0, 0.0, 1.0 };
        case Response::HighPass:  return { g, k, 1.0, -k, -1.0 };
        case Response::BandPass:  return { g, k, 0.0, k, 0.0 };
        case Response::Notch:     return { g, k, 1.0, -k, 0.0 };
        case Response::AllPass:   return { g, k, 1.0, -2.0 * k, 0.0 };

        case Response::Bell:
        {
            const double bellK = 1.0 / (clampedQ * a);
            return { g, bellK, 1.0, bellK * (a * a - 1.0), 0.0 };
        }

        case Response::LowShelf:  return { g / std::sqrt(a), k, 1.0, k * (a - 1.0), a * a - 1.0 };
        case Response::HighShelf: return { g * std::sqrt(a), k, a * a, k * (1.0 - a) * a, 1.0 - a * a };
    }

    return {};
}

void SvfCore::setup(const Response response, const double cutoffHz, const double q, const double gainDb,
                    const double sampleRate) noexcept
{
    const auto c = coefficientsFor(response, cutoffHz, q, gainDb, sampleRate);

    a1 = 1.0 / (1.0 + c.g * (c.g + c.k));
    a2 = c.g * a1;
    a3 = c.g * a2;
    m0 = c.m0;
    m1 = c.m1;
    m2 = c.m2;
}

float SvfCore::process(const float input) noexcept
{
    const double x = input;
    const double v3 = x - ic2eq;
    const double v1 = a1 * ic1eq + a2 * v3;
    const double v2 = ic2eq + a2 * ic1eq + a3 * v3;

    ic1eq = 2.0 * v1 - ic1eq;
    ic2eq = 2.0 * v2 - ic2eq;

    return (float) (m0 * x + m1 * v1 + m2 * v2);
}

std::complex<double> SvfCore::response(const Coefficients& c, const std::complex<double> s) noexcept
{
    const auto d = s * s + c.k * c.g * s + c.g * c.g;
    return c.m0 + c.m1 * c.g * s / d + c.m2 * c.g * c.g / d;
}

std::complex<double> SvfCore::response(const Response response, const double cutoffHz, const double q, const double gainDb,
                                       const double sampleRate, const double hz) noexcept
{
    // The bilinear map this structure is exactly: s = j tan(pi f / fs) against the prewarped g.
    const std::complex<double> s(0.0, std::tan(juce::MathConstants<double>::pi * juce::jlimit(0.0, 0.4999 * sampleRate, hz) / sampleRate));

    return SvfCore::response(coefficientsFor(response, cutoffHz, q, gainDb, sampleRate), s);
}

double SvfCore::magnitudeDb(const Response response, const double cutoffHz, const double q, const double gainDb,
                            const double sampleRate, const double hz) noexcept
{
    return 20.0 * std::log10(juce::jmax(1.0e-12, std::abs(SvfCore::response(response, cutoffHz, q, gainDb, sampleRate, hz))));
}
