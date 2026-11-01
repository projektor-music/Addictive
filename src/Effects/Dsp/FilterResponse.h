/*
  ==============================================================================

    FilterResponse.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <complex>
#include <utility>
#include <vector>

#include "Core/Parameters/EffectConfigs.h"
#include "Effects/Dsp/SvfCore.h"

//==============================================================================
/** One filter setting prepared for many frequencies; pure, and at() allocates nothing. */
class FilterResponse
{
public:
    /** The most SVF stages a slope runs. */
    static constexpr int maxStages = 4;

    /** `slope` is what `type` runs, `resonance` is 0..100, and `peakGainDb` applies to Peak only. */
    FilterResponse(FilterType type, FilterSlope slope, double cutoffHz, float resonance, float peakGainDb, double sampleRate) noexcept;

    /** The exact complex response at `hz`. */
    [[nodiscard]] std::complex<double> at(double hz) const noexcept;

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

private:
    std::array<SvfCore::Coefficients, maxStages> stages {};
    int stageTotal = 0;
    bool hasPole = false, poleHighPass = false;
    double poleGain = 0.0, sampleRate = 44100.0;
};
