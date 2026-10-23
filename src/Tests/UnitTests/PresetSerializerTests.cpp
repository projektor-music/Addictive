/*
  ==============================================================================

    PresetSerializerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Presets/PresetFormat.h"
#include "Core/Presets/PresetSession.h"
#include "Core/Serialization/PresetSerializer.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers both serialization flavours as round trips, the stamp the processor writes, and the gate
    that refuses a newer or foreign preset.

    Constructs real processors, which is what makes the round trip meaningful -- the state under test
    is a genuine parameter tree rather than a hand-built one.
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

        beginTest("saved processor state is stamped global at the current format");
        {
            AddictiveAudioProcessor processor;
            const auto state = getStateTree(processor);

            expect(state.isValid(), "Saved state did not parse");
            expectEquals((int) state.getProperty(PresetFormat::formatProperty), PresetFormat::currentFormat);
            expectEquals(state.getProperty(PresetFormat::componentProperty).toString(), PresetFormat::globalComponentId);
            expectEquals(state.getProperty(PresetFormat::kindProperty).toString(), juce::String("global"));
            expectEquals((int) state.getProperty(PresetFormat::pluginVersionCodeProperty),
                         PresetFormat::currentPluginVersionCode());
        }

        beginTest("a state from a newer plugin version is refused and changes nothing");
        {
            AddictiveAudioProcessor source;
            setOctave(source.getParameterRegistry().getAudioProcessorValueTreeState(), 3);

            auto state = getStateTree(source);
            state.setProperty(PresetFormat::pluginVersionCodeProperty, PresetFormat::currentPluginVersionCode() + 1, nullptr);

            expect(PresetFormat::check(state, PresetFormat::globalComponentId) == PresetFormat::Verdict::NewerVersion,
                   "A newer version code did not check NewerVersion");

            AddictiveAudioProcessor destination;
            auto& destApvts = destination.getParameterRegistry().getAudioProcessorValueTreeState();
            setOctave(destApvts, -2);

            const auto packed = PresetSerializer::savePacked(state);
            destination.setStateInformation(packed.getData(), (int) packed.getSize());

            expectEquals(getOctave(destApvts), -2, "A refused state still changed a parameter");
        }

        beginTest("the preset session survives the host's save and load");
        {
            AddictiveAudioProcessor source;
            source.getPresetSession().set(PresetSession::overtoneKey, { "Pads/Glass.adpreset", "Glass" });

            juce::MemoryBlock block;
            source.getStateInformation(block);

            AddictiveAudioProcessor destination;
            destination.setStateInformation(block.getData(), (int) block.getSize());

            const auto entry = destination.getPresetSession().get(PresetSession::overtoneKey);
            expectEquals(entry.relativePath, juce::String("Pads/Glass.adpreset"));
            expectEquals(entry.displayName, juce::String("Glass"));
        }

        beginTest("an unstamped tree counts as global");
        {
            const juce::ValueTree unstamped { "PARAMETERS" };

            expect(PresetFormat::check(unstamped, PresetFormat::globalComponentId) == PresetFormat::Verdict::Loadable,
                   "An unstamped tree did not load as global");
            expect(PresetFormat::check(unstamped, "overtone") == PresetFormat::Verdict::WrongComponent,
                   "An unstamped tree loaded into a component");
        }
    }

private:
    static juce::ValueTree getStateTree(AddictiveAudioProcessor& processor)
    {
        juce::MemoryBlock block;
        processor.getStateInformation(block);
        return PresetSerializer::parsePacked(block.getData(), (int) block.getSize());
    }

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
