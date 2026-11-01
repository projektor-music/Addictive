/*
  ==============================================================================

    FilterEffect.cpp
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "FilterEffect.h"

#include <cmath>

#include "Effects/Dsp/FilterResponse.h"

//==============================================================================

namespace
{
    /** C3, the note Key Track pivots around. */
    constexpr int keyTrackPivot = 60;
}

std::vector<FilterSlope> FilterEffect::slopesFor(const FilterType type)
{
    return FilterResponse::slopesFor(type);
}

FilterSlope FilterEffect::effectiveSlope(const FilterType type, const FilterSlope slope) noexcept
{
    return FilterResponse::effectiveSlope(type, slope);
}

int FilterEffect::slopeDb(const FilterSlope slope) noexcept
{
    return FilterResponse::slopeDb(slope);
}

int FilterEffect::stageCount(const FilterSlope slope) noexcept
{
    return FilterResponse::stageCount(slope);
}

bool FilterEffect::usesPole(const FilterSlope slope) noexcept
{
    return FilterResponse::usesPole(slope);
}

std::pair<SvfCore::Response, double> FilterEffect::stageSetup(const FilterType type, const FilterSlope slope, const int stage,
                                                             const float resonance)
{
    return FilterResponse::stageSetup(type, slope, stage, resonance);
}

double FilterEffect::stageGainDb(const FilterSlope slope, const float peakGainDb) noexcept
{
    return FilterResponse::stageGainDb(slope, peakGainDb);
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
    const auto wet = displayDriveGain(driveDb) * FilterResponse(type, slope, cutoffHz, resonance, peakGainDb, sampleRate).at(hz);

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

    for (auto& pole : poles)
        pole.reset();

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
    const auto slope = effectiveSlope(type, (FilterSlope) juce::jlimit(0, (int) FilterSlope::Slope48, option()));
    const bool runsPole = usesPole(slope);
    const int count = stageCount(slope);
    const float resonance = parameter(Resonance);
    const double gainDb = type == FilterType::Peak ? stageGainDb(slope, parameter(PeakGain)) : 0.0;
    const float driveDb = parameter(Drive);
    const float driveGain = juce::Decibels::decibelsToGain(driveDb);
    const float targetMix = parameter(Mix) / 100.0f;
    const float targetOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
    const double sampleRate = getEffectSampleRate();

    std::array<std::pair<SvfCore::Response, double>, maxStages> setups {};

    for (int stage = 0; stage < count; ++stage)
        setups[(size_t) stage] = stageSetup(type, slope, stage, resonance);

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

                poles[(size_t) channel].setup(cutoff, sampleRate);
            }

            const float dry = samples[sample];
            float wet = juce::exactlyEqual(driveDb, 0.0f) ? dry : std::tanh(driveGain * dry);

            if (runsPole)
            {
                const auto outputs = poles[(size_t) channel].process(wet);
                wet = type == FilterType::HighPass ? outputs.highPass : outputs.lowPass;
            }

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
