/*
  ==============================================================================

    PresetSerializerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Presets/PresetFormat.h"
#include "Core/Presets/PresetSession.h"
#include "Core/Presets/ScopePresetTarget.h"
#include "Core/Parameters/DomainStateConfigs.h"
#include "Core/Parameters/EffectParameterSpecs.h"
#include "Effects/Patch/EffectPresetTarget.h"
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

        beginTest("an Overtone preset restores its parameters and its domain state");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            auto target = makeOvertoneTarget(processor);

            auto* volume = apvts.getParameter(ParameterConfigs::oscVolumeID);
            const auto harmonic = domainState.resolve(DomainStateConfigs::harmonicVolumeID);
            volume->setValueNotifyingHost(0.25f);
            domainState.set(harmonic, 3, 0.5f);

            const auto state = target.capture();

            volume->setValueNotifyingHost(0.75f);
            domainState.set(harmonic, 3, 0.1f);

            target.apply(state);

            expectWithinAbsoluteError(volume->getValue(), 0.25f, 0.0001f, "the generator parameter did not come back");
            expectEquals(domainState.get(harmonic, 3), 0.5f, "the harmonic entry did not come back");
        }

        beginTest("a Modulation preset leaves the assignments alone");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            ScopePresetTarget target(processor.getParameterRegistry(), domainState, ParameterScope::Modulation,
                                     "modulation", "Modulation", { DomainStateConfigs::modAssignmentID });

            const auto state = target.capture();

            const auto assignments = domainState.resolve(DomainStateConfigs::modAssignmentID);
            domainState.setActiveCount(assignments, 1);

            target.apply(state);

            expectEquals(domainState.getActiveCount(assignments), 1, "a dock preset touched the assignments");
            expect(PresetFormat::check(state, "overtone") == PresetFormat::Verdict::WrongComponent,
                   "a modulation preset passed the overtone gate");
        }

        beginTest("an effect preset moves between instances of one type and leaves bypass alone");
        {
            AddictiveAudioProcessor processor;
            auto& patch = processor.getEffectsPatch();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            const auto first = patch.add(EffectType::Reverb, {});
            const auto second = patch.add(EffectType::Reverb, {});

            auto* firstParameter = apvts.getParameter(EffectParameterSpecs::parameterId(first, 0));
            auto* secondParameter = apvts.getParameter(EffectParameterSpecs::parameterId(second, 0));
            firstParameter->setValueNotifyingHost(0.3f);
            patch.setMode(first, (int) ReverbMode::Plate);
            patch.setBypassed(second, true);

            EffectPresetTarget source(patch, processor.getParameterRegistry(), processor.getDomainStateRegistry(), first);
            EffectPresetTarget destination(patch, processor.getParameterRegistry(), processor.getDomainStateRegistry(), second);

            const auto state = source.capture();
            destination.apply(state);

            expectWithinAbsoluteError(secondParameter->getValue(), firstParameter->getValue(), 0.0001f,
                                      "the parameter did not move across");
            expectEquals(patch.getMode(second), (int) ReverbMode::Plate, "the mode did not move across");
            expect(patch.isBypassed(second), "an effect preset touched bypass");
            expect(PresetFormat::check(state, "effect.delay") == PresetFormat::Verdict::WrongComponent,
                   "a reverb preset passed the delay gate");
        }

        beginTest("a preset captured from generator 3 applies to generator 1 and restores every value");
        {
            AddictiveAudioProcessor processor;
            auto& domainState = processor.getDomainStateRegistry();
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();

            const auto targetFor = [&processor, &domainState](const int generator)
            {
                return ScopePresetTarget(processor.getParameterRegistry(), domainState, oscillatorScope(generator),
                                         "overtone", "Overtone", {}, {},
                                         [](const juce::String& id) { return ParameterConfigs::firstGeneratorID(id); });
            };

            auto third = targetFor(2);
            auto first = targetFor(0);

            auto* octave = apvts.getParameter(ParameterConfigs::generatorID(2, ParameterConfigs::octaveID));
            octave->setValueNotifyingHost(octave->convertTo0to1(2.0f));
            domainState.set(domainState.resolve(DomainStateConfigs::generatorEntryID(2, DomainStateConfigs::harmonicVolumeID)), 3, 0.25f);
            domainState.set(domainState.resolve(DomainStateConfigs::generatorEntryID(2, DomainStateConfigs::chainOccupantID)), 1, 1.0f);

            std::vector<float> captured, loaded;
            third.readOwnedValues(captured);

            first.apply(third.capture());
            first.readOwnedValues(loaded);

            expectEquals(apvts.getRawParameterValue(ParameterConfigs::octaveID)->load(), 2.0f);
            expectEquals(domainState.get(domainState.resolve(DomainStateConfigs::harmonicVolumeID), 3), 0.25f);
            expectEquals(domainState.get(domainState.resolve(DomainStateConfigs::chainOccupantID), 1), 1.0f);

            // Generator 1 alone holds the shared scale entries, which sit past everything compared here.
            expect(loaded.size() >= captured.size());

            const auto parameters = processor.getParameterRegistry().getParameterIds(ParameterScope::Oscillator3).size();

            for (int index = 0; index < parameters; ++index)
                expectEquals(loaded[(size_t) index], captured[(size_t) index]);
        }

        beginTest("firstGeneratorID inverts generatorID");
        {
            for (const auto& id : { ParameterConfigs::octaveID, ParameterConfigs::oscVolumeID, ParameterConfigs::basicsPhaseID,
                                    ParameterConfigs::insertParamID(2, 3), DomainStateConfigs::oscMuteID,
                                    DomainStateConfigs::chainOrderID, DomainStateConfigs::harmonicVolumeID })
                for (int generator = 0; generator < Constants::generatorSlotCount; ++generator)
                    expectEquals(ParameterConfigs::firstGeneratorID(ParameterConfigs::generatorID(generator, id)), id);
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
    static ScopePresetTarget makeOvertoneTarget(AddictiveAudioProcessor& processor)
    {
        return { processor.getParameterRegistry(), processor.getDomainStateRegistry(), ParameterScope::Oscillator1,
                 "overtone", "Overtone", {} };
    }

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
