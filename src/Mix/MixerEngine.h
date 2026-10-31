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
#include <utility>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Util/Constants.h"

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

    /** Adds `generator`'s mono `samples` into every slot its cables name. */
    void addGenerator(int generator, const double* samples, int numSamples) noexcept;

    /** Sends the voice's slots through the cells into the channels. */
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

    /** Whether `generator` has any cable, so an uncabled generator's render can be skipped. */
    [[nodiscard]] bool isCabled(int generator) const noexcept;

private:
    using Segment = std::array<double, Constants::modulationChunkSamples>;

    /** A voice's level on a channel, from the strip's decibels, with one conversion kept per voice and channel. */
    [[nodiscard]] float gainFor(int voice, int channel) noexcept;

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

    // Which slots this voice and which channels this segment have written, so an empty one costs nothing.
    int slotsInUse = 0;
    int channelsInUse = 0;

    DomainStateRegistry::Handle cablesHandle;
    DomainStateRegistry& domainState;
    double sampleRate = 44100.0;
};
