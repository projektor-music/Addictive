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
#include "Effects/Dsp/FilterResponse.h"
#include "Effects/Dsp/OnePoleTpt.h"
#include "Effects/Dsp/SvfCore.h"
#include "Effects/Engine/EffectProcessor.h"

#include <array>
#include <utility>
#include <vector>

//==============================================================================
/** The clean Filter effect: up to four SVF stages per channel, with a one-pole stage ahead of them at 6 and 18 dB, drive before them, mix and output after. */
class FilterEffect final : public EffectProcessor
{
public:
    using EffectProcessor::EffectProcessor;

    /** The most SVF stages a slope runs. */
    static constexpr int maxStages = FilterResponse::maxStages;

    /** The slopes `type` offers, shallowest first: all six for Low Pass and High Pass, 12 and 24 dB for the rest. */
    [[nodiscard]] static std::vector<FilterSlope> slopesFor(FilterType type);

    /** The slope `type` runs for a stored `slope`: itself when offered, else 12 dB for 6 dB and 24 dB for 18, 36 and 48. */
    [[nodiscard]] static FilterSlope effectiveSlope(FilterType type, FilterSlope slope) noexcept;

    /** The slope's dB per octave: 6, 12, 18, 24, 36 or 48. */
    [[nodiscard]] static int slopeDb(FilterSlope slope) noexcept;

    /** How many SVF stages `slope` runs: none at 6 dB, one at 12 and 18, two at 24, three at 36, four at 48. */
    [[nodiscard]] static int stageCount(FilterSlope slope) noexcept;

    /** Whether `slope` runs a first-order pole ahead of its stages: 6 and 18 dB. */
    [[nodiscard]] static bool usesPole(FilterSlope slope) noexcept;

    /** The response and Q of SVF stage `stage` (0 .. stageCount(slope) - 1) for `type`, an effective `slope` and resonance 0..100. */
    [[nodiscard]] static std::pair<SvfCore::Response, double> stageSetup(FilterType type, FilterSlope slope, int stage, float resonance);

    /** Each stage's peak gain: the whole of `peakGainDb` at 12 dB/oct, half of it per stage at 24. */
    [[nodiscard]] static double stageGainDb(FilterSlope slope, float peakGainDb) noexcept;

    /** The gain Drive applies to the Visualizer's reference level: tanh(g x) / x at x = displayDriveLevel, exactly 1 at 0 dB, where the processor skips the shaper. */
    [[nodiscard]] static double displayDriveGain(float driveDb) noexcept;

    /** The level, in dB, of the dry/wet blend at `hz`: (1 - mix) + mix x displayDriveGain(driveDb) x the pole's and every stage's response; what the Visualizer draws. */
    [[nodiscard]] static double displayResponseDb(FilterType type, FilterSlope slope, double cutoffHz, float resonance,
                                                  float peakGainDb, float driveDb, float mixPercent,
                                                  double sampleRate, double hz) noexcept;

    /** The reference level the Visualizer reads Drive at: -6 dBFS. */
    static constexpr double displayDriveLevel = 0.5;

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
    std::array<std::array<SvfCore, maxStages>, 2> stages;
    /** The 6 and 18 dB slopes' first-order stage, per channel. */
    std::array<OnePoleTpt, 2> poles;
    /** log2 Hz per channel, carried across sub-blocks. */
    float lastLogCutoff[2] { 10.0f, 10.0f };
    float lastMix = 1.0f, lastOutputGain = 1.0f;
};
