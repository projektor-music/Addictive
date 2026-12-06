/*
  ==============================================================================

    DistortionEffect.cpp
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#include "DistortionEffect.h"

#include "Core/Managers/UserSettingsManager.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Distortion/DistortionShapers.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr double dcBlockerHz = 10.0, tiltHz = 1000.0, overdriveSplitHz = 720.0;
    constexpr double fuzzEnvelopeSeconds = 0.005, levelSeconds = 0.01;

    float smoothstep(const float edge0, const float edge1, const float x) noexcept
    {
        const float t = juce::jlimit(0.0f, 1.0f, (x - edge0) / (edge1 - edge0));
        return t * t * (3.0f - 2.0f * t);
    }

    /** log2 of a factor UserSettingsManager already restricts to 1, 2, 4, 8 or 16. */
    size_t stagesFor(const int factor) noexcept
    {
        size_t stages = 0;

        while ((1 << stages) < factor && stages < 4)
            ++stages;

        return stages;
    }
}

void DistortionEffect::prepareEffect(const double sampleRate, const int maximumBlockSize)
{
    const int factor = UserSettingsManager::getInstance().getDistortionOversamplingFactor();

    oversampler = std::make_unique<juce::dsp::Oversampling<float>>(2, stagesFor(factor),
                                                                   juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
                                                                   true, true);
    oversampler->initProcessing((size_t) juce::jmax(1, maximumBlockSize));
    oversampler->reset();
    latency = juce::roundToInt(oversampler->getLatencyInSamples());
    oversampledRate = sampleRate * (double) oversampler->getOversamplingFactor();
    fuzzCoefficient = std::exp(-1.0f / (float) (fuzzEnvelopeSeconds * oversampledRate));
    levelCoefficient = std::exp(-1.0f / (float) (levelSeconds * oversampledRate));

    dryCopy.setSize(2, juce::jmax(1, maximumBlockSize));
    dryDelay.setMaximumDelayInSamples(juce::jmax(1, latency));
    dryDelay.prepare({ sampleRate, (juce::uint32) juce::jmax(1, maximumBlockSize), 2 });
    dryDelay.setDelay((float) latency);

    dcFilterValue = context.domainState.getRawPointer(context.domainState.resolve(EffectConfigs::distDcFilterID),
                                                      EffectConfigs::setOfSlot(getSlot()));
    preFilterValue = context.domainState.getRawPointer(context.domainState.resolve(EffectConfigs::distPreFilterID),
                                                       EffectConfigs::setOfSlot(getSlot()));
    postFilterValue = context.domainState.getRawPointer(context.domainState.resolve(EffectConfigs::distPostFilterID),
                                                        EffectConfigs::setOfSlot(getSlot()));
    dryDelay.reset();

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto c = (size_t) channel;
        preLow[c].reset();
        preHigh[c].reset();
        postLow[c].reset();
        postHigh[c].reset();
        dcBlocker[c].reset();
        dcBlocker[c].setup(dcBlockerHz, sampleRate);
        tilt[c].reset();
        tilt[c].setup(tiltHz, sampleRate);
        overdriveSplit[c].reset();
        overdriveSplit[c].setup(overdriveSplitHz, oversampledRate);
        toneFilter[c].reset();
        bandwidthFilter[c].reset();
    }

    tapePrevious = { 0.0f, 0.0f };
    fuzzEnvelope = { 0.0f, 0.0f };
    levelEnvelope = { 0.0f, 0.0f };
    lastMix = parameter(Mix) / 100.0f;
    lastOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
}

float DistortionEffect::shape(const DistortionMode mode, float x, const float c, const int channel) noexcept
{
    const auto ch = (size_t) channel;

    // Pulled down by its own level, so an uneven mode keeps its skewed zero crossings at any Drive.
    auto& level = levelEnvelope[ch];
    level = levelCoefficient * level + (1.0f - levelCoefficient) * std::abs(x);
    x -= DistortionShapers::levelShift(mode, c) * level;

    switch (mode)
    {
        case DistortionMode::Tape:
        {
            const float raw = DistortionShapers::tapeStatic(x, c);
            const float output = raw + 0.15f * c * (raw - tapePrevious[ch]);
            tapePrevious[ch] = raw;
            return toneFilter[ch].process(output).lowPass;
        }

        // The lows pass clean and only the highs clip, which keeps the dynamics and the mid hump.
        case DistortionMode::Overdrive:
        {
            const float high = overdriveSplit[ch].process(x).highPass;
            return toneFilter[ch].process((x - high) + std::tanh(high)).lowPass;
        }

        case DistortionMode::Distortion:
            return toneFilter[ch].process(DistortionShapers::opAmp(bandwidthFilter[ch].process(x).lowPass, c)).lowPass;

        case DistortionMode::Fuzz:
        {
            auto& envelope = fuzzEnvelope[ch];
            envelope = fuzzCoefficient * envelope + (1.0f - fuzzCoefficient) * std::abs(x);
            return DistortionShapers::fuzzStatic(x) * smoothstep(0.0f, 0.002f + 0.05f * c, envelope);
        }

        default:
            return DistortionShapers::staticCurve(mode, x, c);
    }
}

void DistortionEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();

    if (numSamples == 0 || buffer.getNumChannels() < 2 || oversampler == nullptr)
        return;

    const double sampleRate = getEffectSampleRate();
    const auto distortionMode = (DistortionMode) juce::jlimit(0, (int) DistortionMode::SineFold, mode());
    const float c = juce::jlimit(0.0f, 1.0f, parameter(Character) / 100.0f);
    const float driveGain = juce::Decibels::decibelsToGain(parameter(Drive));
    const float bias = parameter(Bias) / 100.0f;
    const float tiltDb = parameter(PostTilt);
    const float tiltLow = std::pow(10.0f, -tiltDb / 40.0f), tiltHigh = std::pow(10.0f, tiltDb / 40.0f);
    const float autoGain = std::pow(1.0f / std::sqrt(driveGain), parameter(AutoGain) / 100.0f);
    const float targetMix = parameter(Mix) / 100.0f;
    const float targetOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
    const bool dcFilterOn = dcFilterValue == nullptr || dcFilterValue->load(std::memory_order_relaxed) >= 0.5f;
    const bool preFilterOn = preFilterValue == nullptr || preFilterValue->load(std::memory_order_relaxed) >= 0.5f;
    const bool postFilterOn = postFilterValue == nullptr || postFilterValue->load(std::memory_order_relaxed) >= 0.5f;

    const double driveAmount = (double) parameter(Drive)
                               / (double) EffectParameterSpecs::specsFor(EffectType::Distortion)[(size_t) Drive].max;

    if (distortionMode == DistortionMode::Overdrive)
    {
        for (auto& filter : toneFilter)
            filter.setup(1000.0 * std::pow(6.0, (double) c), oversampledRate);
    }
    else if (distortionMode == DistortionMode::Distortion)
    {
        for (auto& filter : toneFilter)
            filter.setup(20000.0 * std::exp2(-5.0 * (double) c), oversampledRate);

        // An op-amp's gain-bandwidth: the more gain, the less top end reaches the clip.
        for (auto& filter : bandwidthFilter)
            filter.setup(20000.0 / (1.0 + 15.0 * driveAmount), oversampledRate);
    }
    else if (distortionMode == DistortionMode::Tape)
    {
        // Tape loses top end as it is driven harder.
        for (auto& filter : toneFilter)
            filter.setup(20000.0 * std::exp2(-3.0 * driveAmount), oversampledRate);
    }

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto ch = (size_t) channel;
        preLow[ch].setup(SvfCore::Response::HighPass, parameter(PreLowCut), butterworthQ, 0.0, sampleRate);
        preHigh[ch].setup(SvfCore::Response::LowPass, parameter(PreHighCut), butterworthQ, 0.0, sampleRate);
        postLow[ch].setup(SvfCore::Response::HighPass, parameter(PostLowCut), butterworthQ, 0.0, sampleRate);
        postHigh[ch].setup(SvfCore::Response::LowPass, parameter(PostHighCut), butterworthQ, 0.0, sampleRate);

        auto* samples = buffer.getWritePointer(channel);
        auto* dry = dryCopy.getWritePointer(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            dryDelay.pushSample(channel, samples[sample]);
            dry[sample] = dryDelay.popSample(channel);

            const float input = preFilterOn ? preHigh[ch].process(preLow[ch].process(samples[sample])) : samples[sample];
            samples[sample] = (input + bias) * driveGain;
        }
    }

    juce::dsp::AudioBlock<float> block(buffer.getArrayOfWritePointers(), 2, (size_t) numSamples);
    auto oversampled = oversampler->processSamplesUp(block);

    for (int channel = 0; channel < 2; ++channel)
    {
        auto* samples = oversampled.getChannelPointer((size_t) channel);

        for (size_t sample = 0; sample < oversampled.getNumSamples(); ++sample)
            samples[sample] = shape(distortionMode, samples[sample], c, channel);
    }

    oversampler->processSamplesDown(block);

    for (int channel = 0; channel < 2; ++channel)
    {
        const auto ch = (size_t) channel;
        auto* samples = buffer.getWritePointer(channel);
        const auto* dry = dryCopy.getReadPointer(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float wet = dcFilterOn ? dcBlocker[ch].process(samples[sample]).highPass : samples[sample];

            if (postFilterOn)
                wet = postHigh[ch].process(postLow[ch].process(wet));

            const auto split = tilt[ch].process(wet);
            wet = (tiltLow * split.lowPass + tiltHigh * split.highPass) * autoGain;

            const float t = (float) (sample + 1) / (float) numSamples;
            const float mix = lastMix + (targetMix - lastMix) * t;
            const float outputGain = lastOutputGain + (targetOutputGain - lastOutputGain) * t;

            samples[sample] = (dry[sample] * (1.0f - mix) + wet * mix) * outputGain;
        }
    }

    lastMix = targetMix;
    lastOutputGain = targetOutputGain;
}
