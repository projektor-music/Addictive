/*
  ==============================================================================

    MixerEngine.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <atomic>
#include <cmath>
#include <utility>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Util/Constants.h"

#include "Mix/MixerTopology.h"
#include "Modulation/ModulatedRead.h"
#include "Modulation/ModulationRouter.h"

//==============================================================================
/**
    The per-voice stage from generators to the stereo buses.

    prepare() is off the audio thread; the rest is audio thread and allocates nothing.
*/
class MixerEngine
{
public:
    /** Every reference must outlive this. */
    MixerEngine(DomainStateRegistry& domainState, ModulationRouter& router);

    /** Stores the sample rate. */
    void prepare(double sampleRate);

    /** Empties the channels and reads this segment's cables. */
    void beginSegment() noexcept;

    /** Empties the slots for a voice. */
    void beginVoice() noexcept;

    /** Zeroes what feedback edges remember of `voice`, as a note starts on it. */
    void resetVoice(int voice) noexcept;

    /** Adds `generator`'s mono `samples` into every slot its cables name. */
    void addGenerator(int generator, const double* samples, int numSamples) noexcept;

    /** Multiplies the voice's slots by their AM and RM cells, then sends them through the cells into the channels. */
    void finishVoice(int voice, int numSamples) noexcept;

    /** Writes the channels into `buses`, two channels per bus, from `offset`. */
    void writeSegment(juce::AudioBuffer<float>& buses, int offset, int numSamples) noexcept;

    /** Peak of channel `channel` since the last call; message thread. */
    [[nodiscard]] float takePeak(int channel) noexcept;

    /** The left and right gains of `pan`, -1..1: a balance law, exactly 1 at the centre. */
    [[nodiscard]] static std::pair<float, float> balanceGains(const float pan) noexcept
    {
        return { juce::jmin(1.0f, 1.0f - pan), juce::jmin(1.0f, 1.0f + pan) };
    }

    /** Applies `width`, 0..2, to a stereo pair in place, mid and side, exactly unchanged at 1. */
    static void applyWidth(double& left, double& right, double width) noexcept;

    /** Whether channel `channel` sounds, given its mute, its solo and whether any solo is on. */
    [[nodiscard]] static bool channelSounds(const bool muted, const bool soloed, const bool anySolo) noexcept
    {
        return ! muted && (soloed || ! anySolo);
    }

    /** The largest magnitude a modulator reaches a cell with, since a generator's sum is unnormalised. */
    static constexpr double modulatorLimit = 8.0;

    /** `destination` ring-modulated by `modulator` at `depth`, -1..1; a negative depth negates the modulator. */
    [[nodiscard]] static double ringModulated(const double destination, const double modulator, const double depth) noexcept
    {
        return destination * ((1.0 - std::abs(depth)) + depth * modulator);
    }

    /** `destination` amplitude-modulated by `modulator` at `depth`, -1..1; a negative depth negates the modulator. */
    [[nodiscard]] static double amplitudeModulated(const double destination, const double modulator, const double depth) noexcept
    {
        const double amount = std::abs(depth);

        return destination * ((1.0 - amount) + 0.5 * amount + 0.5 * depth * modulator);
    }

    /** Whether `generator` has any cable, so an uncabled generator's render can be skipped. */
    [[nodiscard]] bool isCabled(int generator) const noexcept;

private:
    using Segment = std::array<double, Constants::modulationChunkSamples>;

    /** Where a modulation cell's source sample comes from. */
    enum class SourceRead : juce::uint8 { Current, Previous, SelfAverage };

    /** One live AM or RM cell, as the sample walk reads it. */
    struct LiveCell
    {
        double depth = 0.0;
        int source = 0, destination = 0;
        SourceRead read = SourceRead::Current;
        bool ring = false;
    };

    /** The topology a voice last ran, kept so it recomputes only when its live edges change. */
    struct VoiceTopology
    {
        MixerTopology::Edges edges {};
        MixerTopology::Result result;
    };

    /** A slot's last two samples at the end of a segment, the latest first. */
    using SlotHistory = std::array<double, 2>;

    /** A voice's level on a channel, from the strip's decibels, with one conversion kept per voice and channel. */
    [[nodiscard]] float gainFor(int voice, int channel) noexcept;

    /** The source sample `cell` reads at sample `s`. */
    [[nodiscard]] double modulatorFor(const LiveCell& cell, int voice, int s) const noexcept;

    /** Walks the voice's slots in topological order, multiplying each by its live AM and RM cells. */
    void applyModulation(int voice, int numSamples) noexcept;

    std::array<Segment, Constants::matrixSlotCount> slots {};
    std::array<Segment, Constants::outputBusCount> channelLeft {}, channelRight {};
    std::array<std::array<ModulatedRead, Constants::outputBusCount>, Constants::matrixSlotCount> sendLevels {};
    std::array<ModulatedRead, Constants::outputBusCount> channelVolume {}, channelPan {}, channelWidth {}, channelMute {}, channelSolo {};
    std::array<Segment, Constants::outputBusCount> voiceChannel {};
    std::array<std::array<float, Constants::outputBusCount>, Constants::maxVoices> gainDb {};
    std::array<std::array<float, Constants::outputBusCount>, Constants::maxVoices> gainValue {};
    std::array<bool, Constants::outputBusCount> sounding {};
    std::array<std::atomic<float>, Constants::outputBusCount> peaks {};
    std::array<juce::uint8, Constants::generatorSlotCount> cables {};
    std::array<std::array<ModulatedRead, Constants::matrixSlotCount>, Constants::matrixSlotCount> modAmounts {};
    std::array<juce::uint8, Constants::matrixSlotCount * Constants::matrixSlotCount> modulatingCells {};
    std::array<bool, Constants::matrixSlotCount * Constants::matrixSlotCount> ringCells {};
    std::array<VoiceTopology, Constants::maxVoices> topologies {};
    std::array<std::array<SlotHistory, Constants::matrixSlotCount>, Constants::maxVoices> histories {};

    // Which slots this voice and which channels this segment have written, so an empty one costs nothing.
    int slotsInUse = 0;
    int channelsInUse = 0;
    int modulatingCellCount = 0;

    DomainStateRegistry::Handle cablesHandle, cellModesHandle;
    DomainStateRegistry& domainState;
    double sampleRate = 44100.0;
};
