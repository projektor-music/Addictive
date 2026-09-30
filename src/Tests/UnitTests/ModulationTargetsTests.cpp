/*
  ==============================================================================

    ModulationTargetsTests.cpp
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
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

        beginTest("the last block's last parameter is the largest number the list produces");
        {
            const auto largest = ModulationTargets::insertParamTarget(ParameterConfigs::insertBlockCount - 1,
                                                                      ParameterConfigs::insertParamCount - 1);

            expectEquals((int) largest, ModulationTargets::largestTargetNumber);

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

    /**
        Every number the list can produce, the hand-written enumerators and the computed insert ones.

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
                                   ModTarget::Osc1_OutputSoftClip,
                                   ModTarget::AmpEnv_Attack, ModTarget::AmpEnv_Hold, ModTarget::AmpEnv_Decay,
                                   ModTarget::AmpEnv_Sustain, ModTarget::AmpEnv_Release,
                                   ModTarget::AmpEnv_AttackTension, ModTarget::AmpEnv_DecayTension,
                                   ModTarget::AmpEnv_ReleaseTension,
                                   ModTarget::Lfo1_Rate, ModTarget::Lfo1_Timebase })
            numbers.push_back((int) target);

        for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
            for (const int number : blockNumbers(block))
                numbers.push_back(number);

        return numbers;
    }
};

static ModulationTargetsTests modulationTargetsTests;
