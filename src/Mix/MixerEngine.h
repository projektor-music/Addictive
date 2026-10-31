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
    void writeSegment(juce::AudioBuffer<float>& buses, int offset, int numSamples) const noexcept;

    /** Whether `generator` has any cable, so an uncabled generator's render can be skipped. */
    [[nodiscard]] bool isCabled(int generator) const noexcept;

private:
    using Segment = std::array<double, Constants::modulationChunkSamples>;

    std::array<Segment, Constants::matrixSlotCount> slots {};
    std::array<Segment, Constants::outputBusCount> channelLeft {}, channelRight {};
    std::array<std::array<ModulatedRead, Constants::outputBusCount>, Constants::matrixSlotCount> sendLevels {};
    std::array<juce::uint8, Constants::generatorSlotCount> cables {};

    // Which slots this voice and which channels this segment have written, so an empty one costs nothing.
    int slotsInUse = 0;
    int channelsInUse = 0;

    DomainStateRegistry::Handle cablesHandle;
    DomainStateRegistry& domainState;
    double sampleRate = 44100.0;
};
