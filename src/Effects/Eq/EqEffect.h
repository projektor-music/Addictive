/*
  ==============================================================================

    EqEffect.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Eq/EqBand.h"
#include "Effects/Engine/EffectProcessor.h"

#include <array>
#include <atomic>

//==============================================================================
/** The eight-band EQ: every enabled band in order, each on its own placement, then Output Gain. */
class EqEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

protected:
    /** Resolves the band lanes, resets every band and seeds the glides from the current values. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Runs the bands sample by sample, gliding frequency in log and gain and Q linearly across the sub-block. */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    static constexpr int coefficientInterval = 4;

    /** Table rows after the 24 band rows, in fx-3's frozen order. */
    enum Parameter { Output = 3 * EffectConfigs::eqBandCount, GainScale };

    /** Band `band`'s target settings from its domain-state lanes and its modulated parameters. */
    [[nodiscard]] EqBand::Settings targetSettings(int band) const noexcept;

    /** Lane `lane` of band `band`, rounded; the lane's default when it did not resolve. */
    [[nodiscard]] int laneValue(int band, int lane) const noexcept;

    /** [band][0 = left or the single channel its placement picks, 1 = right]. */
    std::array<std::array<EqBand, 2>, EffectConfigs::eqBandCount> bands;
    std::array<EqBand::Settings, EffectConfigs::eqBandCount> lastSettings;
    /** -1 while disabled, otherwise the placement the band last ran on. */
    std::array<int, EffectConfigs::eqBandCount> lastPlacement {};
    /** [band][lane] straight into fx_eq_band. */
    std::array<std::array<const std::atomic<float>*, EffectConfigs::eqBandLaneCount>, EffectConfigs::eqBandCount> laneValues {};
    float lastOutputGain = 1.0f;
};
