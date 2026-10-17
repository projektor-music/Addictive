/*
  ==============================================================================

    ReverbCore.cpp
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "ReverbCore.h"

#include "Effects/Reverb/ReverbVoicings.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr std::array<float, ReverbCore::maxErTaps> jitter { 0.31f, -0.27f, 0.11f, -0.43f, 0.22f, -0.05f,
                                                                0.38f, -0.19f, 0.07f, -0.33f, 0.26f, -0.12f };
    constexpr std::array<double, 4> inputDiffuserSeconds { 0.00477, 0.00359, 0.01273, 0.00931 };
    constexpr std::array<double, 2> erDiffuserSeconds { 0.0037, 0.0053 };
    constexpr double maxErSeconds = 0.5;
    constexpr double bassSplitHz = 250.0;
    constexpr double minShortDecaySeconds = 0.05;
    constexpr double glideSeconds = 0.05, duckAttackSeconds = 0.005, modDepthSeconds = 0.0015;
    constexpr float maxInputDiffusion = 0.8f;
    constexpr float duckFloorDb = -40.0f;
    constexpr float minTapMs = 50.0f, maxTapMs = 2000.0f, tapJitter = 0.04f, tapDiffusionScale = 0.6f;
    constexpr float shimmerFeed = 0.5f;
    constexpr std::array<juce::uint32, 2> tapSeeds { 1234u, 5678u };

    bool isTapMode(const ReverbMode mode) noexcept
    {
        return mode == ReverbMode::Gated || mode == ReverbMode::Reverse;
    }
    /** The 4 x 4 Hadamard's normalisation, which keeps it orthogonal and so lossless. */
    constexpr float hadamardScale = 0.5f;

    float onePole(const double seconds, const double sampleRate) noexcept
    {
        return (float) std::exp(-1.0 / juce::jmax(1.0, seconds * sampleRate));
    }

    double sizeScale(const float size) noexcept
    {
        return 0.3 + 1.7 * (double) size;
    }

    float lineLengthMs(const ReverbModeShape& shape, const int line) noexcept
    {
        return line < ReverbCore::linesPerGroup ? shape.shortLinesMs[(size_t) line] : shape.longLinesMs[(size_t) (line - ReverbCore::linesPerGroup)];
    }

    /** In-place 4-point Hadamard. */
    void hadamard(float* v) noexcept
    {
        const float a = v[0] + v[1], b = v[0] - v[1], c = v[2] + v[3], d = v[2] - v[3];
        v[0] = (a + c) * hadamardScale;
        v[1] = (b + d) * hadamardScale;
        v[2] = (a - c) * hadamardScale;
        v[3] = (b - d) * hadamardScale;
    }
}

double ReverbCore::lineGain(const double lengthMs, const double rtSeconds) noexcept
{
    return std::pow(10.0, -3.0 * (lengthMs / 1000.0) / juce::jmax(1.0e-3, rtSeconds));
}

std::pair<double, double> ReverbCore::groupDecays(const Settings& settings) noexcept
{
    const auto& voicing = ReverbVoicings::voicing(settings.mode, settings.tonality);
    const double decay = (double) settings.decayMs / 1000.0;
    return { juce::jmax(minShortDecaySeconds, decay * (double) voicing.shortRatio), decay };
}

std::pair<float, float> ReverbCore::erTap(const Settings& settings, const int channel, const int tap) noexcept
{
    const auto& shape = ReverbVoicings::shape(settings.mode);
    const auto& voicing = ReverbVoicings::voicing(settings.mode, settings.tonality);
    const int taps = shape.erTaps;

    if (tap < 0 || tap >= taps)
        return { 0.0f, 0.0f };

    const float position = std::pow(((float) tap + 0.5f) / (float) taps, 1.5f);
    const float wobble = 1.0f + 0.07f * jitter[(size_t) (channel == 0 ? tap : maxErTaps - 1 - tap)];
    const float timeMs = shape.erSpanMs * (0.25f + 1.5f * settings.erSize) * voicing.erTimeScale * position * wobble;
    const float gain = std::pow(1.0f - (float) tap / (float) taps, 1.5f) * (tap % 2 == 0 ? 1.0f : -1.0f);

    return { timeMs, gain };
}

float ReverbCore::tapLengthMs(const Settings& settings) noexcept
{
    return juce::jlimit(minTapMs, maxTapMs, settings.decayMs);
}

float ReverbCore::tailLevel(const Settings& settings, const double seconds) noexcept
{
    if (isTapMode(settings.mode))
    {
        const double u = seconds / ((double) tapLengthMs(settings) / 1000.0);

        if (u < 0.0 || u > 1.0)
            return 0.0f;

        const auto& tap = ReverbVoicings::tapVoicing(settings.mode, settings.tonality);
        return ReverbVoicings::tapEnvelope(tap, juce::roundToInt(u * (tapCount - 1)), tapCount);
    }

    const auto& voicing = ReverbVoicings::voicing(settings.mode, settings.tonality);
    const auto [shortDecay, longDecay] = groupDecays(settings);
    const double t = juce::jmax(0.0, seconds);

    return (float) ((double) voicing.shortMix * std::pow(10.0, -3.0 * t / shortDecay)
                    + (1.0 - (double) voicing.shortMix) * std::pow(10.0, -3.0 * t / longDecay));
}

float ReverbCore::allpass(juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None>& line, const int delaySamples,
                          const float g, const float x) noexcept
{
    // w = x + g w[n - D], y = w[n - D] - g w, reading before this sample is written.
    const float delayed = line.popSample(0, (float) delaySamples);
    const float w = x + g * delayed;
    line.pushSample(0, w);
    return delayed - g * w;
}

void ReverbCore::prepare(const double newSampleRate, int)
{
    sampleRate = newSampleRate;

    for (auto& line : lines)
    {
        line.setMaximumDelayInSamples((int) std::ceil(ReverbVoicings::maxLineSeconds * sampleRate) + 8);
        line.prepare({ sampleRate, 1, 1 });
    }

    for (size_t index = 0; index < inputDiffusers.size(); ++index)
    {
        inputDiffuserSamples[index] = juce::jmax(1, (int) std::round(inputDiffuserSeconds[index] * sampleRate));
        inputDiffusers[index].setMaximumDelayInSamples(inputDiffuserSamples[index] + 2);
        inputDiffusers[index].prepare({ sampleRate, 1, 1 });
    }

    for (size_t index = 0; index < erDiffusers.size(); ++index)
    {
        erDiffuserSamples[index] = juce::jmax(1, (int) std::round(erDiffuserSeconds[index % 2] * sampleRate));
        erDiffusers[index].setMaximumDelayInSamples(erDiffuserSamples[index] + 2);
        erDiffusers[index].prepare({ sampleRate, 1, 1 });
    }

    for (size_t index = 0; index < rightTapDiffusers.size(); ++index)
    {
        rightTapDiffusers[index].setMaximumDelayInSamples(inputDiffuserSamples[index] + 2);
        rightTapDiffusers[index].prepare({ sampleRate, 1, 1 });
    }

    for (auto& buffer : tapBuffers)
    {
        buffer.setMaximumDelayInSamples((int) std::ceil(tapBufferSeconds * sampleRate) + 2);
        buffer.prepare({ sampleRate, 1, 1 });
    }

    for (auto& shifter : shifters)
        shifter.prepare(sampleRate);

    preDelay.setMaximumDelayInSamples((int) std::ceil((maxPreDelaySeconds + maxErSeconds) * sampleRate) + 4);
    preDelay.prepare({ sampleRate, 1, 2 });

    reset();
}

void ReverbCore::resetFdn() noexcept
{
    for (auto& line : lines)
        line.reset();

    lineOutputs.fill(0.0f);
    dampState.fill(0.0f);
    bassState.fill(0.0f);
}

void ReverbCore::rebuildTaps(const Settings& settings) noexcept
{
    const float lengthMs = tapLengthMs(settings);

    if (juce::exactlyEqual(lengthMs, builtTapLengthMs) && builtTapMode == (int) settings.mode && builtTapTonality == settings.tonality)
        return;

    builtTapLengthMs = lengthMs;
    builtTapMode = (int) settings.mode;
    builtTapTonality = settings.tonality;

    const auto& voicing = ReverbVoicings::tapVoicing(settings.mode, settings.tonality);
    const double lengthSamples = (double) lengthMs / 1000.0 * sampleRate;
    const double maxSamples = tapBufferSeconds * sampleRate;

    for (size_t channel = 0; channel < 2; ++channel)
    {
        // Each channel jitters from its own fixed seed, so the taps differ per side yet every render matches.
        juce::uint32 state = tapSeeds[channel];
        float energy = 0.0f;

        for (int tap = 0; tap < tapCount; ++tap)
        {
            state = state * 1664525u + 1013904223u;
            const float jitter = ((float) (state >> 8) / (float) (1u << 24) * 2.0f - 1.0f) * tapJitter;
            const double at = lengthSamples * ((double) tap + 0.5) / (double) tapCount * (1.0 + (double) jitter);

            const float gain = ReverbVoicings::tapEnvelope(voicing, tap, tapCount) * (voicing.alternateSign && tap % 2 == 1 ? -1.0f : 1.0f);
            tapSamples[channel][(size_t) tap] = (float) juce::jlimit(0.0, maxSamples, at);
            tapGains[channel][(size_t) tap] = gain;
            energy += gain * gain;
        }

        // Unit energy, so every tonality and length plays at one level.
        const float normaliser = energy > 0.0f ? 1.0f / std::sqrt(energy) : 0.0f;

        for (auto& gain : tapGains[channel])
            gain *= normaliser;
    }
}

void ReverbCore::reset() noexcept
{
    resetFdn();

    for (auto& diffuser : inputDiffusers)
        diffuser.reset();

    for (auto& diffuser : erDiffusers)
        diffuser.reset();

    preDelay.reset();

    for (auto& filter : erTone)
        filter.reset();

    for (auto* filters : { &erLowCut, &erHighCut, &lateLowCut, &lateHighCut })
        for (auto& filter : *filters)
            filter.reset();

    for (auto& diffuser : rightTapDiffusers)
        diffuser.reset();

    for (auto& buffer : tapBuffers)
        buffer.reset();

    for (auto& shifter : shifters)
        shifter.reset();

    for (auto& filter : tapTone)
        filter.reset();

    builtTapLengthMs = -1.0f;
    builtTapMode = -1;
    builtTapTonality = -1;
    lastMode = -1;

    for (size_t line = 0; line < modPhases.size(); ++line)
        modPhases[line] = (double) line / 8.0;

    duckEnvelope = 0.0f;
    primed = false;
}

void ReverbCore::process(float* left, float* right, const int numSamples, const Settings& settings) noexcept
{
    if (numSamples <= 0)
        return;

    const auto& shape = ReverbVoicings::shape(settings.mode);
    const auto& voicing = ReverbVoicings::voicing(settings.mode, settings.tonality);
    const double msToSamples = sampleRate / 1000.0;
    const double scale = sizeScale(settings.size);
    const bool tapMode = isTapMode(settings.mode);
    const bool shimmerMode = settings.mode == ReverbMode::Shimmer;

    // The tap modes skip the FDN, so its state is cleared on the way in rather than replayed on the way out.
    if (tapMode && lastMode != (int) settings.mode)
        resetFdn();

    lastMode = (int) settings.mode;

    const auto& tapVoicing = ReverbVoicings::tapVoicing(settings.mode, settings.tonality);
    const float tapDiffusion = juce::jmin(maxInputDiffusion, tapDiffusionScale * settings.diffusion * tapVoicing.diffusionScale);

    if (tapMode)
    {
        rebuildTaps(settings);

        for (auto& filter : tapTone)
            filter.setup(tapVoicing.toneHz, sampleRate);
    }

    const auto& shimmerVoicing = ReverbVoicings::shimmerVoicing(settings.tonality);
    const float shimmerGain = shimmerMode ? settings.shimmer * shimmerFeed : 0.0f;
    const bool secondShifter = shimmerMode && shimmerVoicing.mixB > 0.0f;

    if (shimmerMode)
    {
        shifters[0].setSemitones(shimmerVoicing.semitonesA);
        shifters[1].setSemitones(shimmerVoicing.semitonesB);
    }

    std::array<double, 2 * linesPerGroup> targetSamples {};

    for (int line = 0; line < 2 * linesPerGroup; ++line)
        targetSamples[(size_t) line] = (double) lineLengthMs(shape, line) * scale * msToSamples;

    // The first block after a reset has nothing to ramp or glide from.
    if (! primed)
    {
        last = settings;
        lineSamples = targetSamples;
        primed = true;
    }

    // Per-line loop gains: overall at DC, the bass band's against it, and the damping low pass's Nyquist ratio.
    const auto [shortDecay, longDecay] = groupDecays(settings);
    const double dampingAmount = juce::jlimit(0.0, 1.0, (double) (settings.damping * voicing.dampingScale));
    const double bassRatio = (double) (settings.bassDecay * voicing.bassScale);
    std::array<float, 2 * linesPerGroup> gainDc {}, bassGain {}, dampCoefficient {};

    for (int line = 0; line < 2 * linesPerGroup; ++line)
    {
        const double rt = line < linesPerGroup ? shortDecay : longDecay;
        const double lengthMs = targetSamples[(size_t) line] / msToSamples;
        const double dc = lineGain(lengthMs, rt);
        const double high = lineGain(lengthMs, rt * (1.0 - 0.9 * dampingAmount));
        const double low = lineGain(lengthMs, rt * juce::jmax(0.01, bassRatio));
        const double r = high / dc;

        gainDc[(size_t) line] = (float) dc;
        bassGain[(size_t) line] = (float) (low / dc);
        dampCoefficient[(size_t) line] = (float) ((1.0 - r) / (1.0 + r));
    }

    // A group's impulse energy is 1 / (1 - g^2) at its mean line gain, so its output is scaled by the root of the inverse to keep the level steady.
    std::array<float, 2> groupNormaliser {};

    for (int group = 0; group < 2; ++group)
    {
        double meanGain = 0.0;

        for (int line = group * linesPerGroup; line < (group + 1) * linesPerGroup; ++line)
            meanGain += (double) gainDc[(size_t) line] / linesPerGroup;

        groupNormaliser[(size_t) group] = (float) std::sqrt(juce::jmax(0.0, 1.0 - meanGain * meanGain));
    }

    const float bassCoefficient = (float) (1.0 - std::exp(-juce::MathConstants<double>::twoPi * bassSplitHz / sampleRate));
    const float inputDiffusion = juce::jmin(maxInputDiffusion, settings.diffusion * 0.75f * shape.diffusionScale * voicing.diffusionScale);
    const float erDiffusion = 0.7f * settings.erDiffusion;
    const float modDepthSamples = (float) (settings.modDepth * shape.modScale * voicing.modScale * modDepthSeconds * sampleRate);
    const double glide = 1.0 - (double) onePole(glideSeconds, sampleRate);
    const float duckAttack = onePole(duckAttackSeconds, sampleRate);
    const float duckRelease = onePole((double) settings.duckReleaseMs / 1000.0, sampleRate);
    const bool hasEarly = shape.erTaps > 0;
    const float earlyGain = hasEarly ? std::cos(settings.balance * juce::MathConstants<float>::halfPi) : 0.0f;
    const float lateGain = hasEarly ? std::sin(settings.balance * juce::MathConstants<float>::halfPi) : 1.0f;
    const float erNormaliser = hasEarly ? 1.0f / std::sqrt((float) shape.erTaps) : 0.0f;
    const double maxLineSamples = ReverbVoicings::maxLineSeconds * sampleRate;
    const double maxPreDelaySamples = (maxPreDelaySeconds + maxErSeconds) * sampleRate;

    std::array<float, maxErTaps * 2> erTapSamples {}, erTapGains {};

    for (int channel = 0; channel < 2; ++channel)
    {
        erTone[(size_t) channel].setup(voicing.erToneHz, sampleRate);
        erLowCut[(size_t) channel].setup(SvfCore::Response::HighPass, settings.erLowCutHz, butterworthQ, 0.0, sampleRate);
        erHighCut[(size_t) channel].setup(SvfCore::Response::LowPass, settings.erHighCutHz, butterworthQ, 0.0, sampleRate);
        lateLowCut[(size_t) channel].setup(SvfCore::Response::HighPass, settings.lowCutHz, butterworthQ, 0.0, sampleRate);
        lateHighCut[(size_t) channel].setup(SvfCore::Response::LowPass, settings.highCutHz, butterworthQ, 0.0, sampleRate);

        for (int tap = 0; tap < shape.erTaps; ++tap)
        {
            const auto [timeMs, gain] = erTap(settings, channel, tap);
            erTapSamples[(size_t) (channel * maxErTaps + tap)] = (float) (timeMs * msToSamples);
            erTapGains[(size_t) (channel * maxErTaps + tap)] = gain * erNormaliser;
        }
    }

    std::array<double, 2 * linesPerGroup> modSteps {};

    for (int line = 0; line < 2 * linesPerGroup; ++line)
        modSteps[(size_t) line] = (double) settings.modRateHz * (1.0 + 0.1 * line) / sampleRate;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float t = (float) (sample + 1) / (float) numSamples;
        const float mix = last.mix + (settings.mix - last.mix) * t;
        const float width = last.width + (settings.width - last.width) * t;
        const float preDelayMs = last.preDelayMs + (settings.preDelayMs - last.preDelayMs) * t;
        const float preSamples = (float) juce::jlimit(0.0, maxPreDelaySamples, (double) preDelayMs * msToSamples);
        const float dryLeft = left[sample], dryRight = right[sample];

        // The pre-delay line holds the reflections too: each reads its tap time behind the pre-delay.
        float delayed[2] {}, early[2] {};
        const float dry[2] { dryLeft, dryRight };

        for (int channel = 0; channel < 2; ++channel)
        {
            preDelay.pushSample(channel, dry[channel]);

            for (int tap = 0; tap < shape.erTaps; ++tap)
            {
                const auto index = (size_t) (channel * maxErTaps + tap);
                const float delay = juce::jlimit(0.0f, (float) maxPreDelaySamples, preSamples + erTapSamples[index]);
                early[channel] += erTapGains[index] * preDelay.popSample(channel, delay, false);
            }

            delayed[channel] = preDelay.popSample(channel, preSamples, true);

            if (hasEarly)
            {
                float e = early[channel];
                e = allpass(erDiffusers[(size_t) (channel * 2)], erDiffuserSamples[(size_t) (channel * 2)], erDiffusion, e);
                e = allpass(erDiffusers[(size_t) (channel * 2 + 1)], erDiffuserSamples[(size_t) (channel * 2 + 1)], erDiffusion, e);
                e = erTone[(size_t) channel].process(e).lowPass;
                early[channel] = erHighCut[(size_t) channel].process(erLowCut[(size_t) channel].process(e));
            }
        }

        float late[2] {};

        if (tapMode)
        {
            for (int channel = 0; channel < 2; ++channel)
            {
                const auto ch = (size_t) channel;
                auto& buffer = tapBuffers[ch];
                buffer.pushSample(0, delayed[channel]);

                float sum = 0.0f;

                for (int tap = 0; tap < tapCount; ++tap)
                    sum += tapGains[ch][(size_t) tap] * buffer.popSample(0, tapSamples[ch][(size_t) tap], tap == tapCount - 1);

                auto& diffusers = channel == 0 ? inputDiffusers : rightTapDiffusers;

                for (size_t stage = 0; stage < diffusers.size(); ++stage)
                    sum = allpass(diffusers[stage], inputDiffuserSamples[stage], tapDiffusion, sum);

                late[channel] = tapTone[ch].process(sum).lowPass;
            }
        }
        else
        {
            float input = 0.5f * (delayed[0] + delayed[1]);

            for (size_t stage = 0; stage < inputDiffusers.size(); ++stage)
                input = allpass(inputDiffusers[stage], inputDiffuserSamples[stage], inputDiffusion, input);

            // Read every line, then pass each through its bass split, damping and gain.
            std::array<float, 2 * linesPerGroup> filtered {};

            for (int line = 0; line < 2 * linesPerGroup; ++line)
            {
                const auto l = (size_t) line;
                lineSamples[l] += (targetSamples[l] - lineSamples[l]) * glide;

                const double wow = (double) modDepthSamples * std::sin(juce::MathConstants<double>::twoPi * modPhases[l]);
                modPhases[l] += modSteps[l];
                modPhases[l] -= std::floor(modPhases[l]);

                // Read before write, so the feedback can join this sample's input; Lagrange reads one sample newer, hence at least 2.
                const float y = lines[l].popSample(0, (float) juce::jlimit(2.0, maxLineSamples, lineSamples[l] + wow));
                lineOutputs[l] = y;

                bassState[l] += bassCoefficient * (y - bassState[l]);
                const float split = (y - bassState[l]) + bassState[l] * bassGain[l];

                const float a = dampCoefficient[l];
                dampState[l] = (1.0f - a) * split + a * dampState[l];
                filtered[l] = dampState[l] * gainDc[l];
            }

            hadamard(filtered.data());
            hadamard(filtered.data() + linesPerGroup);

            // Shimmer shifts the long group's sum and feeds it back into the long group, so each pass climbs again.
            float shimmerInput = 0.0f;

            if (shimmerMode)
            {
                const float longSum = 0.25f * (lineOutputs[4] + lineOutputs[5] + lineOutputs[6] + lineOutputs[7]);
                const float shiftedA = shifters[0].process(longSum);
                const float shiftedB = secondShifter ? shifters[1].process(longSum) : shiftedA;
                shimmerInput = shimmerGain * (shiftedA + shimmerVoicing.mixB * (shiftedB - shiftedA));
            }

            for (int line = 0; line < 2 * linesPerGroup; ++line)
                lines[(size_t) line].pushSample(0, input + filtered[(size_t) line] + (line >= linesPerGroup ? shimmerInput : 0.0f));

            // Each group's even lines feed the left and its odd lines the right, with alternating signs.
            const auto& y = lineOutputs;
            const float shortLeft = y[0] - y[2], shortRight = y[1] - y[3];
            const float longLeft = y[4] - y[6], longRight = y[5] - y[7];
            const float shortWeight = voicing.shortMix * groupNormaliser[0], longWeight = (1.0f - voicing.shortMix) * groupNormaliser[1];
            late[0] = shortWeight * shortLeft + longWeight * longLeft;
            late[1] = shortWeight * shortRight + longWeight * longRight;
        }

        const float lateLeft = lateHighCut[0].process(lateLowCut[0].process(late[0]));
        const float lateRight = lateHighCut[1].process(lateLowCut[1].process(late[1]));

        const float wetLeft = early[0] * earlyGain + lateLeft * lateGain;
        const float wetRight = early[1] * earlyGain + lateRight * lateGain;
        const float mid = 0.5f * (wetLeft + wetRight);
        const float side = 0.5f * (wetLeft - wetRight) * width;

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
