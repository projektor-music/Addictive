/*
  ==============================================================================

    GeneratorBankTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Generate/GeneratorRoster.h"
#include "Modulation/ModulationTargets.h"
#include "PluginProcessor.h"

//==============================================================================

/** Pins the generator roster's state transitions: which slot a generator takes, and what leaving one takes with it. */
class GeneratorBankTests : public juce::UnitTest
{
public:
    GeneratorBankTests() : juce::UnitTest("GeneratorBank", "Core") {}

    void runTest() override
    {
        beginTest("a new generator takes the lowest free slot");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            expect(roster.getHeld() == std::vector<int> { 0 }, "a fresh patch holds generator 1 alone");

            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);
            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 2);

            roster.remove(1);

            expect(roster.getHeld() == std::vector<int> { 0, 2 }, "a generator keeps its slot number");
            expect(roster.isHeldAudio(2) && ! roster.isHeldAudio(1));
            expectEquals(roster.add(GeneratorRoster::Type::Overtone), 1);
        }

        beginTest("the cap refuses a ninth");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            for (int generator = 1; generator < Constants::generatorSlotCount; ++generator)
                expectEquals(roster.add(GeneratorRoster::Type::Overtone), generator);

            expect(! roster.canAdd());
            expectEquals(roster.add(GeneratorRoster::Type::Overtone), -1);
        }

        beginTest("the last generator cannot be removed");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();

            expect(! roster.canRemove(0));
            roster.remove(0);
            expect(roster.contains(0), "the last generator went");

            expect(! roster.canRemove(3), "a slot not held cannot be removed");

            roster.add(GeneratorRoster::Type::Overtone);
            roster.remove(0);

            expect(roster.getHeld() == std::vector<int> { 1 }, "generator 1 goes like any other once it is not the last");
            expect(! roster.canRemove(1));
        }

        beginTest("removal drops the assignments onto that generator and no other");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();
            auto& router = processor.getModulationRouter();

            roster.add(GeneratorRoster::Type::Overtone);

            const auto own = ModulationTargets::generatorTarget(1, ModTarget::Osc1_OutputVolume);
            const auto ownInsert = ModulationTargets::generatorTarget(1, ModulationTargets::insertParamTarget(2, 1));

            router.assign(ModulationSourceId::Lfo1, own, 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ownInsert, 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ModulationTargets::amountTargetFor(own), 0.5f, false);
            router.assign(ModulationSourceId::Lfo1, ModTarget::Osc1_OutputVolume, 0.5f, false);

            expectEquals(roster.assignmentCount(1), 3);
            expectEquals(roster.assignmentCount(0), 1);

            roster.remove(1);

            expectEquals(router.getAssignmentCount(), 1);
            expect(router.getAssignment(0).target == ModTarget::Osc1_OutputVolume);
            expect(router.findStrip(own) < 0, "the removed generator's card survived it");
        }

        beginTest("a reused slot comes back at defaults");
        {
            AddictiveAudioProcessor processor;
            auto& roster = processor.getGeneratorRoster();
            auto& domainState = processor.getDomainStateRegistry();
            auto* octave = processor.getParameterRegistry().getAudioProcessorValueTreeState()
                               .getParameter(ParameterConfigs::generatorID(1, ParameterConfigs::octaveID));
            const auto mute = domainState.resolve(DomainStateConfigs::generatorEntryID(1, DomainStateConfigs::oscMuteID));
            const auto volume = domainState.resolve(DomainStateConfigs::generatorEntryID(1, DomainStateConfigs::harmonicVolumeID));

            roster.add(GeneratorRoster::Type::Overtone);

            octave->setValueNotifyingHost(1.0f);
            domainState.set(mute, 0, 1.0f);
            domainState.set(volume, 5, 0.0f);

            roster.remove(1);
            roster.add(GeneratorRoster::Type::Overtone);

            expectWithinAbsoluteError(octave->getValue(), octave->getDefaultValue(), 1.0e-6f);
            expectEquals(domainState.get(mute, 0), 0.0f);
            expectEquals(domainState.get(volume, 5), DomainStateConfigs::harmonicVolumeDefault(5));
        }
    }
};

static GeneratorBankTests generatorBankTests;
