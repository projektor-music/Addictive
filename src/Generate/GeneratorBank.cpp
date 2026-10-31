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
#include <cmath>

#include "Core/Parameters/MixConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"

//==============================================================================

namespace
{
    /** How far each unison copy's start phase turns from the last, in cycles: the golden ratio, deterministic for null tests. */
    constexpr float unisonRotationCycles = 0.618034f;
}

GeneratorBank::GeneratorBank(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router,
                             GeneratorRoster& rosterToUse)
    : pool(registry, domainState, router), roster(rosterToUse), mixer(domainState, router)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        engines[(size_t) generator] = std::make_unique<OvertoneEngine>(generator, pool, registry, domainState, router);

    pool.setListener(this);
}

void GeneratorBank::prepareToPlay(const double sampleRate, const int samplesPerBlock)
{
    pool.prepare(sampleRate, Constants::maxVoices);
    mixer.prepare(sampleRate);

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
    mixer.resetVoice(voice);

    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        if (! held[(size_t) generator])
            continue;

        engines[(size_t) generator]->releaseCopies(voice);
        engines[(size_t) generator]->startVoice(voice, velocity);
    }

    const auto cells = mixer.unisonCells(voice);

    if (cells == 0)
        return;

    for (int cell = 0; cell < MixConfigs::cellCount; ++cell)
    {
        if ((cells & ((juce::uint64) 1 << cell)) == 0)
            continue;

        for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
        {
            if (! held[(size_t) generator] || ! mixer.isCabledTo(generator, cell / Constants::matrixSlotCount))
                continue;

            for (int copy = 0; copy < mixer.unisonCount(voice, cell); ++copy)
                engines[(size_t) generator]->startCopy(voice, cell, copy, mixer.unisonDetuneSemitones(voice, cell, copy),
                                                       (float) copy * unisonRotationCycles);
        }
    }
}

void GeneratorBank::voiceRetired(const int voice)
{
    for (auto& engine : engines)
        engine->releaseCopies(voice);
}

int GeneratorBank::getCopiesRefusedThisBlock() const noexcept
{
    int refused = 0;

    for (const auto& engine : engines)
        refused += engine->getCopiesRefusedThisBlock();

    return refused;
}

void GeneratorBank::renderBases(const int voice, const int numSamples)
{
    for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
    {
        if (! held[(size_t) generator] || ! mixer.rendersBase(generator))
            continue;

        auto& engine = *engines[(size_t) generator];
        auto& sum = generatorSums[(size_t) generator];

        engine.renderVoice(voice, envelopeGains.data(), voiceScratch.data(), numSamples);
        engine.applyOutputStage(voiceScratch.data(), numSamples);

        for (int s = 0; s < numSamples; ++s)
            sum[(size_t) s] += voiceScratch[(size_t) s];

        mixer.addGenerator(generator, voiceScratch.data(), numSamples);
    }
}

void GeneratorBank::renderSlotsInOrder(const int voice, const int numSamples)
{
    // Which generators rendered unmodulated, and which rendered at all, this voice.
    int plainRenders = 0, advanced = 0, groupsRendered = 0;

    mixer.beginSlotWalk(numSamples);

    for (const int slot : mixer.slotOrder(voice))
    {
        if (const int group = mixer.slotGroup(voice, slot); group >= 0)
        {
            if ((groupsRendered & (1 << group)) == 0)
                renderGroup(voice, group, numSamples, advanced);

            groupsRendered |= 1 << group;
            continue;
        }

        const double* const offset = mixer.beginSlot(voice, slot, numSamples);

        if (mixer.slotIsHeard(slot))
        {
            for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
            {
                if (! held[(size_t) generator] || ! mixer.isCabledTo(generator, slot))
                    continue;

                auto& engine = *engines[(size_t) generator];
                auto& render = offset == nullptr ? baseRenders[(size_t) generator] : voiceScratch;
                const int bit = 1 << generator;

                // One render per distinct offset, and the unmodulated offset is shared by every slot.
                if (offset != nullptr || (plainRenders & bit) == 0)
                {
                    engine.renderVoice(voice, envelopeGains.data(), offset, render.data(), numSamples,
                                       (advanced & bit) == 0 ? 0 : numSamples);
                    engine.applyOutputStage(render.data(), numSamples);

                    if ((advanced & bit) == 0)
                        for (int s = 0; s < numSamples; ++s)
                            generatorSums[(size_t) generator][(size_t) s] += render[(size_t) s];

                    advanced |= bit;
                    plainRenders |= offset == nullptr ? bit : 0;
                }

                mixer.addToSlot(slot, render.data(), numSamples);
            }
        }

        mixer.finishSlot(voice, slot, numSamples);
    }
}

void GeneratorBank::renderGroup(const int voice, const int group, const int numSamples, int& advanced)
{
    int rendered = 0;

    for (int s = 0; s < numSamples; ++s)
    {
        int thisSample = 0;

        for (const int slot : mixer.slotOrder(voice))
        {
            if (mixer.slotGroup(voice, slot) != group)
                continue;

            const double* const offset = mixer.beginSlotSample(voice, slot, s);

            for (int generator = 0; mixer.slotIsHeard(slot) && generator < Constants::generatorSlotCount; ++generator)
            {
                if (! held[(size_t) generator] || ! mixer.isCabledTo(generator, slot))
                    continue;

                auto& engine = *engines[(size_t) generator];
                const int bit = 1 << generator;
                const int behind = (advanced & bit) != 0 ? numSamples - s : (thisSample & bit) != 0 ? 1 : 0;

                engine.renderVoice(voice, envelopeGains.data() + s, offset, voiceScratch.data(), 1, behind);
                engine.applyOutputStage(voiceScratch.data(), 1);

                if (((advanced | thisSample) & bit) == 0)
                    generatorSums[(size_t) generator][(size_t) s] += voiceScratch[0];

                thisSample |= bit;
                mixer.addToSlotSample(slot, s, voiceScratch[0]);
            }

            mixer.finishSlotSample(voice, slot, s);
        }

        rendered |= thisSample;
    }

    advanced |= rendered;
}

void GeneratorBank::renderCopies(const int voice, const int numSamples)
{
    const auto cells = mixer.unisonCells(voice);

    if (cells == 0)
        return;

    for (int cell = 0; cell < MixConfigs::cellCount; ++cell)
    {
        if ((cells & ((juce::uint64) 1 << cell)) == 0 || ! mixer.rendersCell(voice, cell))
            continue;

        for (int copy = 0; copy < mixer.unisonCount(voice, cell); ++copy)
        {
            mixer.beginCopy();

            for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
            {
                if (! held[(size_t) generator] || ! mixer.isCabledTo(generator, cell / Constants::matrixSlotCount))
                    continue;

                auto& engine = *engines[(size_t) generator];

                if (! engine.renderCopy(voice, cell, copy, envelopeGains.data(),
                                       mixer.slotOffset(cell / Constants::matrixSlotCount), voiceScratch.data(), numSamples))
                    continue;

                engine.applyOutputStage(voiceScratch.data(), numSamples);
                mixer.addCopy(voiceScratch.data(), numSamples);

                const double gain = (double) mixer.unisonCopyGain(voice, cell, copy);
                auto& sum = generatorSums[(size_t) generator];

                for (int s = 0; s < numSamples; ++s)
                    sum[(size_t) s] += voiceScratch[(size_t) s] * gain;
            }

            mixer.finishCopy(voice, cell, copy, numSamples);
        }
    }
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

void GeneratorBank::processBlock(juce::AudioBuffer<float>& buses, juce::MidiBuffer& midi)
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

    const int numSamples = buses.getNumSamples();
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
        renderSegment(buses, sample, length);

        if (ParameterConfigs::pitchUpdateStrategy == ParameterConfigs::PitchUpdateStrategy::Periodic)
            samplesSinceLastPeriodicRetune += length;

        samplesUntilNextChunk -= length;
        sample = segmentEnd;
    }
}

void GeneratorBank::renderSegment(juce::AudioBuffer<float>& buses, const int offset, const int numSamples)
{
    for (auto& sum : generatorSums)
        std::fill(sum.begin(), sum.begin() + numSamples, 0.0);

    mixer.beginSegment();

    for (int voice = 0; voice < pool.size(); ++voice)
    {
        if (! pool.voice(voice).isActive)
            continue;

        // Envelope first, so a voice that reaches Idle mid-segment is silent from that sample on.
        pool.stepEnvelope(voice, envelopeGains.data(), numSamples);

        mixer.beginVoice(voice, 440.0 * std::pow(2.0, (pool.voice(voice).pitch - 69.0) / 12.0));

        if (mixer.hasPhaseCells())
            renderSlotsInOrder(voice, numSamples);
        else
            renderBases(voice, numSamples);

        mixer.sendVoice(voice, numSamples);
        renderCopies(voice, numSamples);
        mixer.finishVoice(voice, numSamples);
    }

    mixer.writeSegment(buses, offset, numSamples);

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
