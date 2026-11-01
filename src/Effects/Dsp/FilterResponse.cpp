/*
  ==============================================================================

    FilterResponse.cpp
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#include "FilterResponse.h"

#include <cmath>

#include "Effects/Dsp/OnePoleTpt.h"

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr double resonanceSpan = 24.0;

    /** Butterworth stage Qs for 12, 24, 36 and 48 dB, lowest first; the 24 dB pair keeps the values the filter shipped with. */
    constexpr double butterworthQs[FilterResponse::maxStages][FilterResponse::maxStages] {
        { 0.7071 },
        { 0.5412, 1.3066 },
        { 0.51764, 0.70711, 1.93185 },
        { 0.50980, 0.60134, 0.89998, 2.56292 }
    };

    /** The SVF stage of a third-order Butterworth, after its pole. */
    constexpr double thirdOrderQ = 1.0;

    /** What resonance 0..100 adds to a stage's Q: nothing at 0, so 0 % is Butterworth. */
    double resonanceTerm(const float resonance)
    {
        const double normalised = juce::jlimit(0.0, 1.0, (double) resonance / 100.0);
        return normalised * normalised * resonanceSpan;
    }

    SvfCore::Response responseFor(const FilterType type)
    {
        switch (type)
        {
            case FilterType::HighPass: return SvfCore::Response::HighPass;
            case FilterType::BandPass: return SvfCore::Response::BandPass;
            case FilterType::Notch:    return SvfCore::Response::Notch;
            case FilterType::Peak:     return SvfCore::Response::Bell;
            case FilterType::LowPass:
            default:                   return SvfCore::Response::LowPass;
        }
    }
}

FilterResponse::FilterResponse(const FilterType type, const FilterSlope slope, const double cutoffHz, const float resonance,
                               const float peakGainDb, const double sampleRateToUse) noexcept
    : stageTotal(stageCount(slope)), hasPole(usesPole(slope)), poleHighPass(type == FilterType::HighPass),
      poleGain(OnePoleTpt::gainFor(cutoffHz, sampleRateToUse)), sampleRate(sampleRateToUse)
{
    const double gainDb = type == FilterType::Peak ? stageGainDb(slope, peakGainDb) : 0.0;

    for (int stage = 0; stage < stageTotal; ++stage)
    {
        const auto [response, q] = stageSetup(type, slope, stage, resonance);
        stages[(size_t) stage] = SvfCore::coefficientsFor(response, cutoffHz, q, gainDb, sampleRate);
    }
}

std::complex<double> FilterResponse::at(const double hz) const noexcept
{
    const std::complex<double> s(0.0, std::tan(juce::MathConstants<double>::pi * juce::jlimit(0.0, 0.4999 * sampleRate, hz) / sampleRate));

    std::complex<double> result = 1.0;

    if (hasPole)
        result *= OnePoleTpt::response(poleHighPass, poleGain, s);

    for (int stage = 0; stage < stageTotal; ++stage)
        result *= SvfCore::response(stages[(size_t) stage], s);

    return result;
}

std::vector<FilterSlope> FilterResponse::slopesFor(const FilterType type)
{
    if (type == FilterType::LowPass || type == FilterType::HighPass)
        return { FilterSlope::Slope6, FilterSlope::Slope12, FilterSlope::Slope18, FilterSlope::Slope24, FilterSlope::Slope36,
                 FilterSlope::Slope48 };

    return { FilterSlope::Slope12, FilterSlope::Slope24 };
}

FilterSlope FilterResponse::effectiveSlope(const FilterType type, const FilterSlope slope) noexcept
{
    if (type == FilterType::LowPass || type == FilterType::HighPass)
        return slope;

    if (slope == FilterSlope::Slope12 || slope == FilterSlope::Slope6)
        return FilterSlope::Slope12;

    return FilterSlope::Slope24;
}

int FilterResponse::slopeDb(const FilterSlope slope) noexcept
{
    switch (slope)
    {
        case FilterSlope::Slope6:  return 6;
        case FilterSlope::Slope18: return 18;
        case FilterSlope::Slope24: return 24;
        case FilterSlope::Slope36: return 36;
        case FilterSlope::Slope48: return 48;
        case FilterSlope::Slope12:
        default:                   return 12;
    }
}

int FilterResponse::stageCount(const FilterSlope slope) noexcept
{
    switch (slope)
    {
        case FilterSlope::Slope6:  return 0;
        case FilterSlope::Slope24: return 2;
        case FilterSlope::Slope36: return 3;
        case FilterSlope::Slope48: return 4;
        case FilterSlope::Slope12:
        case FilterSlope::Slope18:
        default:                   return 1;
    }
}

bool FilterResponse::usesPole(const FilterSlope slope) noexcept
{
    return slope == FilterSlope::Slope6 || slope == FilterSlope::Slope18;
}

std::pair<SvfCore::Response, double> FilterResponse::stageSetup(const FilterType type, const FilterSlope slope, const int stage,
                                                                const float resonance)
{
    const auto response = responseFor(type);
    const int count = stageCount(slope);
    const double lastStageResonance = stage == count - 1 ? resonanceTerm(resonance) : 0.0;

    // The pass types cascade Butterworth stages with resonance on the sharpest, last one; Band Pass does so only
    // at 24 dB, and Notch and Peak run identical stages.
    if (type == FilterType::LowPass || type == FilterType::HighPass)
    {
        const double q = slope == FilterSlope::Slope18 ? thirdOrderQ
                                                       : butterworthQs[juce::jlimit(0, maxStages - 1, count - 1)][stage];
        return { response, q + lastStageResonance };
    }

    if (type == FilterType::BandPass && slope == FilterSlope::Slope24)
        return { response, butterworthQs[1][stage] + lastStageResonance };

    return { response, butterworthQ + resonanceTerm(resonance) };
}

double FilterResponse::stageGainDb(const FilterSlope slope, const float peakGainDb) noexcept
{
    return slope == FilterSlope::Slope24 ? (double) peakGainDb / 2.0 : (double) peakGainDb;
}
