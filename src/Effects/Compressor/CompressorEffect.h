/*
  ==============================================================================

    CompressorEffect.h
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/SvfCore.h"
#include "Effects/Engine/EffectProcessor.h"

#include <array>

//==============================================================================
/** Feed-forward compressor: detector, static curve, ballistics, FET colour, makeup and mix. Reads channels 2-3 as the sidechain. */
class CompressorEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

protected:
    /** Resets the detector and the gain, and seeds the makeup and mix ramps. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Compresses channels 0-1, detecting from the main input, the sidechain or both as the option says. */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    static constexpr double rmsWindowSeconds = 0.010;

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Threshold, Ratio, UpThreshold, UpRatio, Attack, Release, Knee, DetectorLowCut, StereoLink, Makeup, Mix };

    /** A 12 dB high pass at Detector Low Cut, per channel. */
    std::array<SvfCore, 2> detectorFilters;
    /** Mean square per channel, for the RMS modes. */
    std::array<float, 2> rmsState { 0.0f, 0.0f };
    std::array<float, 2> gainStateDb { 0.0f, 0.0f };
    float lastMakeup = 1.0f, lastMix = 1.0f;
};
