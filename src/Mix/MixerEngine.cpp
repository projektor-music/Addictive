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

#include "Core/Parameters/MixConfigs.h"
#include "Modulation/ModulationTargets.h"

//==============================================================================

MixerEngine::MixerEngine(DomainStateRegistry& domainStateReference, ModulationRouter& router)
    : cablesHandle(domainStateReference.resolve(MixConfigs::generatorCablesID)), domainState(domainStateReference)
{
    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
            sendLevels[(size_t) slot][(size_t) channel] = router.readFor(ModulationTargets::sendLevelTarget(slot, channel));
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

void MixerEngine::finishVoice(const int voice, const int numSamples) noexcept
{
    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
    {
        if ((slotsInUse & (1 << slot)) == 0)
            continue;

        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
        {
            const float level = sendLevels[(size_t) slot][(size_t) channel].valueFor(voice);

            if (juce::exactlyEqual(level, 0.0f))
                continue;

            // A ratio rather than `sample * level / 100`, so a full send multiplies by exactly one and
            // the signal stays bit-identical through it.
            const double gain = (double) level / 100.0;

            if ((channelsInUse & (1 << channel)) == 0)
            {
                std::fill_n(channelLeft[(size_t) channel].begin(), numSamples, 0.0);
                std::fill_n(channelRight[(size_t) channel].begin(), numSamples, 0.0);
                channelsInUse |= 1 << channel;
            }

            for (int s = 0; s < numSamples; ++s)
            {
                const double sent = slots[(size_t) slot][(size_t) s] * gain;

                channelLeft[(size_t) channel][(size_t) s] += sent;
                channelRight[(size_t) channel][(size_t) s] += sent;
            }
        }
    }
}

void MixerEngine::writeSegment(juce::AudioBuffer<float>& buses, const int offset, const int numSamples) const noexcept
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

        for (int s = 0; s < numSamples; ++s)
        {
            left[s] = (float) channelLeft[(size_t) channel][(size_t) s];
            right[s] = (float) channelRight[(size_t) channel][(size_t) s];
        }
    }
}

bool MixerEngine::isCabled(const int generator) const noexcept
{
    return cables[(size_t) generator] != 0;
}
