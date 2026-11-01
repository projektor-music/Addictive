/*
  ==============================================================================

    EffectsStripStateTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Serialization/PresetSerializer.h"
#include "Generate/Overtone/Inserts/HarmonicChainState.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the split the whole insert chain rests on: a BLOCK owns parameters, a POSITION is where
    that block currently sits in the processing order, and the two never move together.

    The claim worth testing is the automation-safety one. Every other suite would still pass if a
    reorder rewrote parameter values instead of permuting an index list -- the sound would be right,
    the faces would be right, and a producer's existing automation would be pointing at the wrong
    effect. So the central test here permutes the order and then asserts that nothing else in the
    plugin moved at all.

    The target toggles are here rather than with the face, because what they mean is state: a
    disengaged target's depth reaches the engine as zero while its parameter keeps the value the user
    set, and that survival is the whole reason the toggles exist rather than the face simply zeroing
    a depth.

    Deliberately not covered: what any of this sounds like. Nothing consumes the occupant list or the
    order list yet, so there is no audio to assert on -- the engine's chain walk brings its own cases
    when it arrives.
*/
class EffectsStripStateTests : public juce::UnitTest
{
public:
    EffectsStripStateTests() : juce::UnitTest("EffectsStripState", "Generate") {}

    void runTest() override
    {
        beginTest("a fresh chain is entirely empty and runs in block order");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            for (int block = 0; block < HarmonicChainState::slotCount; ++block)
            {
                expectEquals(chain.getOccupant(block), HarmonicChainState::emptyOccupant,
                             "block " + juce::String(block) + " starts occupied");
                expectEquals(chain.getBlockAtPosition(block), block,
                             "the order list must start as the identity permutation");
            }
        }

        beginTest("placing an effect writes that block's occupant and no other");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            constexpr int placedBlock = 2;
            constexpr int placedType = 1;

            chain.place(placedBlock, placedType);

            for (int block = 0; block < HarmonicChainState::slotCount; ++block)
                expectEquals(chain.getOccupant(block),
                             block == placedBlock ? placedType : HarmonicChainState::emptyOccupant,
                             "block " + juce::String(block) + " changed when it should not have");

            // Placement is not a reorder: a newly filled block keeps whatever position it already
            // had. Nothing in the chain moves a block except an explicit reorder.
            for (int position = 0; position < HarmonicChainState::slotCount; ++position)
                expectEquals(chain.getBlockAtPosition(position), position,
                             "placing an effect must not touch the order list");
        }

        beginTest("removing an effect clears its occupant and resets everything that block owned");
        {
            AddictiveAudioProcessor processor;
            auto& parameters = processor.getParameterRegistry();
            HarmonicChainState chain(processor.getDomainStateRegistry(), parameters);

            constexpr int block = 3;

            chain.place(block, 1);

            // None of these four may BE the parameter's default, or the comparisons below would
            // hold against a remove() that did nothing at all. The volume depth used to be posed to
            // 1.0, which stopped being a pose the moment the depth default moved to 100 % -- the
            // guard underneath is what would have caught that.
            setParameter(parameters, ParameterConfigs::insertDepthVolumeID(block), 0.4f);
            setParameter(parameters, ParameterConfigs::insertDepthPhaseID(block), 0.5f);
            setParameter(parameters, ParameterConfigs::insertDepthRatioID(block), 0.25f);
            setParameter(parameters, ParameterConfigs::insertParamID(block, 0), 0.75f);

            for (const auto& id : { ParameterConfigs::insertDepthVolumeID(block),
                                    ParameterConfigs::insertDepthPhaseID(block),
                                    ParameterConfigs::insertDepthRatioID(block),
                                    ParameterConfigs::insertParamID(block, 0) })
                expect(normalisedValue(parameters, id) != defaultNormalisedValue(parameters, id),
                       id + " was posed to its own default, so this case proves nothing");

            chain.remove(block);

            expectEquals(chain.getOccupant(block), HarmonicChainState::emptyOccupant);

            // The developer's rule, tested directly: a depth belongs to the effect, not to the slot,
            // so a depth surviving its effect would be an amount of nothing being applied.
            //
            // Against each parameter's own DEFAULT rather than against zero. remove() resets to the
            // default and always did; the two were only the same number while every depth defaulted
            // to 0, and hardcoding it here broke the moment the default moved to 100. Asking the
            // parameter what its default is asserts the rule instead of the number.
            expectEquals(normalisedValue(parameters, ParameterConfigs::insertDepthVolumeID(block)),
                         defaultNormalisedValue(parameters, ParameterConfigs::insertDepthVolumeID(block)),
                         "the volume depth outlived the effect that owned it");
            expectEquals(normalisedValue(parameters, ParameterConfigs::insertDepthPhaseID(block)),
                         defaultNormalisedValue(parameters, ParameterConfigs::insertDepthPhaseID(block)),
                         "the phase depth outlived the effect that owned it");
            expectEquals(normalisedValue(parameters, ParameterConfigs::insertDepthRatioID(block)),
                         defaultNormalisedValue(parameters, ParameterConfigs::insertDepthRatioID(block)),
                         "the ratio depth outlived the effect that owned it");
            expectEquals(normalisedValue(parameters, ParameterConfigs::insertParamID(block, 0)),
                         defaultNormalisedValue(parameters, ParameterConfigs::insertParamID(block, 0)),
                         "a generic parameter outlived the effect that owned it");
        }

        beginTest("a removal touches only its own block");
        {
            AddictiveAudioProcessor processor;
            auto& parameters = processor.getParameterRegistry();
            HarmonicChainState chain(processor.getDomainStateRegistry(), parameters);

            chain.place(1, 1);
            chain.place(2, 1);
            setParameter(parameters, ParameterConfigs::insertDepthVolumeID(2), 1.0f);

            chain.remove(1);

            expectEquals(chain.getOccupant(2), 1, "the neighbouring block lost its effect");
            expectEquals(normalisedValue(parameters, ParameterConfigs::insertDepthVolumeID(2)), 1.0f,
                         "the neighbouring block lost its depth");
        }

        beginTest("a reorder permutes the order list and changes nothing else");
        {
            AddictiveAudioProcessor processor;
            auto& parameters = processor.getParameterRegistry();
            HarmonicChainState chain(processor.getDomainStateRegistry(), parameters);

            chain.place(0, 1);
            chain.place(1, 2);
            chain.place(4, 3);

            // Every parameter in the plugin, not just this chain's forty: a reorder that reached
            // anything at all is a reorder that could have reached automation.
            const auto before = snapshotEveryParameter(processor);

            chain.moveBlockToPosition(0, 3);

            expectEquals(chain.getBlockAtPosition(0), 1);
            expectEquals(chain.getBlockAtPosition(1), 2);
            expectEquals(chain.getBlockAtPosition(2), 3);
            expectEquals(chain.getBlockAtPosition(3), 0, "the moved block did not land on its target");
            expectEquals(chain.getBlockAtPosition(4), 4);

            expectEquals(chain.getOccupant(0), 1, "a reorder rewrote an occupant");
            expectEquals(chain.getOccupant(1), 2, "a reorder rewrote an occupant");
            expectEquals(chain.getOccupant(4), 3, "a reorder rewrote an occupant");

            const auto after = snapshotEveryParameter(processor);

            expect(before == after, "a reorder wrote to a host parameter, which breaks automation");
        }

        beginTest("moving a block to the position it already holds is a no-op");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            chain.moveBlockToPosition(2, 2);

            for (int position = 0; position < HarmonicChainState::slotCount; ++position)
                expectEquals(chain.getBlockAtPosition(position), position);
        }

        beginTest("the order list stays a permutation however it is shuffled");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            // A permutation is the invariant the whole indirection depends on: a duplicated block id
            // would process one effect twice and drop another entirely, silently.
            chain.moveBlockToPosition(4, 0);
            chain.moveBlockToPosition(1, 3);
            chain.moveBlockToPosition(0, 4);
            chain.moveBlockToPosition(2, 1);

            std::vector<int> seen;

            for (int position = 0; position < HarmonicChainState::slotCount; ++position)
                seen.push_back(chain.getBlockAtPosition(position));

            std::sort(seen.begin(), seen.end());

            for (int block = 0; block < HarmonicChainState::slotCount; ++block)
                expectEquals(seen[(size_t) block], block, "the order list stopped being a permutation");
        }

        beginTest("an out-of-range block is ignored rather than corrupting the chain");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            chain.place(-1, 1);
            chain.place(HarmonicChainState::slotCount, 1);
            chain.remove(HarmonicChainState::slotCount);
            chain.moveBlockToPosition(-1, 2);
            chain.moveBlockToPosition(0, HarmonicChainState::slotCount);

            for (int block = 0; block < HarmonicChainState::slotCount; ++block)
            {
                expectEquals(chain.getOccupant(block), HarmonicChainState::emptyOccupant);
                expectEquals(chain.getBlockAtPosition(block), block);
            }
        }

        beginTest("every target starts engaged, and a toggle writes only its own lane");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            // Engaged by default deliberately: a freshly placed effect is already inert because its
            // depths are zero, so defaulting the toggles off too would mean raising a depth did
            // nothing until a second control was found and switched.
            for (int block = 0; block < HarmonicChainState::slotCount; ++block)
                for (const auto target : allTargets())
                    expect(chain.isTargetEnabled(block, target),
                           "block " + juce::String(block) + " started with a target disengaged");

            chain.setTargetEnabled(2, HarmonicChainState::Target::Phase, false);

            expect(! chain.isTargetEnabled(2, HarmonicChainState::Target::Phase));
            expect(chain.isTargetEnabled(2, HarmonicChainState::Target::Volume), "a neighbouring lane moved");
            expect(chain.isTargetEnabled(2, HarmonicChainState::Target::Ratio), "a neighbouring lane moved");
            expect(chain.isTargetEnabled(1, HarmonicChainState::Target::Phase), "a neighbouring block moved");
            expect(chain.isTargetEnabled(3, HarmonicChainState::Target::Phase), "a neighbouring block moved");
        }

        beginTest("a toggle preserves the depth it suppresses");
        {
            AddictiveAudioProcessor processor;
            auto& parameters = processor.getParameterRegistry();
            HarmonicChainState chain(processor.getDomainStateRegistry(), parameters);

            chain.place(0, 1);
            setParameter(parameters, ParameterConfigs::insertDepthPhaseID(0), 0.6f);

            chain.setTargetEnabled(0, HarmonicChainState::Target::Phase, false);
            chain.setTargetEnabled(0, HarmonicChainState::Target::Phase, true);

            // The entire argument for the toggles existing at all: switching a target off and back
            // on has to return the exact value, where zeroing the depth would have destroyed it.
            expectEquals(normalisedValue(parameters, ParameterConfigs::insertDepthPhaseID(0)), 0.6f,
                         "an A/B on the toggle lost the depth it was suppressing");
        }

        beginTest("removing an effect re-engages the targets it left disengaged");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            chain.place(4, 1);
            chain.setTargetEnabled(4, HarmonicChainState::Target::Volume, false);
            chain.setTargetEnabled(4, HarmonicChainState::Target::Ratio, false);

            chain.remove(4);

            // A block that has never held anything reads as fully engaged, so one that has just been
            // emptied must too -- otherwise the next effect placed here ignores a depth for a reason
            // nothing on screen explains.
            for (const auto target : allTargets())
                expect(chain.isTargetEnabled(4, target),
                       "a disengaged target outlived the effect that disengaged it");
        }

        beginTest("a bypass survives a reorder, stays on its block, and a removal clears it");
        {
            AddictiveAudioProcessor processor;
            HarmonicChainState chain(processor.getDomainStateRegistry(), processor.getParameterRegistry());

            chain.place(2, 1);
            chain.setBypassed(2, true);

            expect(chain.isBypassed(2));
            expect(! chain.isBypassed(1), "a bypass reached another block");

            chain.moveBlockToPosition(2, 0);

            expect(chain.isBypassed(2), "a reorder lost the bypass");
            expectEquals(chain.getOccupant(2), 1);

            chain.remove(2);

            expect(! chain.isBypassed(2), "a removal left the bypass behind");
        }

        beginTest("placing with a description seeds its defaults, and a removal clears the options");
        {
            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();
            HarmonicChainState chain(processor.getDomainStateRegistry(), registry);

            InsertDescription description;
            description.parameters.push_back({ "One", 0.25f });
            description.parameters.push_back({ "Two", 0.75f });

            chain.setOption(1, 0, 3);
            chain.setOption(1, 1, 2);
            chain.place(1, 1, description);

            expectWithinAbsoluteError(chain.readParams(1).values[0], 0.25f, 0.001f);
            expectWithinAbsoluteError(chain.readParams(1).values[1], 0.75f, 0.001f);
            expectEquals(chain.getOption(1, 0), 0, "placing left an option behind");

            chain.setOption(1, 1, 2);
            expectEquals(chain.readParams(1).options[1], 2);
            expect(chain.getOption(1, insertOptionCount) == 0, "an out-of-range lane should read 0");

            chain.remove(1);

            expectEquals(chain.getOption(1, 1), 0, "a removal left an option behind");
        }

        beginTest("both chain entries survive a preset round trip");
        {
            AddictiveAudioProcessor source;
            HarmonicChainState sourceChain(source.getDomainStateRegistry(), source.getParameterRegistry());

            sourceChain.place(1, 2);
            sourceChain.place(3, 1);
            sourceChain.moveBlockToPosition(3, 0);
            sourceChain.setTargetEnabled(1, HarmonicChainState::Target::Ratio, false);

            juce::ValueTree state("STATE");
            source.getDomainStateRegistry().writeInto(state);

            AddictiveAudioProcessor loaded;
            loaded.getDomainStateRegistry().readFrom(state);

            HarmonicChainState loadedChain(loaded.getDomainStateRegistry(), loaded.getParameterRegistry());

            for (int block = 0; block < HarmonicChainState::slotCount; ++block)
            {
                expectEquals(loadedChain.getOccupant(block), sourceChain.getOccupant(block),
                             "an occupant did not survive the round trip");
                expectEquals(loadedChain.getBlockAtPosition(block), sourceChain.getBlockAtPosition(block),
                             "the order list did not survive the round trip");

                for (const auto target : allTargets())
                    expect(loadedChain.isTargetEnabled(block, target)
                               == sourceChain.isTargetEnabled(block, target),
                           "a target toggle did not survive the round trip");
            }
        }
    }

private:
    /** The three targets, so a case can loop over them rather than naming each one three times. */
    static std::array<HarmonicChainState::Target, 3> allTargets()
    {
        return { HarmonicChainState::Target::Volume,
                 HarmonicChainState::Target::Phase,
                 HarmonicChainState::Target::Ratio };
    }

    /** Sets a parameter from its normalised 0..1 value, the way a control would. */
    static void setParameter(ParameterRegistry& registry, const juce::String& id, const float normalised)
    {
        if (auto* parameter = registry.getAudioProcessorValueTreeState().getParameter(id))
            parameter->setValueNotifyingHost(normalised);
    }

    /** Reads a parameter's current normalised 0..1 value; -1 if the ID does not exist at all. */
    static float normalisedValue(ParameterRegistry& registry, const juce::String& id)
    {
        if (auto* parameter = registry.getAudioProcessorValueTreeState().getParameter(id))
            return parameter->getValue();

        return -1.0f;
    }

    /**
        Reads a parameter's DEFAULT normalised 0..1 value; -1 if the ID does not exist at all.

        What "reset" means is the parameter's own default, so asking it beats restating the number:
        a default that moves then changes the expectation rather than breaking the case.
    */
    static float defaultNormalisedValue(ParameterRegistry& registry, const juce::String& id)
    {
        if (auto* parameter = registry.getAudioProcessorValueTreeState().getParameter(id))
            return parameter->getDefaultValue();

        return -1.0f;
    }

    /** Every host parameter's normalised value, in the processor's own order. */
    static std::vector<float> snapshotEveryParameter(AddictiveAudioProcessor& processor)
    {
        std::vector<float> values;

        for (auto* parameter : processor.getParameters())
            values.push_back(parameter->getValue());

        return values;
    }
};

static EffectsStripStateTests effectsStripStateTests;
