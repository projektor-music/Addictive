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

namespace
{
    /** Random spacing's seed, fixed so a null test renders the same copies every run. */
    constexpr juce::int64 unisonRandomSeed = 0x5EED0;
}

MixerEngine::MixerEngine(DomainStateRegistry& domainStateReference, ModulationRouter& router)
    : cablesHandle(domainStateReference.resolve(MixConfigs::generatorCablesID)),
      cellModesHandle(domainStateReference.resolve(MixConfigs::cellModeID)),
      unison((size_t) Constants::maxVoices), unisonHandle(domainStateReference.resolve(MixConfigs::unisonID)),
      unisonStyleHandle(domainStateReference.resolve(MixConfigs::unisonStyleID)),
      unisonSpacingHandle(domainStateReference.resolve(MixConfigs::unisonSpacingID)),
      unisonRangeHandle(domainStateReference.resolve(MixConfigs::unisonRangeID)),
      domainState(domainStateReference)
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
    unisonRandom.setSeed(unisonRandomSeed);
}

void MixerEngine::beginSegment() noexcept
{
    channelsInUse = 0;

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        cables[(size_t) generator] = (juce::uint8) std::lround(domainState.get(cablesHandle, generator));

    for (int cell = 0; cell < MixConfigs::cellCount; ++cell)
        cellModes[(size_t) cell] = MixConfigs::runningMode(cell, (ModulationMode) std::lround(domainState.get(cellModesHandle, cell)));

    bool anySolo = false;

    for (const auto& solo : channelSolo)
        anySolo = anySolo || solo.valueFor(ModulationRouter::voicelessIndex) >= 0.5f;

    for (size_t channel = 0; channel < sounding.size(); ++channel)
        sounding[channel] = channelSounds(channelMute[channel].valueFor(ModulationRouter::voicelessIndex) >= 0.5f,
                                          channelSolo[channel].valueFor(ModulationRouter::voicelessIndex) >= 0.5f, anySolo);
}

void MixerEngine::beginVoice(const int voice, const double fundamentalHz) noexcept
{
    slotsInUse = 0;
    offsetSlots = 0;
    voiceFundamentalHz = fundamentalHz;
    voiceChannels = 0;
    voiceCopyChannels = 0;
    resolveCells(voice);
}

void MixerEngine::beginSlotWalk(const int numSamples) noexcept
{
    for (auto& slot : slots)
        std::fill_n(slot.begin(), numSamples, 0.0);
}

double MixerEngine::phaseOffsetAt(const int voice, const int slot, const int s, bool& found) noexcept
{
    auto& integral = fmIntegrals[(size_t) voice][(size_t) slot];
    double sum = 0.0;

    for (int index = 0; index < phaseCount; ++index)
    {
        const auto& cell = phaseCells[(size_t) index];

        if (cell.destination != slot)
            continue;

        const double modulator = juce::jlimit(-modulatorLimit, modulatorLimit, modulatorFor(cell, voice, s));

        found = true;

        if (cell.mode == ModulationMode::PM && cell.source == cell.destination)
            sum += feedbackOffsetCycles(modulator, cell.depth);
        else if (cell.mode == ModulationMode::PM)
            sum += pmOffsetCycles(modulator, cell.depth);
        else
            integral += fmAdvanceCycles(modulator, cell.depth, voiceFundamentalHz, sampleRate);
    }

    return sum + integral;
}

const double* MixerEngine::beginSlot(const int voice, const int slot, const int numSamples) noexcept
{
    auto& offset = slotOffsets[(size_t) slot];

    for (int s = 0; s < numSamples; ++s)
    {
        bool found = false;

        offset[(size_t) s] = phaseOffsetAt(voice, slot, s, found);

        if (! found)
            return nullptr;
    }

    offsetSlots |= 1 << slot;

    return offset.data();
}

const double* MixerEngine::beginSlotSample(const int voice, const int slot, const int s) noexcept
{
    bool found = false;
    auto& offset = slotOffsets[(size_t) slot][(size_t) s];

    offset = phaseOffsetAt(voice, slot, s, found);
    offsetSlots |= 1 << slot;

    return &offset;
}

void MixerEngine::addToSlotSample(const int slot, const int s, const double sample) noexcept
{
    slots[(size_t) slot][(size_t) s] += sample;
    slotsInUse |= 1 << slot;
}

void MixerEngine::finishSlotSample(const int voice, const int slot, const int s) noexcept
{
    for (int index = 0; index < liveCount; ++index)
        if (const auto& cell = live[(size_t) index]; cell.destination == slot)
            slots[(size_t) slot][(size_t) s] = modulated(cell, slots[(size_t) slot][(size_t) s], voice, s);
}

void MixerEngine::addToSlot(const int slot, const double* samples, const int numSamples) noexcept
{
    auto& target = slots[(size_t) slot];

    slotsInUse |= 1 << slot;

    for (int s = 0; s < numSamples; ++s)
        target[(size_t) s] += samples[s];
}

void MixerEngine::finishSlot(const int voice, const int slot, const int numSamples) noexcept
{
    for (int index = 0; index < liveCount; ++index)
    {
        const auto& cell = live[(size_t) index];

        if (cell.destination != slot)
            continue;

        for (int s = 0; s < numSamples; ++s)
            slots[(size_t) slot][(size_t) s] = modulated(cell, slots[(size_t) slot][(size_t) s], voice, s);
    }
}

double MixerEngine::modulated(const LiveCell& cell, const double sample, const int voice, const int s) const noexcept
{
    const double modulator = juce::jlimit(-modulatorLimit, modulatorLimit, modulatorFor(cell, voice, s));

    return cell.mode == ModulationMode::RM ? ringModulated(sample, modulator, cell.depth)
                                           : amplitudeModulated(sample, modulator, cell.depth);
}

float MixerEngine::unisonPosition(const int index, const int count) noexcept
{
    return count > 1 ? -1.0f + 2.0f * (float) index / (float) (count - 1) : 0.0f;
}

float MixerEngine::unisonDetunePlace(const int index, const int count, const UnisonSpacing spacing, const float draw) noexcept
{
    const float position = unisonPosition(index, count);

    // The curves Serum 2 measured: its Exp is the square and its Inv the quarter sine.
    switch (spacing)
    {
        case UnisonSpacing::Exponential:        return position * std::abs(position);
        case UnisonSpacing::InverseExponential: return std::sin(position * juce::MathConstants<float>::halfPi);
        case UnisonSpacing::Random:             return count % 2 == 1 && index == count / 2 ? 0.0f : draw * 2.0f - 1.0f;
        case UnisonSpacing::Linear:
        default:                                return position;
    }
}

float MixerEngine::unisonSide(const int index, const int count) noexcept
{
    const int mirrored = count - 1 - index;

    if (index == mirrored)
        return 0.0f;

    // Counted from the nearer edge, so the pair at each distance splits across the two sides.
    const int fromEdge = juce::jmin(index, mirrored);
    const float flatSide = fromEdge % 2 == 0 ? 1.0f : -1.0f;

    return index < mirrored ? flatSide : -flatSide;
}

float MixerEngine::unisonGain(const int index, const int count, const float blendPercent, const UnisonStyle style) noexcept
{
    const float blend = blendPercent / 100.0f;

    const auto weight = [count, blend, style](const int copy)
    {
        if (style == UnisonStyle::Tight)
            return count > 2 ? 1.0f - blend * std::abs(unisonPosition(copy, count)) : 1.0f;

        const bool middle = copy == count / 2 || (count % 2 == 0 && copy == count / 2 - 1);
        return middle ? 1.0f : blend;
    };

    float power = 0.0f;

    for (int copy = 0; copy < count; ++copy)
        power += juce::square(weight(copy));

    return weight(index) / std::sqrt(power);
}

std::pair<float, float> MixerEngine::unisonPanGains(const float pan) noexcept
{
    const float angle = (1.0f + pan) * juce::MathConstants<float>::pi * 0.25f;

    return { juce::MathConstants<float>::sqrt2 * std::cos(angle), juce::MathConstants<float>::sqrt2 * std::sin(angle) };
}

bool MixerEngine::isCabledTo(const int generator, const int slot) const noexcept
{
    return (std::lround(domainState.get(cablesHandle, generator)) & (1 << slot)) != 0;
}

bool MixerEngine::rendersCell(const int voice, const int cell) const noexcept
{
    const int slot = cell / Constants::matrixSlotCount, channel = cell % Constants::matrixSlotCount;

    return sounding[(size_t) channel] && ! juce::exactlyEqual(sendLevels[(size_t) slot][(size_t) channel].valueFor(voice), 0.0f);
}

void MixerEngine::beginCopy() noexcept
{
    copyInUse = false;
}

void MixerEngine::addCopy(const double* samples, const int numSamples) noexcept
{
    if (! copyInUse)
    {
        std::copy_n(samples, numSamples, copySum.begin());
        copyInUse = true;
        return;
    }

    for (int s = 0; s < numSamples; ++s)
        copySum[(size_t) s] += samples[s];
}

void MixerEngine::finishCopy(const int voice, const int cell, const int copy, const int numSamples) noexcept
{
    if (! copyInUse)
        return;

    const int slot = cell / Constants::matrixSlotCount, channel = cell % Constants::matrixSlotCount;

    // The same walk as the base render's, with every modulator read from that render.
    for (int index = 0; index < liveCount; ++index)
    {
        const auto& liveCell = live[(size_t) index];

        if (liveCell.destination != slot)
            continue;

        for (int s = 0; s < numSamples; ++s)
            copySum[(size_t) s] = modulated(liveCell, copySum[(size_t) s], voice, s);
    }

    auto& left = copyLeft[(size_t) channel];
    auto& right = copyRight[(size_t) channel];

    if ((voiceCopyChannels & (1 << channel)) == 0)
    {
        std::fill_n(left.begin(), numSamples, 0.0);
        std::fill_n(right.begin(), numSamples, 0.0);
        voiceCopyChannels |= 1 << channel;
    }

    const auto& place = unison[(size_t) voice].copies[(size_t) cell][(size_t) copy];
    const double gain = (double) place.gain * (double) sendLevels[(size_t) slot][(size_t) channel].valueFor(voice) / 100.0;

    for (int s = 0; s < numSamples; ++s)
    {
        const double sample = copySum[(size_t) s] * gain;

        left[(size_t) s] += sample * (double) place.panLeft;
        right[(size_t) s] += sample * (double) place.panRight;
    }
}

void MixerEngine::resetVoice(const int voice) noexcept
{
    histories[(size_t) voice] = {};
    fmIntegrals[(size_t) voice] = {};

    auto& latched = unison[(size_t) voice];
    latched.cells = 0;

    for (int cell = 0; cell < MixConfigs::cellCount; ++cell)
    {
        const int count = juce::jlimit(1, Constants::maxUnisonCount,
                                       (int) std::lround(domainState.get(unisonHandle, cell, MixConfigs::unisonCountLane)));

        latched.counts[(size_t) cell] = (juce::uint8) count;

        if (count == 1)
            continue;

        latched.cells |= (juce::uint64) 1 << cell;

        const float detune = domainState.get(unisonHandle, cell, MixConfigs::unisonDetuneLane);
        const float range = domainState.get(unisonRangeHandle, cell);
        const float blend = domainState.get(unisonHandle, cell, MixConfigs::unisonBlendLane);
        const float spread = domainState.get(unisonHandle, cell, MixConfigs::unisonSpreadLane);
        const auto style = (UnisonStyle) std::lround(domainState.get(unisonStyleHandle, cell));
        const auto spacing = (UnisonSpacing) std::lround(domainState.get(unisonSpacingHandle, cell));

        for (int copy = 0; copy < count; ++copy)
        {
            // Drawn only under Random, so another spacing leaves the sequence where it was.
            const float draw = spacing == UnisonSpacing::Random ? unisonRandom.nextFloat() : 0.0f;
            const float place = unisonDetunePlace(copy, count, spacing, draw);

            // Tight keeps its original stereo: flat on the left to sharp on the right, on the balance law.
            const auto [panLeft, panRight] = style == UnisonStyle::Tight
                                                 ? balanceGains(unisonPosition(copy, count) * spread / 100.0f)
                                                 : unisonPanGains(unisonSide(copy, count) * spread / 100.0f);

            latched.copies[(size_t) cell][(size_t) copy] = { (double) place * (double) detune / 100.0 * (double) range,
                                                             unisonGain(copy, count, blend, style), panLeft, panRight };
        }
    }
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

void MixerEngine::resolveCells(const int voice) noexcept
{
    constexpr int slotCount = Constants::matrixSlotCount;

    MixerTopology::Edges edges {};
    std::array<double, MixConfigs::cellCount> depths;

    for (int cell = 0; cell < MixConfigs::cellCount; ++cell)
    {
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
            histories[(size_t) voice] = {};
    }

    const auto cells = unison[(size_t) voice].cells;
    baseSlots = 0xff;

    if (cells != 0)
    {
        for (int slot = 0; slot < slotCount; ++slot)
        {
            const int unisonChannels = (int) ((cells >> (slot * slotCount)) & 0xff);

            if (unisonChannels == 0 || edges[(size_t) slot] != 0)
                continue;

            bool heard = false;

            for (int channel = 0; channel < Constants::outputBusCount; ++channel)
                heard = heard || ((unisonChannels & (1 << channel)) == 0
                                  && ! juce::exactlyEqual(sendLevels[(size_t) slot][(size_t) channel].valueFor(voice), 0.0f));

            if (! heard)
                baseSlots &= ~(1 << slot);
        }
    }

    liveCount = 0;
    phaseCount = 0;

    if (edges == MixerTopology::Edges {})
        return;

    for (const int destination : topology.result.order)
    {
        for (int source = 0; source < slotCount; ++source)
        {
            if ((edges[(size_t) source] & (1 << destination)) == 0)
                continue;

            const int cell = source * slotCount + destination;
            const bool feedback = (topology.result.feedback[(size_t) source] & (1 << destination)) != 0;

            const auto read = source == destination ? SourceRead::SelfAverage
                                                    : feedback ? SourceRead::Previous : SourceRead::Current;

            const LiveCell resolved { depths[(size_t) cell], source, destination, read, cellModes[(size_t) cell] };

            if (resolved.mode == ModulationMode::AM || resolved.mode == ModulationMode::RM)
                live[(size_t) liveCount++] = resolved;
            else
                phaseCells[(size_t) phaseCount++] = resolved;
        }
    }

}

void MixerEngine::applyModulation(const int voice, const int numSamples) noexcept
{
    constexpr int slotCount = Constants::matrixSlotCount;

    if (liveCount == 0 || phaseCount > 0)
        return;

    // A slot with no generators is a silent modulator, not whatever the last voice left there.
    for (int slot = 0; slot < slotCount; ++slot)
        if ((slotsInUse & (1 << slot)) == 0)
            std::fill_n(slots[(size_t) slot].begin(), numSamples, 0.0);

    for (int s = 0; s < numSamples; ++s)
    {
        for (int index = 0; index < liveCount; ++index)
        {
            const auto& cell = live[(size_t) index];
            auto& sample = slots[(size_t) cell.destination][(size_t) s];

            sample = modulated(cell, sample, voice, s);
        }
    }
}

void MixerEngine::sendVoice(const int voice, const int numSamples) noexcept
{
    applyModulation(voice, numSamples);

    const auto cells = unison[(size_t) voice].cells;

    for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
    {
        if ((slotsInUse & (1 << slot)) == 0)
            continue;

        for (int channel = 0; channel < Constants::outputBusCount; ++channel)
        {
            const float level = sendLevels[(size_t) slot][(size_t) channel].valueFor(voice);

            if (juce::exactlyEqual(level, 0.0f) || ! sounding[(size_t) channel]
                || (cells & ((juce::uint64) 1 << (slot * Constants::matrixSlotCount + channel))) != 0)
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
}

void MixerEngine::finishVoice(const int voice, const int numSamples) noexcept
{
    // After the copies, so a feedback edge read them from where the last segment ended.
    if (liveCount > 0 || phaseCount > 0)
    {
        auto& history = histories[(size_t) voice];

        for (int slot = 0; slot < Constants::matrixSlotCount; ++slot)
        {
            const auto& samples = slots[(size_t) slot];

            history[(size_t) slot] = { samples[(size_t) numSamples - 1],
                                       numSamples > 1 ? samples[(size_t) numSamples - 2] : history[(size_t) slot][0] };
        }
    }

    for (int channel = 0; channel < Constants::outputBusCount; ++channel)
    {
        const bool hasSends = (voiceChannels & (1 << channel)) != 0;
        const bool hasCopies = (voiceCopyChannels & (1 << channel)) != 0;

        if (! hasSends && ! hasCopies)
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
        if (juce::exactlyEqual(width, 1.0) && ! hasCopies)
        {
            for (int s = 0; s < numSamples; ++s)
            {
                const double sample = voiceSamples[s] * gain;

                leftOut[s] += sample * (double) panLeft;
                rightOut[s] += sample * (double) panRight;
            }

            continue;
        }

        if (! hasSends)
            std::fill_n(voiceChannel[(size_t) channel].begin(), numSamples, 0.0);

        if (! hasCopies)
        {
            std::fill_n(copyLeft[(size_t) channel].begin(), numSamples, 0.0);
            std::fill_n(copyRight[(size_t) channel].begin(), numSamples, 0.0);
        }

        for (int s = 0; s < numSamples; ++s)
        {
            double left = (voiceSamples[s] + copyLeft[(size_t) channel][(size_t) s]) * gain;
            double right = (voiceSamples[s] + copyRight[(size_t) channel][(size_t) s]) * gain;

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
