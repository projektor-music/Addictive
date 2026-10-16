/*
  ==============================================================================

    FilterEffect.h
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/SvfCore.h"
#include "Effects/Engine/EffectProcessor.h"

#include <array>
#include <utility>

//==============================================================================
/** The clean Filter effect: two SVF stages per channel, drive before them, mix and output after. */
class FilterEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

    /** The response and Q of stage `stage` (0 or 1) for `type`, `slope` and resonance 0..100. */
    [[nodiscard]] static std::pair<SvfCore::Response, double> stageSetup(FilterType type, FilterSlope slope, int stage, float resonance);

    /** How many stages `slope` runs: one at 12 dB/oct, two at 24. */
    [[nodiscard]] static int stageCount(FilterSlope slope) noexcept { return slope == FilterSlope::Slope24 ? 2 : 1; }

    /** Each stage's peak gain: the whole of `peakGainDb` at 12 dB/oct, half of it per stage at 24. */
    [[nodiscard]] static double stageGainDb(FilterSlope slope, float peakGainDb) noexcept;

protected:
    /** Resets every stage and seeds the smoothed values from the current parameters. */
    void prepareEffect(double sampleRate, int maximumBlockSize) override;

    /** Drives, filters, then mixes and applies the output gain, gliding the cutoff in log frequency. */
    void processEffect(juce::AudioBuffer<float>& buffer) override;

private:
    static constexpr int coefficientInterval = 4;

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { Cutoff, Resonance, Drive, KeyTrack, Spread, PeakGain, Mix, Output };

    /** Channel `channel`'s target cutoff in log2 Hz, clamped to 20 Hz .. 0.45 x the sample rate. */
    [[nodiscard]] float targetLogCutoff(int channel) const;

    /** [channel][stage]. */
    std::array<std::array<SvfCore, 2>, 2> stages;
    /** log2 Hz per channel, carried across sub-blocks. */
    float lastLogCutoff[2] { 10.0f, 10.0f };
    float lastMix = 1.0f, lastOutputGain = 1.0f;
};
