/*
  ==============================================================================

    FilterEffect.cpp
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "FilterEffect.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr double resonanceSpan = 24.0;

    /** The Butterworth fourth-order pair's two stage Qs. */
    constexpr double fourthOrderQ[2] { 0.5412, 1.3066 };

    /** C3, the note Key Track pivots around. */
    constexpr int keyTrackPivot = 60;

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

std::pair<SvfCore::Response, double> FilterEffect::stageSetup(const FilterType type, const FilterSlope slope, const int stage,
                                                             const float resonance)
{
    const auto response = responseFor(type);
    const bool cascadesButterworth = type == FilterType::LowPass || type == FilterType::HighPass || type == FilterType::BandPass;

    // At 24 dB the pass types cascade the fourth-order Butterworth pair, resonance riding on the sharper stage;
    // Notch and Peak run two identical stages.
    if (slope == FilterSlope::Slope24 && cascadesButterworth)
        return { response, stage == 0 ? fourthOrderQ[0] : fourthOrderQ[1] + resonanceTerm(resonance) };

    return { response, butterworthQ + resonanceTerm(resonance) };
}

double FilterEffect::stageGainDb(const FilterSlope slope, const float peakGainDb) noexcept
{
    return slope == FilterSlope::Slope24 ? (double) peakGainDb / 2.0 : (double) peakGainDb;
}

double FilterEffect::displayDriveGain(const float driveDb) noexcept
{
    if (juce::exactlyEqual(driveDb, 0.0f))
        return 1.0;

    const double g = juce::Decibels::decibelsToGain((double) driveDb);
    return std::tanh(g * displayDriveLevel) / displayDriveLevel;
}

double FilterEffect::displayResponseDb(const FilterType type, const FilterSlope slope, const double cutoffHz, const float resonance,
                                       const float peakGainDb, const float driveDb, const float mixPercent,
                                       const double sampleRate, const double hz) noexcept
{
    const double gainDb = type == FilterType::Peak ? stageGainDb(slope, peakGainDb) : 0.0;
    std::complex<double> wet = displayDriveGain(driveDb);

    for (int stage = 0; stage < stageCount(slope); ++stage)
    {
        const auto [response, q] = stageSetup(type, slope, stage, resonance);
        wet *= SvfCore::response(response, cutoffHz, q, gainDb, sampleRate, hz);
    }

    const double mix = (double) mixPercent / 100.0;
    const auto blend = (1.0 - mix) + mix * wet;
    return 20.0 * std::log10(juce::jmax(1.0e-12, std::abs(blend)));
}

float FilterEffect::targetLogCutoff(const int channel) const
{
    const float keyTrack = parameter(KeyTrack) / 100.0f;
    const float note = (float) context.lastNote.load(std::memory_order_relaxed);
    const float spread = parameter(Spread) / 24.0f;

    // Spread moves the left channel down and the right up by half its semitones each.
    float logCutoff = std::log2(juce::jmax(1.0f, parameter(Cutoff))) + (note - (float) keyTrackPivot) / 12.0f * keyTrack
                      + (channel == 0 ? -spread : spread);

    const float maxHz = (float) (0.45 * getEffectSampleRate());
    return juce::jlimit(std::log2(20.0f), std::log2(maxHz), logCutoff);
}

void FilterEffect::prepareEffect(double, int)
{
    for (auto& channel : stages)
        for (auto& stage : channel)
            stage.reset();

    for (int channel = 0; channel < 2; ++channel)
        lastLogCutoff[channel] = targetLogCutoff(channel);

    lastMix = parameter(Mix) / 100.0f;
    lastOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
}

void FilterEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin(2, buffer.getNumChannels());

    if (numSamples == 0)
        return;

    const auto type = (FilterType) juce::jlimit(0, (int) FilterType::Peak, mode());
    const auto slope = (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope24, option());
    const int count = stageCount(slope);
    const float resonance = parameter(Resonance);
    const double gainDb = type == FilterType::Peak ? stageGainDb(slope, parameter(PeakGain)) : 0.0;
    const float driveDb = parameter(Drive);
    const float driveGain = juce::Decibels::decibelsToGain(driveDb);
    const float targetMix = parameter(Mix) / 100.0f;
    const float targetOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
    const double sampleRate = getEffectSampleRate();

    std::array<std::pair<SvfCore::Response, double>, 2> setups {
        stageSetup(type, slope, 0, resonance), stageSetup(type, slope, 1, resonance)
    };

    for (int channel = 0; channel < channels; ++channel)
    {
        auto* samples = buffer.getWritePointer(channel);
        const float fromLog = lastLogCutoff[channel];
        const float toLog = targetLogCutoff(channel);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            // Coefficients follow the log-frequency glide every few samples rather than every sample.
            if (sample % coefficientInterval == 0)
            {
                const float t = (float) (sample + 1) / (float) numSamples;
                const double cutoff = std::exp2(fromLog + (toLog - fromLog) * t);

                for (int stage = 0; stage < count; ++stage)
                    stages[(size_t) channel][(size_t) stage].setup(setups[(size_t) stage].first, cutoff,
                                                                   setups[(size_t) stage].second, gainDb, sampleRate);
            }

            const float dry = samples[sample];
            float wet = juce::exactlyEqual(driveDb, 0.0f) ? dry : std::tanh(driveGain * dry);

            for (int stage = 0; stage < count; ++stage)
                wet = stages[(size_t) channel][(size_t) stage].process(wet);

            const float t = (float) (sample + 1) / (float) numSamples;
            const float mix = lastMix + (targetMix - lastMix) * t;
            const float outputGain = lastOutputGain + (targetOutputGain - lastOutputGain) * t;

            samples[sample] = (dry * (1.0f - mix) + wet * mix) * outputGain;
        }

        lastLogCutoff[channel] = toLog;
    }

    lastMix = targetMix;
    lastOutputGain = targetOutputGain;
}
