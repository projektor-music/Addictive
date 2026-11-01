/*
  ==============================================================================

    OnePoleTpt.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "OnePoleTpt.h"

#include <complex>

//==============================================================================

double OnePoleTpt::gainFor(const double cutoffHz, const double sampleRate) noexcept
{
    const double fc = juce::jlimit(10.0, 0.49 * sampleRate, cutoffHz);
    return std::tan(juce::MathConstants<double>::pi * fc / sampleRate);
}

void OnePoleTpt::setup(const double cutoffHz, const double sampleRate) noexcept
{
    const double g = gainFor(cutoffHz, sampleRate);
    G = g / (1.0 + g);
}

OnePoleTpt::Outputs OnePoleTpt::process(const float input) noexcept
{
    const double x = input;
    const double v = (x - state) * G;
    const double lowPass = v + state;

    state = lowPass + v;

    return { (float) lowPass, (float) (x - lowPass) };
}

std::complex<double> OnePoleTpt::response(const bool highPass, const double g, const std::complex<double> s) noexcept
{
    return (highPass ? s : std::complex<double>(g, 0.0)) / (s + g);
}

std::complex<double> OnePoleTpt::response(const bool highPass, const double cutoffHz, const double sampleRate, const double hz) noexcept
{
    const std::complex<double> s(0.0, std::tan(juce::MathConstants<double>::pi * juce::jlimit(0.0, 0.4999 * sampleRate, hz) / sampleRate));

    return response(highPass, gainFor(cutoffHz, sampleRate), s);
}

double OnePoleTpt::magnitudeDb(const bool highPass, const double cutoffHz, const double sampleRate, const double hz) noexcept
{
    return 20.0 * std::log10(juce::jmax(1.0e-12, std::abs(response(highPass, cutoffHz, sampleRate, hz))));
}
