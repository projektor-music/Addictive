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
#include "Tests/UnitTests/TestVoiceRig.h"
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
    is what refreshes the envelope settings that `renderSegment()` reads.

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
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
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
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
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
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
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
            // One push per block, not one per sample and not one per call to renderSegment(). A double
            // push would still produce a plausible trace -- the same audio at twice the speed --
            // which is exactly the kind of failure a picture cannot report.
            AddictiveAudioProcessor processor;
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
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
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            const int capacityBefore = engine.getOutputTap().getCapacityPerChannel();

            engine.prepareToPlay(96000.0, blockSize, Constants::maxVoices);

            expectWithinAbsoluteError(engine.getOutputTap().getSampleRate(), 96000.0, 1.0e-9);
            expectEquals(engine.getOutputTap().getCapacityPerChannel(), capacityBefore);
        }

        beginTest("the tap holds its authored duration at every supported rate");
        {
            // The property the capacity constant exists to guarantee, and the one a hand-authored
            // sample count would silently lose: whatever rate the host runs at, the ring must still
            // hold the longest window a view may draw PLUS the history a trigger searches back
            // through. A ring that came up one window short would not fail -- it would draw a
            // shorter trace than the menu said, which reads as a design choice.
            //
            // Driven through one engine re-prepared at each rate rather than one engine per rate,
            // because that is also the shape the guarantee has to survive: the ring is allocated
            // once, so a session that STARTS at 44.1 kHz and later switches to 192 kHz is relying
            // on the first allocation having been sized for the ceiling rather than for 44.1.
            AddictiveAudioProcessor processor;
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());

            const double required = Constants::analysisMaxWindowMilliseconds
                                    + Constants::analysisTriggerHeadroomMilliseconds;

            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            for (const double rate : { 44100.0, 48000.0, 88200.0, 96000.0, Constants::analysisMaxSampleRate })
            {
                engine.prepareToPlay(rate, blockSize, Constants::maxVoices);

                const AudioTap& tap = engine.getOutputTap();
                const double heldMilliseconds = tap.getCapacityPerChannel() * 1000.0 / tap.getSampleRate();

                expect(heldMilliseconds >= required,
                       "at " + juce::String(rate) + " Hz the tap holds only "
                           + juce::String(heldMilliseconds) + " ms of the " + juce::String(required)
                           + " ms it must");
            }
        }

        beginTest("the capacity ceiling is exactly the rate it is authored for");
        {
            // The other half: generous is free, but a ceiling that had drifted far above its own
            // arithmetic would mean the three durations no longer describe the ring, and the next
            // reader would trust them anyway. At the top rate the held duration should be the
            // authored one, not merely at least it.
            const double heldAtCeiling = Constants::analysisTapCapacitySamples * 1000.0
                                         / Constants::analysisMaxSampleRate;

            const double required = Constants::analysisMaxWindowMilliseconds
                                    + Constants::analysisTriggerHeadroomMilliseconds;

            // Within one sample: the constant is an int, so a duration that is not a whole number of
            // samples at the ceiling rate legitimately rounds.
            const double oneSample = 1000.0 / Constants::analysisMaxSampleRate;
            expect(heldAtCeiling - required < oneSample,
                   "the capacity is more than a sample above the duration it claims to be");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;

    /** Renders one block into `block`, sizing and clearing it first. `midi` is that block's input. */
    static void render(TestVoiceRig& engine, juce::AudioBuffer<float>& block, juce::MidiBuffer midi)
    {
        block.setSize(1, blockSize, false, false, true);
        block.clear();
        engine.render(block, midi);
    }

    /** Renders one block with a note-on at its first sample, so the output is not silence. */
    static void renderNote(TestVoiceRig& engine, juce::AudioBuffer<float>& block)
    {
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 1.0f), 0);

        render(engine, block, midi);
    }
};

static OvertoneEngineTapTests overtoneEngineTapTests;
