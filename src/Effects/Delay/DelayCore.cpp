/*
  ==============================================================================

    DelayCore.cpp
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DelayCore.h"

#include "Core/Parameters/DelayTimeMapping.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr double glideSeconds = 0.05, duckAttackSeconds = 0.005;
    constexpr double wowSeconds = 0.002;
    constexpr float diffuserCoefficient = 0.6f;
    constexpr float duckFloorDb = -40.0f;

    /** Whether `mode` reads Time 2 and Feedback 2 for line B. */
    bool usesSecondLine(const DelayMode mode) noexcept
    {
        return mode == DelayMode::Dual || mode == DelayMode::MidSide;
    }

    float onePole(const double seconds, const double sampleRate) noexcept
    {
        return (float) std::exp(-1.0 / juce::jmax(1.0, seconds * sampleRate));
    }
}

void DelayCore::prepare(const double newSampleRate, int)
{
    sampleRate = newSampleRate;

    for (auto* line : { &lineA, &lineB })
    {
        line->setMaximumDelayInSamples((int) std::ceil(DelayTimeMapping::maxSeconds * sampleRate) + 8);
        line->prepare({ sampleRate, 1, 1 });
    }

    for (size_t index = 0; index < diffusers.size(); ++index)
    {
        diffuserSamples[index] = juce::jmax(2, (int) std::round(diffuserSeconds[index % 4] * sampleRate));
        diffusers[index].setMaximumDelayInSamples(diffuserSamples[index] + 2);
        diffusers[index].prepare({ sampleRate, 1, 1 });
    }

    reset();
}

void DelayCore::reset() noexcept
{
    lineA.reset();
    lineB.reset();

    for (auto& diffuser : diffusers)
        diffuser.reset();

    for (auto* filters : { &loopLowCut, &loopHighCut })
        for (auto& filter : *filters)
            filter.reset();

    modPhase = 0.0;
    duckEnvelope = 0.0f;
    primed = false;
}

float DelayCore::feedbackPath(float x, const int path, const Settings& settings, const float driveGain, const float diffuserGain) noexcept
{
    const auto p = (size_t) path;
    x = loopHighCut[p].process(loopLowCut[p].process(x));

    // tanh(g x) / g is unity for small signals, so the loop's gain never exceeds the feedback amount.
    x = std::tanh(driveGain * x) / driveGain;

    if (settings.mode != DelayMode::Diffuse)
        return x;

    for (size_t stage = 0; stage < 4; ++stage)
    {
        auto& diffuser = diffusers[p * 4 + stage];
        const auto index = p * 4 + stage;

        // Schroeder allpass: w = x + g w[n - D], y = w[n - D] - g w, reading before this sample is written.
        const float delayed = diffuser.popSample(0, (float) diffuserSamples[index]);
        const float w = x + diffuserGain * delayed;
        diffuser.pushSample(0, w);
        x = delayed - diffuserGain * w;
    }

    return x;
}

void DelayCore::process(float* left, float* right, const int numSamples, const Settings& settings) noexcept
{
    if (numSamples <= 0)
        return;

    const bool secondLine = usesSecondLine(settings.mode);
    const double targetA = settings.secondsA * sampleRate;
    const double targetB = (secondLine ? settings.secondsB : settings.secondsA) * sampleRate;

    // The first block after a reset has nothing to ramp or glide from.
    if (! primed)
    {
        last = settings;
        delaySamplesA = targetA;
        delaySamplesB = targetB;
        primed = true;
    }

    for (int path = 0; path < 2; ++path)
    {
        loopLowCut[(size_t) path].setup(SvfCore::Response::HighPass, settings.lowCutHz, butterworthQ, 0.0, sampleRate);
        loopHighCut[(size_t) path].setup(SvfCore::Response::LowPass, settings.highCutHz, butterworthQ, 0.0, sampleRate);
    }

    const double glide = 1.0 - (double) onePole(glideSeconds, sampleRate);
    const float duckAttack = onePole(duckAttackSeconds, sampleRate);
    const float duckRelease = onePole((double) settings.duckReleaseMs / 1000.0, sampleRate);
    const float driveGain = 1.0f + 3.0f * settings.drive;
    const float diffuserGain = diffuserCoefficient * settings.diffusion;
    const double modStep = (double) settings.modRateHz / sampleRate;
    const double maxDelay = DelayTimeMapping::maxSeconds * sampleRate;
    const float lastFeedbackB = secondLine ? last.feedbackB : last.feedbackA;
    const float targetFeedbackB = secondLine ? settings.feedbackB : settings.feedbackA;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float t = (float) (sample + 1) / (float) numSamples;
        const float feedbackA = last.feedbackA + (settings.feedbackA - last.feedbackA) * t;
        const float feedbackB = lastFeedbackB + (targetFeedbackB - lastFeedbackB) * t;
        const float mix = last.mix + (settings.mix - last.mix) * t;
        const float width = last.width + (settings.width - last.width) * t;
        const float wowSamples = (float) (wowSeconds * sampleRate) * (last.modDepth + (settings.modDepth - last.modDepth) * t);

        // A time change glides, so it bends the pitch instead of clicking.
        delaySamplesA += (targetA - delaySamplesA) * glide;
        delaySamplesB += (targetB - delaySamplesB) * glide;

        const float wowA = wowSamples * (float) std::sin(juce::MathConstants<double>::twoPi * modPhase);
        const float wowB = wowSamples * (float) std::sin(juce::MathConstants<double>::twoPi * (modPhase - 0.25));
        modPhase += modStep;
        modPhase -= std::floor(modPhase);

        // Read before write, so the feedback can join this sample's input; Lagrange reads one sample newer, hence at least 2.
        const float a = lineA.popSample(0, (float) juce::jlimit(2.0, maxDelay, delaySamplesA + wowA));
        const float b = lineB.popSample(0, (float) juce::jlimit(2.0, maxDelay, delaySamplesB + wowB));

        const float dryLeft = left[sample], dryRight = right[sample];
        const float fbA = feedbackPath(a, 0, settings, driveGain, diffuserGain);
        const float fbB = feedbackPath(b, 1, settings, driveGain, diffuserGain);
        float wetLeft = a, wetRight = b;

        switch (settings.mode)
        {
            case DelayMode::PingPong:
                lineA.pushSample(0, 0.5f * (dryLeft + dryRight) + feedbackA * fbB);
                lineB.pushSample(0, feedbackA * fbA);
                break;

            case DelayMode::MidSide:
                lineA.pushSample(0, 0.5f * (dryLeft + dryRight) + feedbackA * fbA);
                lineB.pushSample(0, 0.5f * (dryLeft - dryRight) + feedbackB * fbB);
                wetLeft = a + b;
                wetRight = a - b;
                break;

            case DelayMode::Wide:
                lineA.pushSample(0, dryLeft + feedbackA * fbA);
                lineB.pushSample(0, dryRight + feedbackA * fbB);
                wetRight = -b;
                break;

            case DelayMode::Stereo:
            case DelayMode::Dual:
            case DelayMode::Diffuse:
            default:
                lineA.pushSample(0, dryLeft + feedbackA * fbA);
                lineB.pushSample(0, dryRight + feedbackB * fbB);
                break;
        }

        const float mid = 0.5f * (wetLeft + wetRight);
        const float side = 0.5f * (wetLeft - wetRight) * width;

        // Ducking follows the dry mid, so the repeats step back while the source plays.
        const float level = std::abs(0.5f * (dryLeft + dryRight));
        duckEnvelope = level > duckEnvelope ? duckAttack * duckEnvelope + (1.0f - duckAttack) * level
                                            : duckRelease * duckEnvelope + (1.0f - duckRelease) * level;
        const float levelDb = juce::Decibels::gainToDecibels(duckEnvelope, -120.0f);
        const float duck = 1.0f - settings.duckAmount * juce::jlimit(0.0f, 1.0f, (levelDb - duckFloorDb) / -duckFloorDb);

        left[sample] = dryLeft * (1.0f - mix) + (mid + side) * duck * mix;
        right[sample] = dryRight * (1.0f - mix) + (mid - side) * duck * mix;
    }

    last = settings;
}

std::pair<double, double> DelayCore::repeatTimes(const Settings& settings, const int repeat) noexcept
{
    const double n = (double) juce::jmax(1, repeat);
    return { n * settings.secondsA, n * (usesSecondLine(settings.mode) ? settings.secondsB : settings.secondsA) };
}

double DelayCore::repeatSmearSeconds(const Settings& settings, const int repeat) noexcept
{
    return settings.mode == DelayMode::Diffuse ? (double) settings.diffusion * (double) repeat * smearSpanSeconds : 0.0;
}

std::pair<float, float> DelayCore::repeatLevels(const Settings& settings, const int repeat) noexcept
{
    const int n = juce::jmax(1, repeat);
    const float levelA = std::pow(settings.feedbackA, (float) (n - 1));

    switch (settings.mode)
    {
        case DelayMode::PingPong:  return n % 2 == 1 ? std::pair { levelA, 0.0f } : std::pair { 0.0f, levelA };
        case DelayMode::Wide:      return { levelA, -levelA };
        case DelayMode::Dual:
        case DelayMode::MidSide:   return { levelA, std::pow(settings.feedbackB, (float) (n - 1)) };
        case DelayMode::Stereo:
        case DelayMode::Diffuse:
        default:                   return { levelA, levelA };
    }
}
