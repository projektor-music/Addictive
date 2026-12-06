/*
  ==============================================================================

    ModulationTargetsTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Util/Constants.h"
#include "Modulation/ModulationTargets.h"

#include <set>
#include <vector>

//==============================================================================

/**
    Covers the one property the target numbering has to hold forever: no two values share a number.

    The numbers are written into every saved patch, so a collision does not present as a failure --
    it presents as an assignment that drives the wrong control, in a preset saved by a build that had
    already shipped. Nothing else in the plugin has that shape, which is why a list of constants gets
    a test at all: the expected values are not read off an implementation, they are the numbering
    contract itself.

    Deliberately not covered: what any target MEANS. Which parameter a number resolves to is the
    router's binding table, and it has its own suite.
*/
class ModulationTargetsTests : public juce::UnitTest
{
public:
    ModulationTargetsTests() : juce::UnitTest("ModulationTargets", "Modulation") {}

    void runTest() override
    {
        beginTest("each mod wheel instance maps to its source and back");
        {
            for (int wheel = 0; wheel < Constants::modWheelInstanceCap; ++wheel)
                expectEquals(ModulationTargets::modWheelInstanceOf(ModulationTargets::modWheelSource(wheel)), wheel);

            expect(ModulationTargets::modWheelSource(0) == ModulationSourceId::ModWheel, "the first wheel lost its saved id");
            expectEquals(ModulationTargets::modWheelInstanceOf(ModulationSourceId::Lfo1), -1);
        }

        beginTest("no two declared targets share a number");
        {
            std::set<int> seen;

            for (const int number : declaredNumbers())
                expect(seen.insert(number).second,
                       "target number " + juce::String(number) + " is declared twice");
        }

        beginTest("every insert helper stays inside its own block");
        {
            for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
            {
                const int base = ModulationTargets::insertBlockBase(block);
                const int next = base + ModulationTargets::insertTargetStride;

                expectEquals((int) ModulationTargets::insertDepthVolumeTarget(block), base);

                for (const int number : blockNumbers(block))
                {
                    expect(number >= base, "block " + juce::String(block + 1) + " reaches below its base");
                    expect(number < next, "block " + juce::String(block + 1) + " reaches into the next block");
                }
            }
        }

        beginTest("the three depths come before the parameters, in chain order");
        {
            // The ordering is a contract rather than an accident: a control addresses its depth by
            // target, and swapping two of them would repoint every saved assignment on that block.
            const int base = ModulationTargets::insertBlockBase(2);

            expectEquals((int) ModulationTargets::insertDepthVolumeTarget(2), base);
            expectEquals((int) ModulationTargets::insertDepthPhaseTarget(2), base + 1);
            expectEquals((int) ModulationTargets::insertDepthRatioTarget(2), base + 2);
            expectEquals((int) ModulationTargets::insertParamTarget(2, 0), base + 3);
        }

        beginTest("the largest number is channel 8's solo");
        {
            const auto largestInsert = ModulationTargets::insertParamTarget(ParameterConfigs::insertBlockCount - 1,
                                                                            ParameterConfigs::insertParamCount - 1);

            expectEquals(ModulationTargets::largestTargetNumber,
                         (int) ModulationTargets::channelTarget(Constants::outputBusCount - 1, ModulationTargets::mixerSoloOffset));
            expect((int) ModulationTargets::generatorTarget(Constants::generatorSlotCount - 1, largestInsert)
                       < ModulationTargets::mixerTargetBase);
            expect(ModulationTargets::largestEffectTargetNumber < ModulationTargets::largestTargetNumber);

            for (const int number : declaredNumbers())
                expect(number <= ModulationTargets::largestTargetNumber,
                       "target number " + juce::String(number) + " is above the declared largest");

            // The bound the assignment entry is declared against. Asserted here as well as in the
            // header's static_assert, because a runtime failure names the number and the compile-time
            // one does not.
            expect((float) ModulationTargets::largestTargetNumber
                       <= DomainStateConfigs::modAssignmentLaneMax,
                   "a target number does not fit the range the assignment entry declares");
        }

        beginTest("every effect helper stays inside its own instance");
        {
            for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
            {
                const int base = ModulationTargets::effectInstanceBase(slot);
                const int next = base + ModulationTargets::effectInstanceStride;

                for (const int number : effectNumbers(slot))
                {
                    expect(number >= base, EffectConfigs::instanceName(slot) + " reaches below its base");
                    expect(number < next, EffectConfigs::instanceName(slot) + " reaches into the next instance");
                }
            }
        }

        beginTest("an amount target sits above every real target and maps back to its base");
        {
            expect(ModulationTargets::largestTargetNumber < ModulationTargets::amountTargetOffset);
            expectEquals((int) ModulationTargets::amountTargetFor(ModTarget::Osc1_Octave),
                         ModulationTargets::amountTargetOffset + 1);

            const auto amount = ModulationTargets::amountTargetFor(ModTarget::AmpEnv_Sustain);

            expect(ModulationTargets::isAmountTarget(amount));
            expect(! ModulationTargets::isAmountTarget(ModTarget::AmpEnv_Sustain));
            expect(ModulationTargets::baseTargetOf(amount) == ModTarget::AmpEnv_Sustain);
            expect(ModulationTargets::baseTargetOf(ModTarget::AmpEnv_Sustain) == ModTarget::AmpEnv_Sustain);
            expect((float) ModulationTargets::largestAmountTargetNumber <= DomainStateConfigs::modAssignmentLaneMax);
        }

        beginTest("a depth target maps back to its pair and sits above every amount target");
        {
            const auto first = ModTarget::Osc1_Octave;
            const auto last = (ModTarget) ModulationTargets::largestTargetNumber;

            for (const auto source : realSources)
            {
                for (const auto target : { first, last })
                {
                    const auto depth = ModulationTargets::depthTargetFor(source, target);

                    expect(ModulationTargets::isDepthTarget(depth));
                    expect(ModulationTargets::depthBaseTargetOf(depth) == target);
                    expect(ModulationTargets::depthSourceOf(depth) == source);
                    expect(ModulationTargets::baseTargetOf(depth) == target);
                }

                for (const int number : declaredNumbers())
                {
                    const auto depth = ModulationTargets::depthTargetFor(source, (ModTarget) number);

                    expect((int) depth > ModulationTargets::largestAmountTargetNumber,
                           "a depth number collides with the amount numbers");
                    expect(! ModulationTargets::isAmountTarget(depth), "a depth number reads as an amount");
                }
            }

            expect(! ModulationTargets::isDepthTarget(ModulationTargets::amountTargetFor(last)));
            expect((float) ModulationTargets::largestDepthTargetNumber <= DomainStateConfigs::modAssignmentLaneMax);
        }

        beginTest("each copy of one pair has its own depth target");
        {
            const auto first = ModTarget::Osc1_Octave;
            const auto last = (ModTarget) ModulationTargets::largestTargetNumber;

            for (const auto source : realSources)
                for (const auto target : { first, last })
                    for (int occurrence = 0; occurrence < ModulationTargets::maxAssignmentsPerPair; ++occurrence)
                    {
                        const auto depth = ModulationTargets::depthTargetFor(source, target, occurrence);

                        expect(ModulationTargets::depthBaseTargetOf(depth) == target);
                        expect(ModulationTargets::depthSourceOf(depth) == source);
                        expectEquals(ModulationTargets::depthOccurrenceOf(depth), occurrence);
                        expect((int) depth <= ModulationTargets::largestDepthTargetNumber);
                    }

            expect(ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, first, 0)
                   != ModulationTargets::depthTargetFor(ModulationSourceId::Lfo1, first, 1));
        }

        beginTest("a depth number saved before the extended family keeps its number");
        {
            expectEquals((int) ModulationTargets::depthTargetFor(ModulationSourceId::AmpEnv, ModTarget::Osc1_Cent, 1), 65589);
        }

        beginTest("a depth target round-trips in both families");
        {
            for (const auto source : { ModulationSourceId::Lfo1, ModulationSourceId::ModWheel, ModulationSourceId::Lfo2,
                                       ModulationSourceId::Env8 })
                for (const auto target : { ModTarget::Osc1_Octave, (ModTarget) ModulationTargets::largestTargetNumber })
                    for (int occurrence = 0; occurrence < ModulationTargets::maxAssignmentsPerPair; ++occurrence)
                    {
                        const auto depth = ModulationTargets::depthTargetFor(source, target, occurrence);

                        expect(ModulationTargets::depthBaseTargetOf(depth) == target);
                        expect(ModulationTargets::depthSourceOf(depth) == source);
                        expectEquals(ModulationTargets::depthOccurrenceOf(depth), occurrence);
                        expect((int) depth <= ModulationTargets::largestDepthTargetNumber);
                    }
        }

        beginTest("every source id is distinct, and None is zero");
        {
            expectEquals((int) ModulationSourceId::None, 0);

            std::set<int> seen;

            for (const auto id : { ModulationSourceId::None, ModulationSourceId::AmpEnv,
                                   ModulationSourceId::Lfo1 })
                expect(seen.insert((int) id).second, "two sources share an id");
        }
    }

private:
    static constexpr ModulationSourceId realSources[] { ModulationSourceId::AmpEnv, ModulationSourceId::Lfo1,
                                                        ModulationSourceId::ModWheel };

    /** The eight numbers block `block` owns, in declaration order. */
    [[nodiscard]] static std::vector<int> blockNumbers(const int block)
    {
        std::vector<int> numbers { (int) ModulationTargets::insertDepthVolumeTarget(block),
                                   (int) ModulationTargets::insertDepthPhaseTarget(block),
                                   (int) ModulationTargets::insertDepthRatioTarget(block) };

        for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
            numbers.push_back((int) ModulationTargets::insertParamTarget(block, index));

        return numbers;
    }

    /** Every number effect slot `slot` owns: its table rows, bypass, cable gains, and output mutes and solos. */
    [[nodiscard]] static std::vector<int> effectNumbers(const int slot)
    {
        const auto type = EffectConfigs::typeOfSlot(slot);
        const auto& info = EffectConfigs::info(type);
        std::vector<int> numbers;

        for (int index = 0; index < (int) EffectParameterSpecs::specsFor(type).size(); ++index)
            numbers.push_back((int) ModulationTargets::effectParamTarget(slot, index));

        if (info.inputNodes > 0 && info.outputNodes > 0)
            numbers.push_back((int) ModulationTargets::effectBypassTarget(slot));

        for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
        {
            for (int node = 0; node < info.inputNodes; ++node)
                numbers.push_back((int) ModulationTargets::effectCableGainTarget(slot, false, node, cable));

            for (int node = 0; node < info.outputNodes; ++node)
            {
                numbers.push_back((int) ModulationTargets::effectCableGainTarget(slot, true, node, cable));
                numbers.push_back((int) ModulationTargets::effectCableMuteTarget(slot, cable));
                numbers.push_back((int) ModulationTargets::effectCableSoloTarget(slot, cable));
            }
        }

        return numbers;
    }

    /**
        Every number the list can produce, the hand-written enumerators and the computed insert and effect ones.

        Written out rather than iterated, because a C++ enum cannot be walked. A new enumerator added
        without a line here is therefore not covered, which is the known cost of the only shape
        available -- the alternative, a sentinel enumerator, would itself occupy a frozen number.
    */
    [[nodiscard]] static std::vector<int> declaredNumbers()
    {
        std::vector<int> numbers;

        for (const auto target : { ModTarget::None,
                                   ModTarget::Osc1_Octave, ModTarget::Osc1_Semitone, ModTarget::Osc1_Cent,
                                   ModTarget::Osc1_CoarsePitch, ModTarget::Osc1_FrequencyOffset,
                                   ModTarget::Osc1_HarmonicPhase, ModTarget::Osc1_HarmonicRandomize,
                                   ModTarget::Osc1_HarmonicCount,
                                   ModTarget::Osc1_OutputVolume, ModTarget::Osc1_OutputMute,
                                   ModTarget::Osc1_OutputPolarity, ModTarget::Osc1_OutputHardClip,
                                   ModTarget::Osc1_OutputSoftClip, ModTarget::Osc1_OutputAmpEnv,
                                   ModTarget::AmpEnv_Attack, ModTarget::AmpEnv_Hold, ModTarget::AmpEnv_Decay,
                                   ModTarget::AmpEnv_Sustain, ModTarget::AmpEnv_Release,
                                   ModTarget::AmpEnv_AttackTension, ModTarget::AmpEnv_DecayTension,
                                   ModTarget::AmpEnv_ReleaseTension,
                                   ModTarget::Lfo1_Rate, ModTarget::Lfo1_Timebase })
            numbers.push_back((int) target);

        for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
            for (const int number : blockNumbers(block))
                numbers.push_back(number);

        for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
            for (const int number : effectNumbers(slot))
                numbers.push_back(number);

        return numbers;
    }
};

static ModulationTargetsTests modulationTargetsTests;
