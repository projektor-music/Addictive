/*
  ==============================================================================

    ChorusCore.cpp
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ChorusCore.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr float ensembleFastRatio = 6.7f;
    constexpr float multiBaseSpread = 0.15f;
    constexpr float driftAmplitude = 0.3f;
    constexpr double driftTargetSeconds = 0.05, driftSmoothSeconds = 0.1;

    float maxExcursionMs(const ChorusMode mode) noexcept
    {
        switch (mode)
        {
            case ChorusMode::Ensemble:  return 3.0f;
            case ChorusMode::Dimension: return 1.0f;
            case ChorusMode::Multi:     return 5.0f;
            case ChorusMode::Classic:
            default:                    return 4.0f;
        }
    }

    float sine(const float phase) noexcept
    {
        return std::sin(juce::MathConstants<float>::twoPi * phase);
    }

    /** A triangle in -1..1 that rises through 0 at phase 0, like sine(). */
    float triangle(const float phase) noexcept
    {
        const float shifted = phase + 0.25f;
        return 1.0f - 4.0f * std::abs(shifted - std::floor(shifted) - 0.5f);
    }

    float wrap(const float phase) noexcept
    {
        return phase - std::floor(phase);
    }

    /** -1 .. 1 across `count` voices, 0 for a single one. */
    float spreadPosition(const int voice, const int count) noexcept
    {
        return count > 1 ? 2.0f * (float) voice / (float) (count - 1) - 1.0f : 0.0f;
    }
}

int ChorusCore::voiceCount(const Settings& settings) noexcept
{
    switch (settings.mode)
    {
        case ChorusMode::Ensemble: return 3;
        case ChorusMode::Multi:    return juce::jlimit(2, maxVoices, settings.voices);
        case ChorusMode::Classic:
        case ChorusMode::Dimension:
        default:                   return 2;
    }
}

float ChorusCore::voicePan(const Settings& settings, const int voice) noexcept
{
    return settings.spread * spreadPosition(voice, voiceCount(settings));
}

float ChorusCore::lfo(const Settings& settings, const int voice, const float masterPhase, const float masterFastPhase) noexcept
{
    const int count = voiceCount(settings);
    const float c = settings.character;

    switch (settings.mode)
    {
        case ChorusMode::Ensemble:
        {
            // Character spaces the three voices' phases from together to 120 degrees apart.
            const float offset = c * (float) voice / 3.0f;
            return 0.7f * sine(masterPhase + offset) + 0.3f * sine(masterFastPhase + offset);
        }

        case ChorusMode::Dimension:
        {
            const float p = masterPhase + 0.5f * (float) voice;
            return (1.0f - c) * sine(p) + c * triangle(p);
        }

        case ChorusMode::Multi:
            return sine(masterPhase + (float) voice / (float) count);

        case ChorusMode::Classic:
        default:
            return triangle(masterPhase + 0.5f * (float) voice);
    }
}

float ChorusCore::delayForLfo(const Settings& settings, const int voice, const float value) noexcept
{
    float baseMs = settings.delayMs;

    if (settings.mode == ChorusMode::Multi)
        baseMs *= 1.0f + multiBaseSpread * settings.character * spreadPosition(voice, voiceCount(settings));

    const float excursion = settings.depth * maxExcursionMs(settings.mode);
    return baseMs + excursion * (0.5f + 0.5f * juce::jlimit(-1.0f, 1.0f, value));
}

float ChorusCore::voiceDelayMs(const Settings& settings, const int voice, const float phaseToUse) noexcept
{
    return delayForLfo(settings, voice, lfo(settings, voice, phaseToUse, wrap(ensembleFastRatio * phaseToUse)));
}

float ChorusCore::nextRandom(juce::uint32& state) noexcept
{
    state = state * 1664525u + 1013904223u;
    return (float) (state >> 8) / (float) (1u << 24) * 2.0f - 1.0f;
}

void ChorusCore::prepare(const double newSampleRate, const int, const juce::uint32 seed)
{
    sampleRate = newSampleRate;

    line.setMaximumDelayInSamples((int) std::ceil(maxDelaySeconds * sampleRate) + 4);
    line.prepare({ sampleRate, 1, 1 });

    // Each voice's walk starts from its own fixed seed, so two renders of one patch are identical.
    for (int voice = 0; voice < maxVoices; ++voice)
        driftSeed[(size_t) voice] = seed * 2654435761u + (juce::uint32) voice * 40503u + 1u;

    reset();
}

void ChorusCore::reset() noexcept
{
    line.reset();
    phase = 0.0f;
    fastPhase = 0.0f;
    driftValue.fill(0.0f);
    driftTarget.fill(0.0f);
    driftState = driftSeed;

    for (auto* filters : { &wetLowCut, &wetHighCut })
        for (auto& filter : *filters)
            filter.reset();

    for (auto& filter : classicTone)
        filter.reset();

    lastFeedbackSample = 0.0f;
    samplesToNextDriftTarget = 0;
    primed = false;
}

void ChorusCore::process(float* left, float* right, const int numSamples, const Settings& settings) noexcept
{
    if (numSamples <= 0)
        return;

    // The first block after a reset has nothing to ramp from.
    if (! primed)
    {
        last = settings;
        primed = true;
    }

    const int count = voiceCount(settings);
    const float phaseStep = settings.rateHz / (float) sampleRate;
    const float driftCoefficient = 1.0f - std::exp(-1.0f / (float) (driftSmoothSeconds * sampleRate));
    const int driftInterval = juce::jmax(1, (int) (driftTargetSeconds * sampleRate));
    const float msToSamples = (float) sampleRate / 1000.0f;
    const float maxDelaySamples = (float) (maxDelaySeconds * sampleRate);
    const float voiceScale = settings.mode == ChorusMode::Multi ? 1.0f / std::sqrt((float) count) : 1.0f;
    const float saturation = 1.0f + settings.character;

    for (int channel = 0; channel < 2; ++channel)
    {
        wetLowCut[(size_t) channel].setup(SvfCore::Response::HighPass, settings.lowCutHz, butterworthQ, 0.0, sampleRate);
        wetHighCut[(size_t) channel].setup(SvfCore::Response::LowPass, settings.highCutHz, butterworthQ, 0.0, sampleRate);
        classicTone[(size_t) channel].setup(20000.0 * std::pow(0.2, (double) settings.character), sampleRate);
    }

    std::array<float, maxVoices> panLeft {}, panRight {};

    for (int voice = 0; voice < count; ++voice)
    {
        // Constant-power pan: -1 is all left, 1 all right.
        const float angle = (voicePan(settings, voice) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        panLeft[(size_t) voice] = std::cos(angle) * voiceScale;
        panRight[(size_t) voice] = std::sin(angle) * voiceScale;
    }

    Settings ramped = settings;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float t = (float) (sample + 1) / (float) numSamples;
        ramped.delayMs = last.delayMs + (settings.delayMs - last.delayMs) * t;
        ramped.depth = last.depth + (settings.depth - last.depth) * t;
        ramped.spread = last.spread + (settings.spread - last.spread) * t;
        const float feedback = last.feedback + (settings.feedback - last.feedback) * t;
        const float mix = last.mix + (settings.mix - last.mix) * t;

        if (--samplesToNextDriftTarget <= 0)
        {
            samplesToNextDriftTarget = driftInterval;

            for (int voice = 0; voice < count; ++voice)
                driftTarget[(size_t) voice] = nextRandom(driftState[(size_t) voice]) * settings.drift * driftAmplitude;
        }

        const float dryLeft = left[sample], dryRight = right[sample];
        line.pushSample(0, 0.5f * (dryLeft + dryRight) + feedback * lastFeedbackSample);

        std::array<float, maxVoices> taps {};
        float tapSum = 0.0f;

        for (int voice = 0; voice < count; ++voice)
        {
            const auto v = (size_t) voice;
            driftValue[v] += (driftTarget[v] - driftValue[v]) * driftCoefficient;

            const float value = lfo(ramped, voice, phase, fastPhase) + driftValue[v];
            const float delaySamples = juce::jlimit(1.0f, maxDelaySamples, delayForLfo(ramped, voice, value) * msToSamples);

            // Every voice taps the same line; only the last read moves it on.
            taps[v] = line.popSample(0, delaySamples, voice == count - 1);
            tapSum += taps[v];
        }

        lastFeedbackSample = tapSum / (float) count;

        float wetLeft = 0.0f, wetRight = 0.0f;

        if (settings.mode == ChorusMode::Dimension)
        {
            // The voices' difference goes to one side and against the other, so the mono sum never hears it.
            const float sum = 0.5f * (taps[0] + taps[1]);
            const float difference = 0.5f * (taps[0] - taps[1]) * ramped.spread;
            wetLeft = sum + difference;
            wetRight = sum - difference;
        }
        else
        {
            for (int voice = 0; voice < count; ++voice)
            {
                wetLeft += taps[(size_t) voice] * panLeft[(size_t) voice];
                wetRight += taps[(size_t) voice] * panRight[(size_t) voice];
            }
        }

        if (settings.mode == ChorusMode::Classic)
        {
            wetLeft = std::tanh(saturation * classicTone[0].process(wetLeft).lowPass) / saturation;
            wetRight = std::tanh(saturation * classicTone[1].process(wetRight).lowPass) / saturation;
        }

        wetLeft = wetHighCut[0].process(wetLowCut[0].process(wetLeft));
        wetRight = wetHighCut[1].process(wetLowCut[1].process(wetRight));

        left[sample] = dryLeft * (1.0f - mix) + wetLeft * mix;
        right[sample] = dryRight * (1.0f - mix) + wetRight * mix;

        phase = wrap(phase + phaseStep);
        fastPhase = wrap(fastPhase + ensembleFastRatio * phaseStep);
    }

    last = settings;
}
