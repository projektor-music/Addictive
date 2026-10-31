/*
  ==============================================================================

    ParameterRegistryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Parameters/ParameterScope.h"
#include "Core/Util/Constants.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers what the registry says about its parameters, which is the half of it no other suite sees.

    ParameterFormatsTests proves the grammar; PresetSerializerTests proves a value survives a save.
    Neither notices if a parameter was handed the wrong unit -- a decibel level formatted as a time
    still parses, still saves, and still sounds identical. The only thing that catches it is asking
    each parameter what it calls itself and what it prints, which is what this does.

    Every assertion here is on presentation. Ranges, defaults and values are deliberately untouched,
    because none of them moved: the null tests are what hold that, bit for bit.
*/
class ParameterRegistryTests : public juce::UnitTest
{
public:
    ParameterRegistryTests() : juce::UnitTest("ParameterRegistry", "Core") {}

    void runTest() override
    {
        beginTest("no parameter is left showing its raw ID as its name");
        {
            AddictiveAudioProcessor processor;

            // The defect this whole presentation layer started from: a host's automation list read
            // "harmonic_7_volume" and "ampEnvAttack", because the ID was being passed as the name.
            for (auto* parameter : processor.getParameters())
                if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter))
                    expect(withID->getName(256) != withID->getParameterID(),
                           "still named after its ID: " + withID->getParameterID());
        }

        beginTest("the envelope prints times in milliseconds and its level in decibels");
        {
            AddictiveAudioProcessor processor;

            expectPresentation(processor, ParameterConfigs::ampEnvAttackID, "Attack", "ms", "2.00");
            expectPresentation(processor, ParameterConfigs::ampEnvHoldID, "Hold", "ms", "0.00");
            expectPresentation(processor, ParameterConfigs::ampEnvDecayID, "Decay", "ms", "500");
            expectPresentation(processor, ParameterConfigs::ampEnvReleaseID, "Release", "ms", "50.0");

            // The other half of the defect: the card printed "-12.0" where it meant decibels, and
            // sustain is the one parameter in the group that is a level rather than a duration.
            expectPresentation(processor, ParameterConfigs::ampEnvSustainID, "Sustain", "dB", "0.00");
        }

        beginTest("the three tensions are unitless and named for what they do");
        {
            AddictiveAudioProcessor processor;

            expectPresentation(processor, ParameterConfigs::ampEnvAttackTensionID, "Attack Curve", "", "0.500");
            expectPresentation(processor, ParameterConfigs::ampEnvDecayTensionID, "Decay Curve", "", "0.500");
            expectPresentation(processor, ParameterConfigs::ampEnvReleaseTensionID, "Release Curve", "", "0.500");
        }

        beginTest("the tuning group carries one unit each, three of them integer");
        {
            AddictiveAudioProcessor processor;

            expectPresentation(processor, ParameterConfigs::octaveID, "Octave", "oct", "0");
            expectPresentation(processor, ParameterConfigs::semitoneID, "Semitone", "st", "0");
            expectPresentation(processor, ParameterConfigs::centID, "Cent", "ct", "0");
            expectPresentation(processor, ParameterConfigs::frequencyOffsetID, "Frequency Offset", "Hz", "0");

            // The one float in the group, and the reason it is one: pitch slides continuously here
            // where the other three step.
            expectPresentation(processor, ParameterConfigs::coarsePitchID, "Coarse Pitch", "st", "0.00");
        }

        // The harmonic-naming case that used to sit here is gone from this suite entirely, in two
        // steps: the volume half on 2026-08-28 with the volume array, the phase half in the same
        // week with the phase array. Both now live in EditableParameterTests, asserted against the
        // adapters that carry those names. The rule outlived the parameters, so the assertions
        // followed it rather than being deleted with them.

        beginTest("a note value typed into an envelope time resolves at the fallback tempo");
        {
            AddictiveAudioProcessor processor;

            // No host, so no playhead has ever been seen and 120 BPM is what a note value means.
            auto& attack = parameterFor(processor, ParameterConfigs::ampEnvAttackID);
            attack.setValueNotifyingHost(attack.getValueForText("1/8"));

            expectEquals(attack.getText(attack.getValue(), 0), juce::String("250"));
        }

        beginTest("text a parameter cannot read leaves it exactly where it was");
        {
            AddictiveAudioProcessor processor;

            auto& sustain = parameterFor(processor, ParameterConfigs::ampEnvSustainID);
            sustain.setValueNotifyingHost(sustain.getValueForText("-6"));
            const juce::String before = sustain.getText(sustain.getValue(), 0);

            // A note value is meaningless on a level, so this is a refusal like any other typo --
            // and a refusal must not answer with the range floor, which here is silence.
            sustain.setValueNotifyingHost(sustain.getValueForText("1/8"));
            expectEquals(sustain.getText(sustain.getValue(), 0), before);

            sustain.setValueNotifyingHost(sustain.getValueForText("quiet please"));
            expectEquals(sustain.getText(sustain.getValue(), 0), before);
        }

        beginTest("every registered parameter has a scope");
        {
            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();

            // What catches a push_back() that went round the helper: the parameter exists, the host
            // lists it, and nothing else in the plugin would ever notice it belongs to no component.
            for (auto* parameter : processor.getParameters())
                if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter))
                    expect(registry.getScope(withID->getParameterID()).has_value(),
                           "no scope declared for " + withID->getParameterID());

            expect(! registry.getScope("not_a_parameter").has_value(),
                   "an unknown ID must answer nothing rather than a scope");
        }

        beginTest("the amp envelope is Modulation and everything else is Oscillator1");
        {
            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();

            // Stated as literals so a later re-assignment is a deliberate edit here rather than a
            // drift nothing reports.
            for (const auto& parameterID : { ParameterConfigs::ampEnvAttackID,
                                             ParameterConfigs::ampEnvHoldID,
                                             ParameterConfigs::ampEnvDecayID,
                                             ParameterConfigs::ampEnvSustainID,
                                             ParameterConfigs::ampEnvReleaseID,
                                             ParameterConfigs::ampEnvAttackTensionID,
                                             ParameterConfigs::ampEnvDecayTensionID,
                                             ParameterConfigs::ampEnvReleaseTensionID })
                expect(registry.getScope(parameterID) == ParameterScope::Modulation,
                       parameterID + " is not the modulation dock's");

            for (int instance = 0; instance < Constants::modulatorInstanceCap; ++instance)
                for (const auto& parameterID : { ParameterConfigs::envAttackID(instance),
                                                 ParameterConfigs::envHoldID(instance),
                                                 ParameterConfigs::envDecayID(instance),
                                                 ParameterConfigs::envSustainID(instance),
                                                 ParameterConfigs::envReleaseID(instance),
                                                 ParameterConfigs::envAttackTensionID(instance),
                                                 ParameterConfigs::envDecayTensionID(instance),
                                                 ParameterConfigs::envReleaseTensionID(instance) })
                    expect(registry.getScope(parameterID) == ParameterScope::Modulation,
                           parameterID + " is not the modulation dock's");

            expectEquals(ParameterConfigs::envSustainID(7), juce::String("env8Sustain"));
            expectEquals(registry.getAudioProcessorValueTreeState().getRawParameterValue("env8Sustain")->load(), 0.0f);

            for (const auto& parameterID : { ParameterConfigs::octaveID,
                                             ParameterConfigs::semitoneID,
                                             ParameterConfigs::centID,
                                             ParameterConfigs::coarsePitchID,
                                             ParameterConfigs::frequencyOffsetID,
                                             ParameterConfigs::oscVolumeID,
                                             ParameterConfigs::basicsPhaseID,
                                             ParameterConfigs::basicsRandomizeID,
                                             ParameterConfigs::basicsCountID })
                expect(registry.getScope(parameterID) == ParameterScope::Oscillator1,
                       parameterID + " is not the generator's");

            for (int block = 0; block < ParameterConfigs::insertBlockCount; ++block)
            {
                expect(registry.getScope(ParameterConfigs::insertDepthVolumeID(block))
                           == ParameterScope::Oscillator1);

                for (int index = 0; index < ParameterConfigs::insertParamCount; ++index)
                    expect(registry.getScope(ParameterConfigs::insertParamID(block, index))
                               == ParameterScope::Oscillator1,
                           "block " + juce::String(block + 1) + " parameter " + juce::String(index)
                               + " is not the generator's");
            }
        }

        beginTest("every generator has its own names, and generator 1 keeps the frozen ones");
        {
            expectEquals(ParameterConfigs::generatorID(0, ParameterConfigs::octaveID), juce::String("octave"));
            expectEquals(ParameterConfigs::generatorID(2, ParameterConfigs::octaveID), juce::String("osc3_octave"));
            expectEquals(ParameterConfigs::generatorID(2, ParameterConfigs::insertParamID(0, 0)), juce::String("osc3_ins1_p1"));
            expectEquals(ParameterConfigs::insertParamID(2, 0, 0), juce::String("osc3_ins1_p1"));
            expectEquals(ParameterConfigs::generatorDisplayName(2, "Octave"), juce::String("Osc 3 Octave"));
            expectEquals(ParameterConfigs::generatorDisplayName(0, "Octave"), juce::String("Octave"));

            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();

            juce::StringArray ids;

            for (auto* parameter : processor.getParameters())
                if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter))
                    ids.add(withID->getParameterID());

            const int total = ids.size();
            ids.removeDuplicates(false);
            expectEquals(ids.size(), total, "two parameters share an ID");

            for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
            {
                const auto scope = oscillatorScope(generator);

                expect(registry.getScope(ParameterConfigs::generatorID(generator, ParameterConfigs::octaveID)) == scope);
                expect(registry.getScope(ParameterConfigs::generatorID(generator, ParameterConfigs::oscVolumeID)) == scope);
                expect(registry.getScope(ParameterConfigs::insertParamID(generator, 4, 4)) == scope);
                expect(registry.getParameterIds(scope).size() == registry.getParameterIds(ParameterScope::Oscillator1).size(),
                       "generator " + juce::String(generator + 1) + " does not hold a full set");
            }
        }

        beginTest("every effect instance owns its own parameters and cable gains");
        {
            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();

            // Walked over every slot rather than sampled, because a slot whose loop bound is off by
            // one would be the one a sample skips.
            const auto expectEffectParameter = [this, &registry](const juce::String& parameterID)
            {
                expect(registry.getRawParameterPointer(parameterID) != nullptr, parameterID + " is not registered");
                expect(registry.getScope(parameterID) == ParameterScope::Effects, parameterID + " is not the Effects tab's");
            };

            for (int slot = 0; slot < EffectConfigs::slotCount; ++slot)
            {
                const auto type = EffectConfigs::typeOfSlot(slot);
                const auto& info = EffectConfigs::info(type);

                for (int index = 0; index < (int) EffectParameterSpecs::specsFor(type).size(); ++index)
                    expectEffectParameter(EffectParameterSpecs::parameterId(slot, index));

                for (int cable = 0; cable < EffectConfigs::cablesPerNode; ++cable)
                {
                    for (int node = 0; node < info.inputNodes; ++node)
                        expectEffectParameter(EffectParameterSpecs::cableGainId(slot, false, node, cable));

                    for (int node = 0; node < info.outputNodes; ++node)
                        expectEffectParameter(EffectParameterSpecs::cableGainId(slot, true, node, cable));
                }
            }
        }

        beginTest("resetting a scope leaves other scopes untouched");
        {
            AddictiveAudioProcessor processor;
            auto& registry = processor.getParameterRegistry();

            auto& attack = parameterFor(processor, ParameterConfigs::ampEnvAttackID);
            auto& octave = parameterFor(processor, ParameterConfigs::octaveID);

            // Both moved away from their own defaults first, because a check that compares values
            // cannot see a write of the value already present.
            moveAwayFromDefault(attack);
            moveAwayFromDefault(octave);

            const float movedAttack = attack.getValue();

            registry.resetScopeToDefault(ParameterScope::Oscillator1);

            expectWithinAbsoluteError(octave.getValue(), octave.getDefaultValue(), 1.0e-6f,
                                      "the generator's octave did not go back");
            expectWithinAbsoluteError(attack.getValue(), movedAttack, 1.0e-6f,
                                      "the envelope's attack was not the generator's to reset");
        }

        beginTest("resetting every scope in turn equals resetAllToDefault");
        {
            AddictiveAudioProcessor byScope;
            AddictiveAudioProcessor byWhole;

            for (auto* parameter : byScope.getParameters())
                moveAwayFromDefault(*parameter);

            for (auto* parameter : byWhole.getParameters())
                moveAwayFromDefault(*parameter);

            for (const auto scope : allScopes)
                byScope.getParameterRegistry().resetScopeToDefault(scope);

            byWhole.getParameterRegistry().resetAllToDefault();

            // Walked rather than listed, so a parameter added to a scope that is never reset fails
            // here instead of going unnoticed.
            for (int index = 0; index < byScope.getParameters().size(); ++index)
            {
                auto* scoped = byScope.getParameters()[index];
                auto* whole = byWhole.getParameters()[index];

                expectWithinAbsoluteError(scoped->getValue(), whole->getValue(), 1.0e-6f,
                                          scoped->getName(256) + " was left outside every scope");
                expectWithinAbsoluteError(scoped->getValue(), scoped->getDefaultValue(), 1.0e-6f,
                                          scoped->getName(256) + " is not at its default");
            }
        }
    }

private:
    // Every scope, listed because nothing in the enum enumerates itself. An enumerator added
    // without a line here makes the exhaustiveness case above test a partition it no longer covers.
    static constexpr ParameterScope allScopes[] { ParameterScope::Global,
                                                  ParameterScope::Oscillator1, ParameterScope::Oscillator2,
                                                  ParameterScope::Oscillator3, ParameterScope::Oscillator4,
                                                  ParameterScope::Oscillator5, ParameterScope::Oscillator6,
                                                  ParameterScope::Oscillator7, ParameterScope::Oscillator8,
                                                  ParameterScope::Modulation,
                                                  ParameterScope::Effects,
                                                  ParameterScope::Mix };

    /**
        Moves a parameter to a normalised value that is not its default, so a later "nothing wrote
        here" comparison has something to see.

        Picks the far end of the normalised range from wherever the default sits, which is the only
        choice that works regardless of the parameter's skew, step or kind.
    */
    static void moveAwayFromDefault(juce::AudioProcessorParameter& parameter)
    {
        parameter.setValueNotifyingHost(parameter.getDefaultValue() > 0.5f ? 0.0f : 1.0f);
    }

    /** The parameter registered under `parameterID`, as a host sees it. Fails the test if there is none. */
    juce::AudioProcessorParameter& parameterFor(AddictiveAudioProcessor& processor, const juce::String& parameterID)
    {
        for (auto* parameter : processor.getParameters())
            if (auto* withID = dynamic_cast<juce::AudioProcessorParameterWithID*>(parameter))
                if (withID->getParameterID() == parameterID)
                    return *parameter;

        // Never reached in a passing run; returning the first parameter keeps the signature a
        // reference so every call site stays readable.
        expect(false, "no parameter registered under " + parameterID);

        return *processor.getParameters().getFirst();
    }

    /**
        Asserts a parameter's display name, unit suffix, and the text it prints at its default.

        @param processor   the processor holding the registry.
        @param parameterID the ID to look the parameter up by.
        @param displayName the name a host should list it under.
        @param label       the unit suffix, empty for a unitless parameter.
        @param text        what it prints at its current value; empty skips the check, for values
                           whose default is not worth restating.
    */
    void expectPresentation(AddictiveAudioProcessor& processor,
                            const juce::String& parameterID,
                            const juce::String& displayName,
                            const juce::String& label,
                            const juce::String& text)
    {
        auto& parameter = parameterFor(processor, parameterID);

        expectEquals(parameter.getName(256), displayName, "wrong name for " + parameterID);
        expectEquals(parameter.getLabel(), label, "wrong unit for " + parameterID);

        if (text.isNotEmpty())
            expectEquals(parameter.getText(parameter.getValue(), 0), text, "wrong text for " + parameterID);
    }
};

static ParameterRegistryTests parameterRegistryTests;
