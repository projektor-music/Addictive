/*
  ==============================================================================

    GeneratorBank.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <array>
#include <memory>

#include "Core/Analysis/AudioTap.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Util/Constants.h"

#include "Generate/GeneratorRoster.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "Generate/VoicePool.h"

#include "Modulation/ModulationRouter.h"

//==============================================================================
/**
    Every generator against one voice pool: dispatches MIDI, walks the chunk grid and renders per voice.

    prepare() is off the audio thread; processBlock() allocates nothing.
*/
class GeneratorBank : private VoicePool::Listener
{
public:
    /** All four references must outlive this. */
    GeneratorBank(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router, GeneratorRoster& roster);

    /** Prepares the pool and every engine, held or not, so adding a generator allocates nothing. */
    void prepareToPlay(double sampleRate, int samplesPerBlock);

    /** Overwrites `buffer` with the held generators' sum and consumes `midi`. */
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi);

    /** The pool every generator renders against. */
    [[nodiscard]] VoicePool& getPool() noexcept { return pool; }

    /** Generator `generator`'s output, 0-based; valid for as long as this bank is. */
    [[nodiscard]] const AudioTap& getOutputTap(int generator) const noexcept;

private:
    /** Starts `voice` on every held generator. */
    void voiceStarted(int voice, float velocity, int continueFromVoice) override;

    /** Retunes `voice` on every held generator. */
    void voiceMoved(int voice) override;

    /** Renders one segment; every held generator's sum lands in `generatorSums`. */
    void renderSegment(int numSamples);

    /** Latches which generators are held, wiping one newly held so a stale voice cannot sound on it. */
    void refreshHeld();

    VoicePool pool;
    std::array<std::unique_ptr<OvertoneEngine>, Constants::generatorSlotCount> engines;
    GeneratorRoster& roster;

    // Which generators this block renders, read once so a roster edit lands between blocks.
    std::array<bool, Constants::generatorSlotCount> held {};

    // Scratch for one segment.
    std::array<std::array<double, Constants::modulationChunkSamples>, Constants::generatorSlotCount> generatorSums {};
    std::array<double, Constants::modulationChunkSamples> voiceScratch {};
    std::array<float, Constants::modulationChunkSamples> envelopeGains {};
    std::array<float, Constants::modulationChunkSamples> tapScratch {};

    // Samples left before the next modulation chunk, carried ACROSS blocks rather than reset per block,
    // which anchors the grid to the render rather than to the host's buffer: resetting it would make a
    // 64-sample buffer advance modulation twice as often as a 128-sample one.
    int samplesUntilNextChunk = 0;
    int samplesSinceLastPeriodicRetune = 0;
};
