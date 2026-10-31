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
    : cablesHandle(domainStateReference.resolve(MixConfigs::generatorCablesID)),
      cellModesHandle(domainStateReference.resolve(MixConfigs::cellModeID)), domainState(domainStateReference)
{
    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
            sendLevels[(size_t) slot][(size_t) channel] = router.readFor(ModulationTargets::sendLevelTarget(slot, channel));

    for (int source = 0; source < Constants::matrixSlotCount; ++source)
        for (int destination = 0; destination < Constants::matrixSlotCount; ++destination)
            modAmounts[(size_t) source][(size_t) destination] = router.readFor(ModulationTargets::modAmountTarget(source, destination));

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

    modulatingCellCount = 0;

    for (int cell = 0; cell < MixConfigs::cellCount; ++cell)
    {
        const auto mode = (ModulationMode) std::lround(domainState.get(cellModesHandle, cell));

        if (mode != ModulationMode::AM && mode != ModulationMode::RM)
            continue;

        ringCells[(size_t) cell] = mode == ModulationMode::RM;
        modulatingCells[(size_t) modulatingCellCount++] = (juce::uint8) cell;
    }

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

void MixerEngine::resetVoice(const int voice) noexcept
{
    histories[(size_t) voice] = {};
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

double MixerEngine::modulatorFor(const LiveCell& cell, const int voice, const int s) const noexcept
{
    const auto& source = slots[(size_t) cell.source];
    const auto& history = histories[(size_t) voice][(size_t) cell.source];

    // `back` samples ago, from this segment or from what the last one left.
    const auto earlier = [&](const int back)
    {
        return s >= back ? source[(size_t) (s - back)] : history[(size_t) (back - s - 1)];
    };

    switch (cell.read)
    {
        case SourceRead::Previous:    return earlier(1);
        case SourceRead::SelfAverage: return 0.5 * (earlier(1) + earlier(2));
        case SourceRead::Current:     break;
    }

    return source[(size_t) s];
}

void MixerEngine::applyModulation(const int voice, const int numSamples) noexcept
{
    constexpr int slotCount = Constants::matrixSlotCount;

    MixerTopology::Edges edges {};
    std::array<double, MixConfigs::cellCount> depths;

    for (int index = 0; index < modulatingCellCount; ++index)
    {
        const int cell = modulatingCells[(size_t) index];
        const int source = cell / slotCount, destination = cell % slotCount;
        const float amount = modAmounts[(size_t) source][(size_t) destination].valueFor(voice);

        if (juce::exactlyEqual(amount, 0.0f))
            continue;

        edges[(size_t) source] = (juce::uint8) (edges[(size_t) source] | (1 << destination));
        depths[(size_t) cell] = (double) amount / 100.0;
    }

    auto& topology = topologies[(size_t) voice];

    if (edges != topology.edges)
    {
        topology.edges = edges;
        topology.result = MixerTopology::compute(edges);

        // Feedback that returns later starts from silence rather than from where it left off.
        if (edges == MixerTopology::Edges {})
            resetVoice(voice);
    }

    if (edges == MixerTopology::Edges {})
        return;

    std::array<LiveCell, MixConfigs::cellCount> live;
    int liveCount = 0;

    for (const int destination : topology.result.order)
    {
        for (int source = 0; source < slotCount; ++source)
        {
            if ((edges[(size_t) source] & (1 << destination)) == 0)
                continue;

            const int cell = source * slotCount + destination;
            const bool feedback = (topology.result.feedback[(size_t) source] & (1 << destination)) != 0;

            live[(size_t) liveCount++] = { depths[(size_t) cell], source, destination,
                                           source == destination ? SourceRead::SelfAverage
                                                                 : feedback ? SourceRead::Previous : SourceRead::Current,
                                           ringCells[(size_t) cell] };
        }
    }

    // A slot with no generators is a silent modulator, not whatever the last voice left there.
    for (int slot = 0; slot < slotCount; ++slot)
        if ((slotsInUse & (1 << slot)) == 0)
            std::fill_n(slots[(size_t) slot].begin(), numSamples, 0.0);

    for (int s = 0; s < numSamples; ++s)
    {
        for (int index = 0; index < liveCount; ++index)
        {
            const auto& cell = live[(size_t) index];
            const double modulator = juce::jlimit(-modulatorLimit, modulatorLimit, modulatorFor(cell, voice, s));
            auto& sample = slots[(size_t) cell.destination][(size_t) s];

            sample = cell.ring ? ringModulated(sample, modulator, cell.depth)
                               : amplitudeModulated(sample, modulator, cell.depth);
        }
    }

    auto& history = histories[(size_t) voice];

    for (int slot = 0; slot < slotCount; ++slot)
    {
        const auto& samples = slots[(size_t) slot];

        history[(size_t) slot] = { samples[(size_t) numSamples - 1],
                                   numSamples > 1 ? samples[(size_t) numSamples - 2] : history[(size_t) slot][0] };
    }
}

void MixerEngine::finishVoice(const int voice, const int numSamples) noexcept
{
    applyModulation(voice, numSamples);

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
