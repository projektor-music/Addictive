/*
  ==============================================================================

    EqEffect.cpp
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#include "EqEffect.h"

#include <cmath>

//==============================================================================

namespace
{
    /** Gain Scale applies to the types that have a gain; the rest ignore it anyway. */
    bool scalesGain(const EqBandType type) noexcept
    {
        return type == EqBandType::Bell || type == EqBandType::LowShelf || type == EqBandType::HighShelf
               || type == EqBandType::TiltShelf;
    }
}

int EqEffect::laneValue(const int band, const int lane) const noexcept
{
    const auto* value = laneValues[(size_t) band][(size_t) lane];
    return juce::roundToInt(value != nullptr ? value->load(std::memory_order_relaxed) : EffectConfigs::eqBandDefault(band, lane));
}

EqBand::Settings EqEffect::targetSettings(const int band) const noexcept
{
    EqBand::Settings settings;
    settings.type = (EqBandType) juce::jlimit(0, (int) EqBandType::TiltShelf, laneValue(band, EffectConfigs::eqBandTypeLane));
    settings.slope = (EqSlope) juce::jlimit(0, (int) EqSlope::Slope48, laneValue(band, EffectConfigs::eqBandSlopeLane));
    settings.frequency = juce::jlimit(20.0, 0.45 * getEffectSampleRate(), (double) parameter(3 * band));
    settings.gainDb = scalesGain(settings.type) ? (double) parameter(3 * band + 1) * (double) parameter(GainScale) / 100.0 : 0.0;
    settings.q = (double) parameter(3 * band + 2);
    return settings;
}

void EqEffect::prepareEffect(double, int)
{
    const auto handle = context.domainState.resolve(EffectConfigs::eqBandID);
    const int firstElement = EffectConfigs::setOfSlot(getSlot()) * EffectConfigs::eqBandCount;

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        for (int lane = 0; lane < EffectConfigs::eqBandLaneCount; ++lane)
            laneValues[(size_t) band][(size_t) lane] = context.domainState.getRawPointer(handle, firstElement + band, lane);

        for (auto& channel : bands[(size_t) band])
            channel.reset();

        lastSettings[(size_t) band] = targetSettings(band);
        lastPlacement[(size_t) band] = -1;
    }

    lastOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
}

void EqEffect::processEffect(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();

    if (numSamples == 0)
        return;

    const bool stereo = buffer.getNumChannels() > 1;
    const double sampleRate = getEffectSampleRate();

    std::array<EqBand::Settings, EffectConfigs::eqBandCount> targets;
    std::array<int, EffectConfigs::eqBandCount> placements;
    std::array<bool, EffectConfigs::eqBandCount> gliding {};
    int activeBands[EffectConfigs::eqBandCount];
    int activeCount = 0;

    for (int band = 0; band < EffectConfigs::eqBandCount; ++band)
    {
        const auto b = (size_t) band;

        if (laneValue(band, EffectConfigs::eqBandEnabledLane) == 0)
        {
            lastPlacement[b] = -1;
            continue;
        }

        targets[b] = targetSettings(band);
        placements[b] = juce::jlimit(0, (int) EqPlacement::Side, laneValue(band, EffectConfigs::eqBandPlacementLane));

        // A band coming back on, or moving channels, starts from clean state with nothing to glide from.
        if (lastPlacement[b] != placements[b])
        {
            for (auto& channel : bands[b])
                channel.reset();

            lastSettings[b] = targets[b];
            lastPlacement[b] = placements[b];
        }

        const auto& from = lastSettings[b];
        gliding[b] = ! juce::exactlyEqual(from.frequency, targets[b].frequency) || ! juce::exactlyEqual(from.gainDb, targets[b].gainDb)
                     || ! juce::exactlyEqual(from.q, targets[b].q);

        activeBands[activeCount++] = band;
    }

    const float targetOutputGain = juce::Decibels::decibelsToGain(parameter(Output));
    auto* left = buffer.getWritePointer(0);
    auto* right = stereo ? buffer.getWritePointer(1) : nullptr;

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const float t = (float) (sample + 1) / (float) numSamples;

        for (int index = 0; index < activeCount; ++index)
        {
            const auto b = (size_t) activeBands[index];
            auto& channels = bands[b];

            // A steady band sets up once per sub-block; a gliding one follows the glide every few samples.
            if (sample == 0 || (gliding[b] && sample % coefficientInterval == 0))
            {
                const auto& from = lastSettings[b];
                auto settings = targets[b];

                if (gliding[b])
                {
                    settings.frequency = std::exp2(std::log2(from.frequency) + (std::log2(settings.frequency) - std::log2(from.frequency)) * t);
                    settings.gainDb = from.gainDb + (settings.gainDb - from.gainDb) * t;
                    settings.q = from.q + (settings.q - from.q) * t;
                }

                channels[0].setup(settings, sampleRate);

                if (placements[b] == (int) EqPlacement::Stereo)
                    channels[1].setup(settings, sampleRate);
            }

            if (right == nullptr)
            {
                left[sample] = channels[0].process(left[sample]);
                continue;
            }

            switch ((EqPlacement) placements[b])
            {
                case EqPlacement::Stereo:
                    left[sample] = channels[0].process(left[sample]);
                    right[sample] = channels[1].process(right[sample]);
                    break;

                case EqPlacement::Left:  left[sample] = channels[0].process(left[sample]);   break;
                case EqPlacement::Right: right[sample] = channels[0].process(right[sample]); break;

                case EqPlacement::Mid:
                case EqPlacement::Side:
                {
                    float mid = (left[sample] + right[sample]) * 0.5f;
                    float side = (left[sample] - right[sample]) * 0.5f;

                    if (placements[b] == (int) EqPlacement::Mid)
                        mid = channels[0].process(mid);
                    else
                        side = channels[0].process(side);

                    left[sample] = mid + side;
                    right[sample] = mid - side;
                    break;
                }
            }
        }

        const float outputGain = lastOutputGain + (targetOutputGain - lastOutputGain) * t;
        left[sample] *= outputGain;

        if (right != nullptr)
            right[sample] *= outputGain;
    }

    for (int index = 0; index < activeCount; ++index)
        lastSettings[(size_t) activeBands[index]] = targets[(size_t) activeBands[index]];

    lastOutputGain = targetOutputGain;
}
