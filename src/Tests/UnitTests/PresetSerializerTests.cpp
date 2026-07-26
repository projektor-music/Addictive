/*
  ==============================================================================

    PresetSerializerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Serialization/PresetSerializer.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers both serialization flavours as round trips: a parameter value survives being written and
    read back, through packed binary and through plain-text XML alike.

    Constructs real processors, which is what makes the round trip meaningful -- the state under test
    is a genuine parameter tree rather than a hand-built one.

    Not covered, because none of it exists yet: version stamping, refusing a newer preset, section
    partitioning, or any failure path. Both load functions no-op silently on bad input, so a test for
    that would only assert that nothing happens.
*/
class PresetSerializerTests : public juce::UnitTest
{
public:
    PresetSerializerTests() : juce::UnitTest("PresetSerializer", "Core") {}

    void runTest() override
    {
        beginTest("packed binary XML round-trip reproduces the saved parameter value");
        {
            AddictiveAudioProcessor source;
            auto& sourceApvts = source.getParameterRegistry().getAudioProcessorValueTreeState();
            setOctave(sourceApvts, 3);

            const auto packed = PresetSerializer::savePacked(sourceApvts);

            AddictiveAudioProcessor destination;
            auto& destApvts = destination.getParameterRegistry().getAudioProcessorValueTreeState();
            PresetSerializer::loadPacked(destApvts, packed.getData(), (int) packed.getSize());

            expectEquals(getOctave(destApvts), 3, "Loaded APVTS did not reproduce the saved octave value");
        }

        beginTest("plain-text XML round-trip reproduces the saved parameter value");
        {
            AddictiveAudioProcessor source;
            auto& sourceApvts = source.getParameterRegistry().getAudioProcessorValueTreeState();
            setOctave(sourceApvts, -2);

            const auto file = juce::File::createTempFile(".xml");
            PresetSerializer::saveXmlFile(sourceApvts, file);

            AddictiveAudioProcessor destination;
            auto& destApvts = destination.getParameterRegistry().getAudioProcessorValueTreeState();
            PresetSerializer::loadXmlFile(destApvts, file);

            expectEquals(getOctave(destApvts), -2, "Loaded APVTS did not reproduce the saved octave value");

            file.deleteFile();
        }
    }

private:
    static void setOctave(juce::AudioProcessorValueTreeState& apvts, int value)
    {
        *dynamic_cast<juce::AudioParameterInt*>(apvts.getParameter(ParameterConfigs::octaveID)) = value;
    }

    static int getOctave(juce::AudioProcessorValueTreeState& apvts)
    {
        return *dynamic_cast<juce::AudioParameterInt*>(apvts.getParameter(ParameterConfigs::octaveID));
    }
};

static PresetSerializerTests presetSerializerTests;
