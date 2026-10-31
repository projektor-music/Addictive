/*
  ==============================================================================

    MixerEngine.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MixerEngine.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "Core/Parameters/MixConfigs.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

MixerEngine::MixerEngine(DomainStateRegistry& domainStateReference, ModulationRouter& router)
    : cablesHandle(domainStateReference.resolve(MixConfigs::generatorCablesID)), domainState(domainStateReference)
{
    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
            sendLevels[(size_t) slot][(size_t) channel] = router.readFor(ModulationTargets::sendLevelTarget(slot, channel));

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        using Targets = ModulationTargets;
        const auto index = (size_t) channel;

        channelVolume[index] = router.readFor(Targets::channelTarget(channel, Targets::mixerVolumeOffset));
        channelPan[index]    = router.readFor(Targets::channelTarget(channel, Targets::mixerPanOffset));
        channelWidth[index]  = router.readFor(Targets::channelTarget(channel, Targets::mixerWidthOffset));
        channelMute[index]   = router.readFor(Targets::channelTarget(channel, Targets::mixerMuteOffset));
        channelSolo[index]   = router.readFor(Targets::channelTarget(channel, Targets::mixerSoloOffset));
    }

    for (auto& voice : gainDb)
        voice.fill(std::numeric_limits<float>::lowest());
}

void MixerEngine::prepare(const double newSampleRate)
{
    sampleRate = newSampleRate;
}

void MixerEngine::beginSegment() noexcept
{
    channelsInUse = 0;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        cables[(size_t) generator] = (juce::uint8) std::lround(domainState.get(cablesHandle, generator));

    bool anySolo = false;

    for (const auto& solo : channelSolo)
        anySolo = anySolo || solo.valueFor(ModulationRouter::voicelessIndex) >= 0.5f;

    for (size_t channel = 0; channel < sounding.size(); ++channel)
        sounding[channel] = channelSounds(channelMute[channel].valueFor(ModulationRouter::voicelessIndex) >= 0.5f,
                                          channelSolo[channel].valueFor(ModulationRouter::voicelessIndex) >= 0.5f, anySolo);
}

void MixerEngine::beginVoice() noexcept
{
    slotsInUse = 0;
}

void MixerEngine::addGenerator(const int generator, const double* samples, const int numSamples) noexcept
{
    const int bits = cables[(size_t) generator];

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
    {
        if ((bits & (1 << slot)) == 0)
            continue;

        auto& target = slots[(size_t) slot];

        if ((slotsInUse & (1 << slot)) == 0)
        {
            std::copy_n(samples, numSamples, target.begin());
            slotsInUse |= 1 << slot;
            continue;
        }

        for (int s = 0; s < numSamples; ++s)
            target[(size_t) s] += samples[s];
    }
}

float MixerEngine::gainFor(const int voice, const int channel) noexcept
{
    const float db = channelVolume[(size_t) channel].valueFor(voice);
    auto& cached = gainDb[(size_t) voice][(size_t) channel];
    auto& gain = gainValue[(size_t) voice][(size_t) channel];

    // A std::pow behind a one-entry cache, since the value moves at most once per chunk.
    if (! juce::exactlyEqual(db, cached))
    {
        cached = db;
        gain = juce::Decibels::decibelsToGain(db, MixConfigs::volumeMinDb);
    }

    return gain;
}

void MixerEngine::applyWidth(double& left, double& right, const double width) noexcept
{
    if (juce::exactlyEqual(width, 1.0))
        return;

    const double mid = 0.5 * (left + right);
    const double side = 0.5 * (left - right) * width;

    left = mid + side;
    right = mid - side;
}

void MixerEngine::finishVoice(const int voice, const int numSamples) noexcept
{
    int voiceChannels = 0;

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
    {
        if ((slotsInUse & (1 << slot)) == 0)
            continue;

        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
        {
            const float level = sendLevels[(size_t) slot][(size_t) channel].valueFor(voice);

            if (juce::exactlyEqual(level, 0.0f) || ! sounding[(size_t) channel])
                continue;

            // A ratio rather than `sample * level / 100`, so a full send multiplies by exactly one and
            // the signal stays bit-identical through it.
            const double gain = (double) level / 100.0;
            auto& target = voiceChannel[(size_t) channel];

            if ((voiceChannels & (1 << channel)) == 0)
            {
                std::fill_n(target.begin(), numSamples, 0.0);
                voiceChannels |= 1 << channel;
            }

            for (int s = 0; s < numSamples; ++s)
                target[(size_t) s] += slots[(size_t) slot][(size_t) s] * gain;
        }
    }

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        if ((voiceChannels & (1 << channel)) == 0)
            continue;

        if ((channelsInUse & (1 << channel)) == 0)
        {
            std::fill_n(channelLeft[(size_t) channel].begin(), numSamples, 0.0);
            std::fill_n(channelRight[(size_t) channel].begin(), numSamples, 0.0);
            channelsInUse |= 1 << channel;
        }

        const double gain = (double) gainFor(voice, channel);
        const double width = (double) channelWidth[(size_t) channel].valueFor(voice) / 100.0;
        const auto [panLeft, panRight] = balanceGains(channelPan[(size_t) channel].valueFor(voice) / 100.0f);

        const auto* voiceSamples = voiceChannel[(size_t) channel].data();
        auto* leftOut = channelLeft[(size_t) channel].data();
        auto* rightOut = channelRight[(size_t) channel].data();

        // The neutral width as its own loop, since a mono voice at width 1 is the common case.
        if (juce::exactlyEqual(width, 1.0))
        {
            for (int s = 0; s < numSamples; ++s)
            {
                const double sample = voiceSamples[s] * gain;

                leftOut[s] += sample * (double) panLeft;
                rightOut[s] += sample * (double) panRight;
            }

            continue;
        }

        for (int s = 0; s < numSamples; ++s)
        {
            double left = voiceSamples[s] * gain;
            double right = left;

            applyWidth(left, right, width);

            leftOut[s] += left * (double) panLeft;
            rightOut[s] += right * (double) panRight;
        }
    }
}

float MixerEngine::takePeak(const int channel) noexcept
{
    return peaks[(size_t) channel].exchange(0.0f, std::memory_order_relaxed);
}

void MixerEngine::writeSegment(juce::AudioBuffer<float>& buses, const int offset, const int numSamples) noexcept
{
    jassert(buses.getNumChannels() >= 2 * Constants::outputBusCount);

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        if ((channelsInUse & (1 << channel)) == 0)
        {
            buses.clear(2 * channel, offset, numSamples);
            buses.clear(2 * channel + 1, offset, numSamples);
            continue;
        }

        auto* left = buses.getWritePointer(2 * channel, offset);
        auto* right = buses.getWritePointer(2 * channel + 1, offset);
        float peak = 0.0f;

        for (int s = 0; s < numSamples; ++s)
        {
            left[s] = (float) channelLeft[(size_t) channel][(size_t) s];
            right[s] = (float) channelRight[(size_t) channel][(size_t) s];
            peak = juce::jmax(peak, std::abs(left[s]), std::abs(right[s]));
        }

        if (peak > peaks[(size_t) channel].load(std::memory_order_relaxed))
            peaks[(size_t) channel].store(peak, std::memory_order_relaxed);
    }
}

bool MixerEngine::isCabled(const int generator) const noexcept
{
    return cables[(size_t) generator] != 0;
}
