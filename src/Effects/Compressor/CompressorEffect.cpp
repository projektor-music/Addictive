/*
  ==============================================================================

    CompressorEffect.cpp
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "CompressorEffect.h"

#include "Effects/Compressor/CompressorCurve.h"

#include <cmath>

//==============================================================================

namespace
{
    constexpr double butterworthQ = 0.7071;
    constexpr float floorDb = -120.0f;
    constexpr float fetBlend = 0.3f, fetDrive = 1.5f;

    float toDb(const float magnitude) noexcept
    {
        return magnitude > 1.0e-6f ? 20.0f * std::log10(magnitude) : floorDb;
    }
}

void CompressorEffect::prepareEffect(double, int)
{
    for (auto& filter : detectorFilters)
        filter.reset();

    rmsState = { 0.0f, 0.0f };
    gainStateDb = { 0.0f, 0.0f };
    lastMakeup = juce::Decibels::decibelsToGain(parameter(Makeup));
    lastMix = parameter(Mix) / 100.0f;
}

void CompressorEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int channels = juce::jmin(2, buffer.getNumChannels());

    if (numSamples == 0 || channels == 0)
        return;

    const double sampleRate = getEffectSampleRate();
    const auto source = (DetectorSource) juce::jlimit(0, (int) DetectorSource::Both, option());
    const bool hasSidechain = buffer.getNumChannels() >= 4;

    CompressorCurve::Settings settings;
    settings.mode = (CompressorMode) juce::jlimit(0, (int) CompressorMode::Opto, mode());
    settings.thresholdDb = parameter(Threshold);
    settings.ratio = parameter(Ratio);
    settings.kneeDb = parameter(Knee);
    settings.upThresholdDb = parameter(UpThreshold);
    settings.upRatio = parameter(UpRatio);

    const bool rms = settings.mode == CompressorMode::Glue || settings.mode == CompressorMode::Opto;
    const float rmsCoefficient = CompressorCurve::coefficient(rmsWindowSeconds, sampleRate);
    const float attackMs = parameter(Attack), releaseMs = parameter(Release);
    const float link = juce::jlimit(0.0f, 1.0f, parameter(StereoLink) / 100.0f);
    const float targetMakeup = juce::Decibels::decibelsToGain(parameter(Makeup));
    const float targetMix = parameter(Mix) / 100.0f;
    const float fetNormaliser = 1.0f / std::tanh(fetDrive);

    for (auto& filter : detectorFilters)
        filter.setup(SvfCore::Response::HighPass, parameter(DetectorLowCut), butterworthQ, 0.0, sampleRate);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        float levelDb[2] { floorDb, floorDb };

        for (int channel = 0; channel < channels; ++channel)
        {
            const float main = buffer.getSample(channel, sample);
            const float side = hasSidechain ? buffer.getSample(channel + 2, sample) : 0.0f;

            float detector = main;

            if (source == DetectorSource::Sidechain)
                detector = side;
            else if (source == DetectorSource::Both)
                detector = std::abs(side) > std::abs(main) ? side : main;

            const float filtered = detectorFilters[(size_t) channel].process(detector);

            if (rms)
            {
                auto& meanSquare = rmsState[(size_t) channel];
                meanSquare = rmsCoefficient * meanSquare + (1.0f - rmsCoefficient) * filtered * filtered;
                levelDb[channel] = toDb(std::sqrt(meanSquare));
            }
            else
            {
                levelDb[channel] = toDb(std::abs(filtered));
            }
        }

        // Stereo Link pulls each channel's level toward the louder one, so a linked image does not shift.
        const float loudest = channels > 1 ? juce::jmax(levelDb[0], levelDb[1]) : levelDb[0];
        const float t = (float) (sample + 1) / (float) numSamples;
        const float makeup = lastMakeup + (targetMakeup - lastMakeup) * t;
        const float mix = lastMix + (targetMix - lastMix) * t;

        for (int channel = 0; channel < channels; ++channel)
        {
            const float linkedDb = levelDb[channel] + (loudest - levelDb[channel]) * link;
            auto& gain = gainStateDb[(size_t) channel];
            gain = CompressorCurve::smooth(settings.mode, gain, CompressorCurve::gainDb(settings, linkedDb), attackMs, releaseMs, sampleRate);

            const float dry = buffer.getSample(channel, sample);
            float wet = dry * juce::Decibels::decibelsToGain(gain, floorDb);

            if (settings.mode == CompressorMode::Fet)
                wet = (1.0f - fetBlend) * wet + fetBlend * std::tanh(fetDrive * wet) * fetNormaliser;

            buffer.setSample(channel, sample, dry * (1.0f - mix) + wet * makeup * mix);
        }
    }

    lastMakeup = targetMakeup;
    lastMix = targetMix;
}
