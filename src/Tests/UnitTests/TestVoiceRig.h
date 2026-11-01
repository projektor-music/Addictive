/*
  ==============================================================================

    TestVoiceRig.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <algorithm>
#include <array>

#include "Generate/Overtone/OvertoneEngine.h"
#include "Generate/VoicePool.h"

//==============================================================================
/** A voice pool and one engine with the processor's render loop, so an engine test drives one generator alone. */
class TestVoiceRig : private VoicePool::Listener
{
public:
    /** All three references must outlive this. */
    TestVoiceRig(ParameterRegistry& registry, DomainStateRegistry& domainState, ModulationRouter& router)
        : pool(registry, domainState, router), engine(0, pool, registry, domainState, router)
    {
        pool.setListener(this);
    }

    /** Prepares the pool and the engine, and restarts the chunk grid. */
    void prepareToPlay(const double sampleRate, const int samplesPerBlock, const int maxNotes)
    {
        pool.prepare(sampleRate, maxNotes);
        engine.prepareToPlay(sampleRate, samplesPerBlock, maxNotes);
        samplesUntilNextChunk = 0;
    }

    void noteOn(const int noteNumber, const float velocity) { pool.noteOn(noteNumber, velocity); }
    void noteOff(const int noteNumber) { pool.noteOff(noteNumber); }

    /** Silences every voice. */
    void clear()
    {
        pool.clear();
        engine.clear();
    }

    /** Overwrites `buffer` with the generator's output and consumes `midi`, as the processor's render does. */
    void render(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
    {
        pool.beginBlock();
        pool.refreshEnvelopeSettings();
        engine.beginBlock();

        auto iterator = midi.cbegin();
        const auto end = midi.cend();

        const int numSamples = buffer.getNumSamples();
        int sample = 0;

        while (sample < numSamples)
        {
            if (samplesUntilNextChunk <= 0)
            {
                pool.advanceChunk(juce::jmin(Constants::modulationChunkSamples, numSamples - sample));
                samplesUntilNextChunk = Constants::modulationChunkSamples;
            }

            while (iterator != end && (*iterator).samplePosition == sample)
            {
                const auto message = (*iterator).getMessage();

                if (message.isNoteOn())
                    pool.noteOn(message.getNoteNumber(), message.getVelocity());
                else if (message.isNoteOff())
                    pool.noteOff(message.getNoteNumber());

                ++iterator;
            }

            engine.beginSegment();

            int segmentEnd = juce::jmin(numSamples, sample + samplesUntilNextChunk);

            if (iterator != end && (*iterator).samplePosition > sample)
                segmentEnd = juce::jmin(segmentEnd, (*iterator).samplePosition);

            const int length = segmentEnd - sample;
            renderSegment(length);

            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                for (int i = 0; i < length; ++i)
                    buffer.setSample(channel, sample + i, (float) segmentOutput[(size_t) i]);

            samplesUntilNextChunk -= length;
            sample = segmentEnd;
        }

        if (buffer.getNumChannels() > 0 && buffer.getNumSamples() > 0)
            engine.publishTap(buffer.getReadPointer(0), buffer.getNumSamples());
    }

    [[nodiscard]] const AudioTap& getOutputTap() const noexcept { return engine.getOutputTap(); }
    [[nodiscard]] OvertoneEngine& getEngine() noexcept { return engine; }
    [[nodiscard]] AmpEnvelopeSource& getAmpEnvelopeSource() noexcept { return pool.getAmpEnvelopeSource(); }
    [[nodiscard]] int getStealCountThisBlock() const noexcept { return pool.getStealCountThisBlock(); }
    [[nodiscard]] const std::atomic<int>& getLastTriggeredNote() const noexcept { return pool.getLastTriggeredNote(); }

private:
    void voiceStarted(const int voice, const float velocity, int) override { engine.startVoice(voice, velocity); }
    void voiceMoved(const int voice) override { engine.moveVoice(voice); }

    void renderSegment(const int numSamples)
    {
        std::fill(segmentOutput.begin(), segmentOutput.begin() + numSamples, 0.0);

        for (int voice = 0; voice < pool.size(); ++voice)
        {
            if (! pool.voice(voice).isActive)
                continue;

            pool.stepEnvelope(voice, envelopeGains.data(), numSamples);
            engine.renderVoice(voice, envelopeGains.data(), voiceOutput.data(), numSamples);
            engine.applyOutputStage(voiceOutput.data(), numSamples);

            for (int s = 0; s < numSamples; ++s)
                segmentOutput[(size_t) s] += voiceOutput[(size_t) s];
        }
    }

    VoicePool pool;
    OvertoneEngine engine;

    int samplesUntilNextChunk = 0;

    std::array<double, Constants::modulationChunkSamples> segmentOutput {};
    std::array<double, Constants::modulationChunkSamples> voiceOutput {};
    std::array<float, Constants::modulationChunkSamples> envelopeGains {};
};
