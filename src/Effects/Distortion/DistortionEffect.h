/*
  ==============================================================================

    DistortionEffect.h
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/OnePoleTpt.h"
#include "Effects/Dsp/SvfCore.h"
#include "Effects/Engine/EffectProcessor.h"

#include <array>
#include <atomic>
#include <memory>

//==============================================================================
/** The twelve-mode distortion, its shaper run oversampled at the distortion's own factor and its dry path delayed to match. */
class DistortionEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

protected:
    /** Builds the oversampler at UserSettingsManager's distortion factor, sizes the dry delay to its latency and resets every filter. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Pre-filters when Pre Filter is on, bias then drive, the oversampled shaper, the DC blocker when DC Filter is on, post-filters when Post Filter is on, tilt, auto gain, mix and output. */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

    /** The oversampler's integer latency in samples. */
    [[nodiscard]] int getEffectLatency() const override { return latency; }

private:
    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Drive, Bias, Character, PreLowCut, PreHighCut, PostLowCut, PostHighCut, PostTilt, Mix, Output, AutoGain };

    /** One oversampled sample through the mode's level shift and shaper, with the per-channel state the stateful modes keep. */
    [[nodiscard]] float shape(DistortionMode mode, float x, float c, int channel) noexcept;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler;
    /** 2 x maximumBlockSize. */
    juce::AudioBuffer<float> dryCopy;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay;
    int latency = 0;
    double oversampledRate = 44100.0;
    float fuzzCoefficient = 0.0f, levelCoefficient = 0.0f;

    /** 12 dB, per channel. */
    std::array<SvfCore, 2> preLow, preHigh, postLow, postHigh;
    /** A 10 Hz high pass, and the 1 kHz tilt pair. */
    std::array<OnePoleTpt, 2> dcBlocker, tilt;
    /** Overdrive's 720 Hz split, the pedal and Tape tone low pass, and Distortion's gain-bandwidth low pass, run at the oversampled rate. */
    std::array<OnePoleTpt, 2> overdriveSplit, toneFilter, bandwidthFilter;
    /** The level envelope is the 10 ms average of the driven signal's magnitude that the level shift scales. */
    std::array<float, 2> tapePrevious { 0.0f, 0.0f }, fuzzEnvelope { 0.0f, 0.0f }, levelEnvelope { 0.0f, 0.0f };
    float lastMix = 1.0f, lastOutputGain = 1.0f;
    /** fx_dist_dc for this instance, resolved in prepareEffect(). */
    const std::atomic<float>* dcFilterValue = nullptr;
    /** fx_dist_pre_filter for this instance, resolved in prepareEffect(). */
    const std::atomic<float>* preFilterValue = nullptr;
    /** fx_dist_post_filter for this instance, resolved in prepareEffect(). */
    const std::atomic<float>* postFilterValue = nullptr;
};
