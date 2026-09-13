/*
  ==============================================================================

    ModulationRouterTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include <array>
#include <cmath>
#include <map>
#include <vector>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Modulation/ModulationRouter.h"
#include "PluginProcessor.h"
#include "Tests/AllocationCounter.h"

//==============================================================================

namespace
{
    constexpr double sampleRate = 48000.0;

    /**
        A source whose output the test sets directly, so every case is about the router's arithmetic.

        A real modulator would make each assertion depend on that modulator's own shape as well as on
        the accumulation being tested -- an envelope that changed its attack curve would break cases
        about clamping. This one has no behaviour at all beyond remembering what it was told.
    */
    class FixedSource  : public ModulationSource
    {
    public:
        explicit FixedSource(const bool perVoice) : perVoice(perVoice) {}

        void prepare(double) override { ++prepareCalls; }
        void reset() override {}
        void noteOn(const int voice) override { lastNoteOn = voice; }
        void noteOff(const int voice) override { lastNoteOff = voice; }

        void advance(const int samples, const ModulationContext&) override
        {
            advancedSamples += samples;
            ++advanceCalls;
        }

        [[nodiscard]] float valueFor(const int voice) const noexcept override
        {
            return perVoice ? perVoiceValues[(size_t) voice] : sharedValue;
        }

        [[nodiscard]] bool isPerVoice() const noexcept override { return perVoice; }

        void setValue(const float value) { sharedValue = value; }
        void setValueFor(const int voice, const float value) { perVoiceValues[(size_t) voice] = value; }

        int prepareCalls = 0;
        int advanceCalls = 0;
        int advancedSamples = 0;
        int lastNoteOn = -1;
        int lastNoteOff = -1;

    private:
        bool perVoice;
        float sharedValue = 0.0f;
        std::array<float, Constants::maxVoices> perVoiceValues {};
    };
}

//==============================================================================

/**
    Covers the arithmetic that decides what a modulated value actually is.

    Every case is about a number with a right answer that does not depend on how the router is
    written: an unmodulated target reads its base, a unipolar assignment at full depth reaches the top
    of the range, two assignments sum before they clamp rather than after, a discrete target lands on
    a step. Those are the contract, not the implementation.

    **The chunk-size case is the one this file exists for.** The whole reason modulation advances on a
    fixed grid rather than per host block is that a preset has to render identically at any buffer
    size -- without that, a null-test baseline is only true for the block size it was recorded at. A
    case that drives the same total sample count as 1, 32 and 512-sample chunks is the only thing that
    holds that property in place.

    The sources are fakes with no behaviour, deliberately. A real modulator would make each assertion
    depend on that modulator's shape as well as on the accumulation, so an envelope curve change would
    break a case about clamping.

    Deliberately not covered: what any target MEANS -- which parameter a number resolves to belongs to
    ModulationTargets' own suite -- and whether a consumer reads at the right moment, which is the
    consumer's.
*/
class ModulationRouterTests : public juce::UnitTest
{
public:
    ModulationRouterTests() : juce::UnitTest("ModulationRouter", "Modulation") {}

    void runTest() override
    {
        beginTest("an unmodulated target reads exactly its base, for every bound target");
        {
            Fixture fixture;

            fixture.block();

            for (const auto target : fixture.router.getBoundTargets())
            {
                const auto read = fixture.router.readFor(target);

                // Compared against the router's own published value rather than against a restated
                // expectation, because what "the base" is differs per target and restating forty-six
                // of them would be a copy of the binding table.
                expectEquals(read.valueFor(0), fixture.router.publishedValue(target),
                             "target " + juce::String((int) target) + " did not read its base");
            }
        }

        beginTest("a unipolar assignment adds its depth of the range, and nothing at zero");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.5f, false);

            fixture.shared.setValue(0.0f);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-4f,
                                      "a source at zero moved an unipolar assignment");

            fixture.shared.setValue(1.0f);
            fixture.block();

            const float expected = range.convertFrom0to1(
                                       juce::jlimit(0.0f, 1.0f, range.convertTo0to1(base) + 0.5f));

            expectWithinAbsoluteError(fixture.read(target), expected, 1.0e-3f,
                                      "a source at one did not add half the range");
        }

        beginTest("a bipolar assignment reads its base at a source of one half");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;
            const float base = fixture.baseOf(target);

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, true);

            fixture.shared.setValue(0.5f);
            fixture.block();

            // The whole point of bipolar: the middle of the source's travel is the value the user
            // dialled in, so the modulation swings around it rather than away from it.
            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-4f,
                                      "a bipolar source at its middle moved the value");
        }

        beginTest("two assignments on one target sum, and clamp once rather than twice");
        {
            Fixture fixture;

            const auto target = ModTarget::AmpEnv_Sustain;
            const auto range = fixture.rangeOf(target);
            const float base = fixture.baseOf(target);

            // Opposite signs at equal depth: if either were clamped before they were summed, the
            // negative one would have been flattened at zero and the result would land above base.
            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, target, -1.0f, false);

            fixture.shared.setValue(1.0f);

            for (int voice = 0; voice < Constants::maxVoices; ++voice)
                fixture.perVoice.setValueFor(voice, 1.0f);

            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), base, 1.0e-3f,
                                      "two opposite assignments did not cancel");

            // And the clamp itself: two positive full-depth assignments cannot leave the range.
            fixture.router.removeAssignment(fixture.router.findAssignment(ModulationSourceId::Lfo1, target));
            fixture.router.assign(ModulationSourceId::Lfo1, target, 1.0f, false);
            fixture.block();

            expectWithinAbsoluteError(fixture.read(target), range.end, 1.0e-3f,
                                      "a sum above one did not clamp to the top of the range");
        }

        beginTest("a discrete target lands on a step and never between two");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputMute;

            fixture.router.assign(ModulationSourceId::AmpEnv, target, 1.0f, false);

            // Swept across the whole source range, since the failure this guards against is a value
            // that is legal at the ends and fractional in the middle.
            for (int step = 0; step <= 20; ++step)
            {
                fixture.shared.setValue((float) step / 20.0f);
                fixture.block();

                const float value = fixture.read(target);

                expect(value == 0.0f || value == 1.0f,
                       "a boolean target read " + juce::String(value) + ", which is neither state");
            }

            // The boundary sits at exactly one half, which is what makes a boolean a two-step enum
            // rather than a special case.
            fixture.shared.setValue(0.49f);
            fixture.block();
            expectEquals(fixture.read(target), 0.0f);

            fixture.shared.setValue(0.51f);
            fixture.block();
            expectEquals(fixture.read(target), 1.0f);
        }

        beginTest("assigning the same pair twice adjusts rather than adding a second entry");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;

            const int first = fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.25f, false);
            const int second = fixture.router.assign(ModulationSourceId::AmpEnv, target, 0.75f, true);

            expectEquals(second, first, "a repeat assignment took a new slot");
            expectEquals(fixture.router.getAssignmentCount(), 1);

            // The adjust reached the stored row rather than being dropped: bipolar at depth 0.75 with
            // a source at zero pulls the value DOWN, which an unadjusted unipolar one cannot do.
            fixture.shared.setValue(0.0f);
            fixture.block();

            expect(fixture.read(target) < fixture.baseOf(target),
                   "the second assign() did not reach the stored assignment");
        }

        beginTest("assign() refuses once every slot is taken");
        {
            Fixture fixture;

            const auto& targets = fixture.router.getBoundTargets();
            const int pairs = (int) targets.size() * 2;

            // Every distinct pair the two registered sources can make, which is fewer than the cap:
            // a repeat pair adjusts instead of consuming a slot, so the list cannot be filled that
            // way at all. This half shows assign() keeps taking slots for as long as they exist.
            for (int index = 0; index < pairs; ++index)
            {
                const auto target = targets[(size_t) index / 2];
                const auto source = index % 2 == 0 ? ModulationSourceId::AmpEnv : ModulationSourceId::Lfo1;

                expect(fixture.router.assign(source, target, 0.1f, false) >= 0,
                       "slot " + juce::String(index) + " was refused below the cap");
            }

            expectEquals(fixture.router.getAssignmentCount(), pairs);
            expect(pairs < Constants::maxModulationAssignments,
                   "there are now enough targets to fill the cap through distinct pairs alone");

            // The refusal itself, on a FRESH router whose count is taken to the cap directly: assign()
            // cannot reach it on its own until more sources exist, and filling the list above would
            // leave the pair asked for here already assigned -- which adjusts rather than refuses.
            Fixture full;

            auto& domainState = full.processor.getDomainStateRegistry();
            domainState.setActiveCount(domainState.resolve(DomainStateConfigs::modAssignmentID),
                                       Constants::maxModulationAssignments);

            expectEquals(full.router.assign(ModulationSourceId::AmpEnv, ModTarget::AmpEnv_Hold,
                                            0.5f, false),
                         -1, "the cap was exceeded rather than reported");
        }

        beginTest("removeAssignment keeps the live assignments a contiguous prefix");
        {
            Fixture fixture;

            const auto& targets = fixture.router.getBoundTargets();

            for (int index = 0; index < 5; ++index)
                fixture.router.assign(ModulationSourceId::AmpEnv, targets[(size_t) index], 0.2f, false);

            fixture.router.removeAssignment(1);

            expectEquals(fixture.router.getAssignmentCount(), 4);

            // The four survivors are all still findable, and the removed one is not -- which together
            // are what "contiguous prefix" has to mean for a caller.
            expectEquals(fixture.router.findAssignment(ModulationSourceId::AmpEnv, targets[1]), -1,
                         "the removed assignment is still findable");

            for (const int index : { 0, 2, 3, 4 })
                expect(fixture.router.findAssignment(ModulationSourceId::AmpEnv,
                                                     targets[(size_t) index]) >= 0,
                       "assignment " + juce::String(index) + " was lost by the shuffle");

            fixture.router.removeAssignment(99);
            expectEquals(fixture.router.getAssignmentCount(), 4, "an out-of-range remove changed the list");
        }

        beginTest("a voiceless read returns the last-triggered voice's value");
        {
            Fixture fixture;

            const auto target = ModTarget::Osc1_OutputVolume;

            fixture.router.assign(ModulationSourceId::Lfo1, target, 0.5f, false);

            for (int voice = 0; voice < Constants::maxVoices; ++voice)
                fixture.perVoice.setValueFor(voice, (float) voice / (float) Constants::maxVoices);

            // Before any note, the voiceless column is voice 0's rather than indeterminate.
            fixture.block();
            expectEquals(fixture.read(target, ModulationRouter::voicelessIndex),
                         fixture.read(target, 0));

            fixture.router.noteOn(7);
            fixture.block();

            expectEquals(fixture.read(target, ModulationRouter::voicelessIndex),
                         fixture.read(target, 7),
                         "the voiceless column did not follow the last-triggered voice");

            fixture.router.noteOn(19);
            fixture.block();

            expectEquals(fixture.read(target, ModulationRouter::voicelessIndex),
                         fixture.read(target, 19));
        }

        beginTest("the same chunk sequence resolves identically at chunk sizes 1, 32 and 512");
        {
            // The property the fixed grid exists for: a preset rendered at one buffer size and at
            // another has to produce the same values, or a null-test baseline is true only for the
            // size it was recorded at.
            const auto valueAfter = [](const int chunk, const int totalSamples)
            {
                Fixture fixture;

                fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_OutputVolume, 0.4f, false);
                fixture.shared.setValue(0.3f);

                fixture.router.beginBlock({});

                for (int rendered = 0; rendered < totalSamples; rendered += chunk)
                    fixture.router.advanceChunk(juce::jmin(chunk, totalSamples - rendered));

                return fixture.read(ModTarget::Osc1_OutputVolume);
            };

            const float atOne = valueAfter(1, 1024);
            const float atThirtyTwo = valueAfter(32, 1024);
            const float atFiveTwelve = valueAfter(512, 1024);

            expectEquals(atThirtyTwo, atOne, "a 32-sample chunk resolved differently from a 1-sample one");
            expectEquals(atFiveTwelve, atOne, "a 512-sample chunk resolved differently from a 1-sample one");
        }

        beginTest("the audio-thread calls perform no heap allocation");
        {
            Fixture fixture;

            fixture.router.assign(ModulationSourceId::AmpEnv, ModTarget::Osc1_OutputVolume, 0.5f, false);
            fixture.router.assign(ModulationSourceId::Lfo1, ModTarget::AmpEnv_Sustain, 0.5f, true);

            // The first block is measured separately from the steady state, because the assignment
            // rebuild only runs on a block whose version has moved -- measuring only the second would
            // leave the rebuild, which is the expensive-looking half, untested.
            int firstBlock = 0;
            {
                AllocationCounting::ScopedCounter counter;
                fixture.router.beginBlock({});
                fixture.router.advanceChunk(Constants::modulationChunkSamples);
                firstBlock = counter.getCount();
            }

            int steadyBlock = 0;
            {
                AllocationCounting::ScopedCounter counter;
                fixture.router.beginBlock({});
                fixture.router.advanceChunk(Constants::modulationChunkSamples);
                steadyBlock = counter.getCount();
            }

            int notes = 0;
            {
                AllocationCounting::ScopedCounter counter;
                fixture.router.noteOn(3);
                fixture.router.noteOff(3);
                notes = counter.getCount();
            }

            // Asserted outside every counter's scope: expectEquals builds juce::Strings for its
            // failure message, so asserting inside one would count the assertion itself.
            expectEquals(firstBlock, 0, "the first block allocated, assignment rebuild included");
            expectEquals(steadyBlock, 0, "a steady-state block allocated");
            expectEquals(notes, 0, "noteOn/noteOff allocated");
        }

        beginTest("the allocation counter can still see an allocation it is meant to catch");
        {
            // Without this, a counter that stopped taking effect would report zero everywhere and the
            // case above would pass while measuring nothing at all.
            int observed = 0;
            std::vector<int> scratch;
            {
                AllocationCounting::ScopedCounter counter;
                scratch.resize(64);
                observed = counter.getCount();
            }

            expect(observed > 0, "the allocation counter no longer observes a real allocation");
        }
    }

private:
    /**
        A processor, a router over its two registries, and the two fake sources registered on it.

        A whole AddictiveAudioProcessor because the router resolves every declared target against the
        real parameter set: a cut-down registry would let a case pass against a target list that does
        not match the one the plugin ships.
    */
    struct Fixture
    {
        Fixture()
            : router(processor.getParameterRegistry(), processor.getDomainStateRegistry())
        {
            router.addSource(ModulationSourceId::AmpEnv, shared);
            router.addSource(ModulationSourceId::Lfo1, perVoice);
            router.prepare(sampleRate);

            for (const auto target : router.getBoundTargets())
                baseline[(int) target] = router.publishedValue(target);
        }

        /** One block of one chunk, which is all any case here needs to resolve a value. */
        void block()
        {
            router.beginBlock({});
            router.advanceChunk(Constants::modulationChunkSamples);
        }

        [[nodiscard]] float read(const ModTarget target, const int voice = 0) const
        {
            return router.readFor(target).valueFor(voice);
        }

        /**
            What `target` read before anything was assigned to it.

            Snapshotted at construction rather than re-derived, because publishedValue() answers the
            base only while nothing drives the target -- which stops being true the moment a case
            assigns to it.
        */
        [[nodiscard]] float baseOf(const ModTarget target) const
        {
            return baseline.at((int) target);
        }

        /**
            The declared range of `target`'s parameter, for a case that has to state where the top of
            the range is.

            Taken from the parameter rather than restated, so a case cannot pass by agreeing with a
            number somebody typed twice.
        */
        [[nodiscard]] juce::NormalisableRange<float> rangeOf(const ModTarget target)
        {
            return processor.getParameterRegistry().getAudioProcessorValueTreeState()
                       .getParameter(parameterIdFor(target))->getNormalisableRange();
        }

        /** The two targets the cases here take a range from, mapped back to their parameter IDs. */
        [[nodiscard]] static juce::String parameterIdFor(const ModTarget target)
        {
            if (target == ModTarget::Osc1_OutputVolume)
                return ParameterConfigs::oscVolumeID;

            if (target == ModTarget::AmpEnv_Sustain)
                return ParameterConfigs::ampEnvSustainID;

            jassertfalse;

            return {};
        }

        AddictiveAudioProcessor processor;
        FixedSource shared { false };
        FixedSource perVoice { true };
        ModulationRouter router;

        std::map<int, float> baseline;
    };
};

static ModulationRouterTests modulationRouterTests;
