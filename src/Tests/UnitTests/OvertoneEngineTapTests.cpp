/*
  ==============================================================================

    OvertoneEngineTapTests.cpp
    Created: 29 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <vector>

#include "Core/Analysis/AudioTap.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Holds the engine to actually publishing what it rendered, and to publishing it once.

    `AudioTapTests` proves the ring is correct in isolation; this proves the wire between the
    engine and it exists and carries the right samples. The two are worth separating because a
    tap that is never pushed to, or pushed to from the wrong buffer, behaves exactly like a
    correct tap over a silent instrument -- a flat trace, which is also what an un-played
    instrument legitimately looks like. Nothing about the picture would say which it was.

    Everything is driven through `processBlock()` with a constructed `juce::MidiBuffer`, the same
    way the voice tests are and for the same reason: it is the path a host actually takes, and it
    is what refreshes the envelope settings that `readSample()` reads.

    The comparison is against the rendered buffer itself rather than against an expected waveform.
    What the engine should sound like is not this file's question -- the null tests own that -- so
    asserting sample-for-sample equality with what the buffer received keeps this test about the
    wire and immune to any legitimate change in the sound.

    **The allocate-once case pins a decision, not an implementation detail.** A second
    `prepareToPlay()` must republish the sample rate without resizing the ring, because a view's
    timer can be inside a read while the host reconfigures the transport on another thread, and a
    reallocation would free the memory it is reading. Nothing else in the suite would notice that
    changing.

    Not covered: pushing from a real audio thread, and anything about how a view turns these
    samples into a picture.
*/
class OvertoneEngineTapTests : public juce::UnitTest
{
public:
    OvertoneEngineTapTests() : juce::UnitTest("OvertoneEngine tap", "Generate") {}

    void runTest() override
    {
        beginTest("prepareToPlay publishes the tap's shape and rate");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            const AudioTap& tap = engine.getOutputTap();

            // One channel, not the buffer's channel count: the engine is mono by construction and
            // duplicates one value across every channel, so a second row would store the same
            // numbers twice and halve nothing.
            expectEquals(tap.getNumChannels(), 1);
            expectEquals(tap.getCapacityPerChannel(), Constants::analysisTapCapacitySamples);
            expectWithinAbsoluteError(tap.getSampleRate(), sampleRate, 1.0e-9);
        }

        beginTest("a prepared but unplayed engine publishes silence");
        {
            // The state the plugin opens in. It has to be silence rather than uninitialised memory,
            // because a view drawing before the first block is a normal thing to happen and a flat
            // line is the correct picture of it.
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            std::vector<float> window((size_t) blockSize, 1.0f);
            expect(engine.getOutputTap().readLatestMono(window.data(), blockSize),
                   "a prepared tap should be readable before any audio has run");

            for (const float sample : window)
                expectEquals(sample, 0.0f);
        }

        beginTest("a rendered block reaches the tap unchanged");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            juce::AudioBuffer<float> block;
            renderNote(engine, block);

            // Rendered non-silent on purpose: every assertion below would also pass over a tap that
            // is never pushed to, if the block it was compared against were silent too.
            expect(block.getMagnitude(0, blockSize) > 0.0f, "the rendered block should not be silent");

            std::vector<float> window((size_t) blockSize, 0.0f);
            expect(engine.getOutputTap().readLatestMono(window.data(), blockSize),
                   "the tap should be readable after a block");

            const float* rendered = block.getReadPointer(0);

            for (int sample = 0; sample < blockSize; ++sample)
                expectEquals(window[(size_t) sample], rendered[sample]);
        }

        beginTest("successive blocks accumulate in order");
        {
            // One push per block, not one per sample and not one per call to readSample(). A double
            // push would still produce a plausible trace -- the same audio at twice the speed --
            // which is exactly the kind of failure a picture cannot report.
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            juce::AudioBuffer<float> first;
            renderNote(engine, first);

            juce::AudioBuffer<float> second;
            render(engine, second, {});

            std::vector<float> window((size_t) (blockSize * 2), 0.0f);
            expect(engine.getOutputTap().readLatestMono(window.data(), blockSize * 2),
                   "a two-block window should be readable");

            for (int sample = 0; sample < blockSize; ++sample)
            {
                expectEquals(window[(size_t) sample], first.getReadPointer(0)[sample]);
                expectEquals(window[(size_t) (blockSize + sample)], second.getReadPointer(0)[sample]);
            }
        }

        beginTest("a second prepareToPlay republishes the rate without resizing the ring");
        {
            AddictiveAudioProcessor processor;
            OvertoneEngine engine(processor.getParameterRegistry(), processor.getDomainStateRegistry());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            const int capacityBefore = engine.getOutputTap().getCapacityPerChannel();

            engine.prepareToPlay(96000.0, blockSize, Constants::maxVoices);

            expectWithinAbsoluteError(engine.getOutputTap().getSampleRate(), 96000.0, 1.0e-9);
            expectEquals(engine.getOutputTap().getCapacityPerChannel(), capacityBefore);
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    /** Renders one block into `block`, sizing and clearing it first. `midi` is that block's input. */
    static void render(OvertoneEngine& engine, juce::AudioBuffer<float>& block, juce::MidiBuffer midi)
    {
        block.setSize(1, blockSize, false, false, true);
        block.clear();
        engine.processBlock(block, midi);
    }

    /** Renders one block with a note-on at its first sample, so the output is not silence. */
    static void renderNote(OvertoneEngine& engine, juce::AudioBuffer<float>& block)
    {
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);

        render(engine, block, midi);
    }
};

static OvertoneEngineTapTests overtoneEngineTapTests;
