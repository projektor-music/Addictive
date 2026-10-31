/*
  ==============================================================================

    GeneratorBank.cpp
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "GeneratorBank.h"

#include <algorithm>

#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================

GeneratorBank::GeneratorBank(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router,
                             GeneratorRoster& rosterToUse)
    : pool(registry, domainState, router), roster(rosterToUse)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        engines[(size_t) generator] = std::make_unique<OvertoneEngine>(generator, pool, registry, domainState, router);

    pool.setListener(this);
}

void GeneratorBank::prepareToPlay(const double sampleRate, const int samplesPerBlock)
{
    pool.prepare(sampleRate, Constants::maxVoices);

    for (auto& engine : engines)
        engine->prepareToPlay(sampleRate, samplesPerBlock, Constants::maxVoices);

    // Zero rather than a full chunk, so the first sample of the first block advances the router
    // before anything reads it -- a render whose first chunk had never been resolved would start
    // every modulated value at its seed rather than at its modulated value.
    samplesUntilNextChunk = 0;
    held.fill(false);
}

const AudioTap& GeneratorBank::getOutputTap(const int generator) const noexcept
{
    return engines[(size_t) generator]->getOutputTap();
}

void GeneratorBank::voiceStarted(const int voice, const float velocity, int /*continueFromVoice*/)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        if (held[(size_t) generator])
            engines[(size_t) generator]->startVoice(voice, velocity);
}

void GeneratorBank::voiceMoved(const int voice)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        if (held[(size_t) generator])
            engines[(size_t) generator]->moveVoice(voice);
}

void GeneratorBank::refreshHeld()
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        const bool isHeld = roster.isHeldAudio(generator);

        if (isHeld && ! held[(size_t) generator])
            engines[(size_t) generator]->clear();

        held[(size_t) generator] = isHeld;
    }
}

void GeneratorBank::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    pool.beginBlock();
    refreshHeld();

    // Once per block, before any sample is rendered. Per-sample would put nine atomic loads and
    // two decibel conversions on the hot path for values that cannot change within a block anyway.
    pool.refreshEnvelopeSettings();

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        if (held[(size_t) generator])
            engines[(size_t) generator]->beginBlock();

    auto midiIterator = midi.cbegin();
    const auto midiEnd = midi.cend();

    const int numSamples = buffer.getNumSamples();
    int sample = 0;

    while (sample < numSamples)
    {
        // Before the MIDI dispatch, so a note-on lands on a chunk whose values are already current
        // rather than on the previous chunk's.
        if (samplesUntilNextChunk <= 0)
        {
            pool.advanceChunk(juce::jmin(Constants::modulationChunkSamples, numSamples - sample));
            samplesUntilNextChunk = Constants::modulationChunkSamples;
        }

        while (midiIterator != midiEnd && (*midiIterator).samplePosition == sample)
        {
            const auto currentMessage = (*midiIterator).getMessage();

            if (currentMessage.isNoteOn())
            {
                pool.noteOn(currentMessage.getNoteNumber(), currentMessage.getVelocity());
            }
            else if (currentMessage.isNoteOff())
            {
                pool.noteOff(currentMessage.getNoteNumber());
            }

            ++midiIterator;
        }

        const auto retuneHeld = [this]
        {
            for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
                if (held[(size_t) generator])
                    engines[(size_t) generator]->beginSegment();
        };

        switch (ParameterConfigs::pitchUpdateStrategy)
        {
            case ParameterConfigs::PitchUpdateStrategy::SampleAccurate:
                retuneHeld();
                break;

            case ParameterConfigs::PitchUpdateStrategy::Periodic:
                if (samplesSinceLastPeriodicRetune >= ParameterConfigs::pitchRetunePeriodSamples)
                {
                    samplesSinceLastPeriodicRetune = 0;
                    retuneHeld();
                }
                break;
        }

        // A segment ends wherever a tuning, gain or output-stage input could next move: the chunk
        // boundary, the next MIDI event, or the block end.
        int segmentEnd = juce::jmin(numSamples, sample + samplesUntilNextChunk);

        if (midiIterator != midiEnd && (*midiIterator).samplePosition > sample)
            segmentEnd = juce::jmin(segmentEnd, (*midiIterator).samplePosition);

        const int length = segmentEnd - sample;
        renderSegment(length);

        for (int i = 0; i < length; ++i)
        {
            double sum = 0.0;

            for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
                if (held[(size_t) generator])
                    sum += generatorSums[(size_t) generator][(size_t) i];

            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                buffer.setSample(channel, sample + i, (float) sum);
        }

        if (ParameterConfigs::pitchUpdateStrategy == ParameterConfigs::PitchUpdateStrategy::Periodic)
            samplesSinceLastPeriodicRetune += length;

        samplesUntilNextChunk -= length;
        sample = segmentEnd;
    }
}

void GeneratorBank::renderSegment(const int numSamples)
{
    for (auto& sum : generatorSums)
        std::fill(sum.begin(), sum.begin() + numSamples, 0.0);

    for (int voice = 0; voice < pool.size(); ++voice)
    {
        if (! pool.voice(voice).isActive)
            continue;

        // Envelope first, so a voice that reaches Idle mid-segment is silent from that sample on.
        pool.stepEnvelope(voice, envelopeGains.data(), numSamples);

        for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        {
            if (! held[(size_t) generator])
                continue;

            auto& engine = *engines[(size_t) generator];
            auto& sum = generatorSums[(size_t) generator];

            engine.renderVoice(voice, envelopeGains.data(), voiceScratch.data(), numSamples);
            engine.applyOutputStage(voiceScratch.data(), numSamples);

            for (int s = 0; s < numSamples; ++s)
                sum[(size_t) s] += voiceScratch[(size_t) s];
        }
    }

    // Each generator's tap carries its own sum, so a view reads that generator rather than the mix.
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        if (! held[(size_t) generator])
            continue;

        for (int s = 0; s < numSamples; ++s)
            tapScratch[(size_t) s] = (float) generatorSums[(size_t) generator][(size_t) s];

        engines[(size_t) generator]->publishTap(tapScratch.data(), numSamples);
    }
}
