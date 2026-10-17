/*
  ==============================================================================

    DistortionShapers.cpp
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DistortionShapers.h"

#include <cmath>

//==============================================================================

float DistortionShapers::tube(const float x, const float c) noexcept
{
    if (x >= 0.0f)
        return std::tanh(x);

    const float k = 1.0f + 2.0f * c;
    return std::tanh(k * x) / k;
}

float DistortionShapers::tapeStatic(const float x, const float c) noexcept
{
    return 2.0f / juce::MathConstants<float>::pi * std::atan(x * (1.0f + c));
}

float DistortionShapers::diode(const float x, const float c) noexcept
{
    if (x >= 0.0f)
        return 1.0f - std::exp(-x * (1.0f + 3.0f * c));

    return -0.3f * (1.0f - std::exp(x));
}

float DistortionShapers::opAmp(const float x, const float c) noexcept
{
    const float v = x * (1.0f + 4.0f * c);
    const float v2 = v * v;
    return v / std::pow(1.0f + v2 * v2, 0.25f);
}

float DistortionShapers::fuzzStatic(const float x) noexcept
{
    const float shaped = 1.0f - std::exp(-4.0f * std::abs(x));
    return x < 0.0f ? -shaped : shaped;
}

float DistortionShapers::softClip(const float x, const float c) noexcept
{
    const float p = 1.0f + 7.0f * c;
    return x / std::pow(1.0f + std::pow(std::abs(x), p), 1.0f / p);
}

float DistortionShapers::hardClip(const float x, const float c) noexcept
{
    const float w = 0.5f * (1.0f - juce::jlimit(0.0f, 1.0f, c));
    const float magnitude = std::abs(x);
    float shaped = 1.0f;

    if (magnitude <= 1.0f - w)
    {
        shaped = magnitude;
    }
    else if (magnitude < 1.0f + w)
    {
        // A parabola meeting the line with slope 1 at 1 - w and the ceiling with slope 0 at 1 + w.
        const float into = magnitude - (1.0f - w);
        shaped = magnitude - into * into / (4.0f * w);
    }

    return x < 0.0f ? -shaped : shaped;
}

float DistortionShapers::asymmetric(const float x, const float c) noexcept
{
    const float b = 1.5f * c;
    return std::tanh(x + b) - std::tanh(b);
}

float DistortionShapers::rectify(const float x, const float c) noexcept
{
    return std::tanh(c * std::abs(x) + (1.0f - c) * juce::jmax(x, 0.0f));
}

float DistortionShapers::wavefold(const float x, const float c) noexcept
{
    const float v = x + (c - 0.5f);
    const float t = (v + 1.0f) / 4.0f;
    return 4.0f * std::abs(t - std::floor(t + 0.5f)) - 1.0f;
}

float DistortionShapers::sineFold(const float x, const float c) noexcept
{
    return std::sin(juce::MathConstants<float>::halfPi * (x + (c - 0.5f)));
}

float DistortionShapers::staticCurve(const DistortionMode mode, const float x, const float c) noexcept
{
    switch (mode)
    {
        case DistortionMode::Tube:       return tube(x, c);
        case DistortionMode::Tape:       return tapeStatic(x, c);
        case DistortionMode::Diode:      return diode(x, c);
        case DistortionMode::Overdrive:  return std::tanh(x);
        case DistortionMode::Distortion: return opAmp(x, c);
        case DistortionMode::Fuzz:       return fuzzStatic(x);
        case DistortionMode::SoftClip:   return softClip(x, c);
        case DistortionMode::HardClip:   return hardClip(x, c);
        case DistortionMode::Asymmetric: return asymmetric(x, c);
        case DistortionMode::Rectify:    return rectify(x, c);
        case DistortionMode::Wavefold:   return wavefold(x, c);
        case DistortionMode::SineFold:   return sineFold(x, c);
    }

    return x;
}
