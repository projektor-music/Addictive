/*
  ==============================================================================

    ParameterRegistryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/ParameterConfigs.h"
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
            expectPresentation(processor, ParameterConfigs::ampEnvDecayID, "Decay", "ms", "500.00");
            expectPresentation(processor, ParameterConfigs::ampEnvReleaseID, "Release", "ms", "50.00");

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

        beginTest("harmonic names count partials from one where their IDs count from zero");
        {
            AddictiveAudioProcessor processor;

            // Phase only. The volume half of this case moved to EditableParameterTests on
            // 2026-08-28 with the array itself -- the rule outlived the parameters, so the
            // assertion had to follow it rather than be deleted with them.
            expectPresentation(processor, ParameterConfigs::harmonicPhaseID(0), "Harmonic 1 Phase", "", "0.500");

            // Index 6 is the partial named "Harmonic 7". That the name uses the displayed number
            // rather than the ID's is the check worth having.
            expectPresentation(processor, ParameterConfigs::harmonicPhaseID(6), "Harmonic 7 Phase", "", "0.500");

            const int last = Constants::harmonicAmount - 1;
            expectPresentation(processor, ParameterConfigs::harmonicPhaseID(last),
                               "Harmonic " + juce::String(last + 1) + " Phase", "", {});
        }

        beginTest("a note value typed into an envelope time resolves at the fallback tempo");
        {
            AddictiveAudioProcessor processor;

            // No host, so no playhead has ever been seen and 120 BPM is what a note value means.
            auto& attack = parameterFor(processor, ParameterConfigs::ampEnvAttackID);
            attack.setValueNotifyingHost(attack.getValueForText("1/8"));

            expectEquals(attack.getText(attack.getValue(), 0), juce::String("250.00"));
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
    }

private:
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
