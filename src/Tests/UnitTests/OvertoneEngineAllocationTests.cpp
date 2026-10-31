/*
  ==============================================================================

    OvertoneEngineAllocationTests.cpp
    Created: 19 Aug 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
#include "Tests/UnitTests/TestVoiceRig.h"
#include "PluginProcessor.h"
#include "Tests/AllocationCounter.h"

//==============================================================================

/**
    Holds noteOn() to zero heap allocations, permanently.

    noteOn() runs on the audio thread, and until 2026-08-19 it built a juce::String parameter ID
    per harmonic and looked each one up by name -- 1024 heap allocations per note-on, invisible at
    the call site because the allocation is inside juce::String rather than in any code written
    here. The fix caches every harmonic's atomic pointer in the constructor. This test is what
    stops that regressing: reintroduce a string build into the note-on path and it fails, rather
    than the cost quietly returning.

    The self-check case is not redundant. If the global operator new replacement ever fails to
    take effect -- a linker resolving to the CRT's definition, or the harness being dropped from
    the target -- every allocation count silently becomes zero and the real case above would pass
    while measuring nothing. The self-check asserts the harness can still see an allocation it is
    supposed to catch, so a broken guard fails loudly instead of turning into false confidence.

    processBlock() was added to the same guard on 2026-08-27, when the engine started reading domain
    state, and adding it corrected a belief rather than confirming one. The expectation was that
    DomainStateRegistry::resolve() allocates -- its own contract said so -- making a per-block lookup
    the 2026-08-19 bug again in a new file. Measured, it allocates NOTHING when handed one of the
    DomainStateConfigs ID constants: juce::String is reference-counted, so no copy is made, and the
    map lookup allocates nothing either. The contract was corrected to match. Resolving per block is
    still wrong, for cost rather than for malloc, and the engine still resolves once.

    Not covered: renderSegment() in isolation, which processBlock() exercises anyway, since it is the
    only caller.
*/
class OvertoneEngineAllocationTests : public juce::UnitTest
{
public:
    OvertoneEngineAllocationTests() : juce::UnitTest("OvertoneEngine allocation", "Generate") {}

    void runTest() override
    {
        beginTest("noteOn() performs no heap allocation");
        {
            // Everything expensive happens before any counter exists: constructing the processor
            // builds the whole APVTS, and prepareToPlay() allocates the voice pool. Both allocate
            // heavily and neither is on the audio thread.
            AddictiveAudioProcessor processor;
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            // Two note-ons, each measured separately: the first covers the cold path, where any
            // one-time initialisation inside the call would show up, and the second covers the
            // steady state. Measuring only one would leave whichever it is not ambiguous.
            int firstNoteOnAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                engine.noteOn(60, 1.0f);
                firstNoteOnAllocations = counter.getCount();
            }

            int secondNoteOnAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                engine.noteOn(67, 1.0f);
                secondNoteOnAllocations = counter.getCount();
            }

            // Asserted outside both scopes on purpose: expectEquals builds juce::Strings for its
            // failure message, so asserting inside a counter's scope would count the assertion.
            expectEquals(firstNoteOnAllocations, 0,
                         "noteOn() allocated on the audio thread (first, cold call)");
            expectEquals(secondNoteOnAllocations, 0,
                         "noteOn() allocated on the audio thread (second call)");
        }

        beginTest("processBlock() performs no heap allocation, domain-state reads included");
        {
            AddictiveAudioProcessor processor;
            TestVoiceRig engine(processor.getParameterRegistry(), processor.getDomainStateRegistry(),
                            processor.getModulationRouter());
            engine.prepareToPlay(sampleRate, blockSize, Constants::maxVoices);

            // Everything the block will touch is allocated before any counter exists: the buffer,
            // the MIDI buffer, and the voice the note-on takes.
            juce::AudioBuffer<float> block(1, blockSize);
            juce::MidiBuffer midi;
            engine.noteOn(60, 1.0f);

            // Muted and inverted, so the branches that read domain state are the ones taken rather
            // than the ones skipped -- a default-state block would exercise neither.
            auto& domainState = processor.getDomainStateRegistry();
            domainState.set(domainState.resolve(DomainStateConfigs::oscMuteID), 0, 1.0f);
            domainState.set(domainState.resolve(DomainStateConfigs::oscPolarityID), 0, 1.0f);

            int firstBlockAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                engine.render(block, midi);
                firstBlockAllocations = counter.getCount();
            }

            // Unmuted for the second, so both sides of the mute branch are measured. The early
            // return under mute skips the multiply, and only running the muted case would leave the
            // unmuted path unasserted.
            domainState.set(domainState.resolve(DomainStateConfigs::oscMuteID), 0, 0.0f);

            int secondBlockAllocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                engine.render(block, midi);
                secondBlockAllocations = counter.getCount();
            }

            expectEquals(firstBlockAllocations, 0,
                         "processBlock() allocated while muted and inverted");
            expectEquals(secondBlockAllocations, 0,
                         "processBlock() allocated while unmuted");
        }

        beginTest("resolving from a shared ID constant allocates nothing -- the contract says so because this measured it");
        {
            // This case exists because the opposite was assumed and written into the registry's own
            // contract. It is not an argument for resolving on the audio path: resolve() is still a
            // hash lookup with string comparison, and still message-thread only. It is here so the
            // corrected contract has something holding it, rather than being one more claim.
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();

            // Warmed first: whatever one-time cost a first lookup carries is not what is measured.
            domainState.resolve(DomainStateConfigs::oscMuteID);

            int allocations = 0;
            bool resolved = false;
            {
                AllocationCounting::ScopedCounter counter;
                resolved = domainState.resolve(DomainStateConfigs::oscMuteID).isValid();
                allocations = counter.getCount();
            }

            expect(resolved, "the entry did not resolve, so nothing was measured");
            expectEquals(allocations, 0,
                         "resolve() allocated when handed a shared ID constant -- the registry's "
                         "contract says it does not, and one of the two is now wrong");
        }

        beginTest("the allocation counter still catches an allocation it is meant to catch");
        {
            // Deliberately the exact construction noteOn() used to perform: a parameter ID built
            // by concatenation. juce::String has no small-string optimisation, so this heap-
            // allocates however short the result is.
            //
            // Spelled out here rather than called, because the helper that used to build it is gone
            // -- both harmonic arrays became domain state on 2026-08-28 and there is no per-harmonic
            // ID left in the plugin to build. The literal is what the ID looked like, kept because
            // what this case measures is the COUNTER, not that function.
            int identifierLength = 0;
            int allocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                identifierLength = (juce::String("harmonic_") + juce::String(0) + "_phase").length();
                allocations = counter.getCount();
            }

            expect(identifierLength > 0, "the concatenated identifier came out empty");
            expect(allocations > 0,
                   "The counter saw no allocation while building a juce::String, so the global "
                   "operator new replacement is not in effect and every count above is meaningless");
        }
    }

private:
    static constexpr double sampleRate = 44100.0;
    static constexpr int blockSize = 512;
};

static OvertoneEngineAllocationTests overtoneEngineAllocationTests;
