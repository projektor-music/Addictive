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

namespace
{
    /** v / (1 + |v|^6)^(1/6): a soft clip with a short knee. */
    float softClipSix(const float v) noexcept
    {
        return v / std::pow(1.0f + std::pow(std::abs(v), 6.0f), 1.0f / 6.0f);
    }

    /** A triangle rising from 0 at t = 0 to 1 at t = 1 and back to 0 at t = 2, repeating; t >= 0. */
    float triangle(const float t) noexcept
    {
        return 1.0f - std::abs(1.0f - std::fmod(t, 2.0f));
    }
}

float DistortionShapers::tube(const float x, const float c) noexcept
{
    if (x >= 0.0f)
        return std::tanh(x);

    const float k = 1.5f + 1.5f * c;
    return softClipSix(k * x) / k;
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
    const float character = juce::jlimit(0.0f, 1.0f, c);
    const float magnitude = std::abs(x);
    float shaped = juce::jmin(magnitude, 1.0f);

    if (character > 0.5f)
    {
        // Past the ceiling the output folds back toward 1 - fold and returns, so a held peak ripples.
        if (magnitude > 1.0f)
            shaped = 1.0f - (character - 0.5f) * triangle(magnitude - 1.0f);
    }
    else if (const float w = 0.5f * (1.0f - 2.0f * character); w > 0.0f)
    {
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
        else
        {
            shaped = 1.0f;
        }
    }

    return x < 0.0f ? -shaped : shaped;
}

float DistortionShapers::asymmetric(const float x, const float c) noexcept
{
    if (x >= 0.0f)
        return juce::jmin(x, 1.0f);

    const float a = 0.5f - 0.3f * c;
    return a * std::tanh(x / a);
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

float DistortionShapers::levelShift(const DistortionMode mode, const float c) noexcept
{
    switch (mode)
    {
        case DistortionMode::Tube:       return 0.25f;
        case DistortionMode::Diode:      return 0.1f;
        case DistortionMode::Fuzz:       return 0.5f;
        case DistortionMode::Asymmetric: return 0.15f + 0.35f * c;
        default:                         return 0.0f;
    }
}
