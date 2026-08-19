/*
  ==============================================================================

    OvertoneEngineAllocationTests.cpp
    Created: 19 Aug 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/Overtone/OvertoneEngine.h"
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

    Not covered: readSample() and processBlock(), which have their own real-time claims in
    OvertoneEngine's class comment. Only noteOn() is asserted here, because it is the one that was
    actually violating them.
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
            OvertoneEngine engine(processor.getParameterRegistry());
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

        beginTest("the allocation counter still catches an allocation it is meant to catch");
        {
            // Deliberately the exact construction noteOn() used to perform: a parameter ID built
            // by concatenation. juce::String has no small-string optimisation, so this heap-
            // allocates however short the result is.
            int identifierLength = 0;
            int allocations = 0;
            {
                AllocationCounting::ScopedCounter counter;
                identifierLength = ParameterConfigs::harmonicVolumeID(0).length();
                allocations = counter.getCount();
            }

            expect(identifierLength > 0, "harmonicVolumeID() returned an empty string");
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
