/*
  ==============================================================================

    PresetLibraryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Parameters/EffectConfigs.h"
#include "Core/Parameters/ParameterConfigs.h"
#include "Core/Presets/PresetController.h"
#include "Core/Presets/PresetLibrary.h"
#include "PluginProcessor.h"

//==============================================================================

/**
    Covers the preset library's file operations -- listing order, naming, stepping and the write, read
    and rename round trip -- and the controller, the library's only caller, against a real processor.

    Each test runs against a fresh temporary root, deleted at the end, so the developer's real
    Documents folder is never touched.
*/
class PresetLibraryTests : public juce::UnitTest
{
public:
    PresetLibraryTests() : juce::UnitTest("PresetLibrary", "Core") {}

    void runTest() override
    {
        beginTest("sub-folders list before files, each sorted case-insensitively");
        {
            const auto root = makeRoot();
            const PresetLibrary library(root, "Global");
            touch(library, "b.addictive");
            touch(library, "A.addictive");
            touch(library, "Z/c.addictive");

            expectEquals(library.list().joinIntoString("|"), juce::String("Z/c.addictive|A.addictive|b.addictive"));

            root.deleteRecursively();
        }

        beginTest("a taken name is numbered");
        {
            const auto root = makeRoot();
            const PresetLibrary library(root, "Global");

            touch(library, "Bass.addictive");
            expectEquals(library.uniquePath("", "Bass"), juce::String("Bass 2.addictive"));

            touch(library, "Bass 2.addictive");
            expectEquals(library.uniquePath("", "Bass"), juce::String("Bass 3.addictive"));

            root.deleteRecursively();
        }

        beginTest("a blank name becomes Untitled");
        {
            const auto root = makeRoot();
            const PresetLibrary library(root, "Global");

            expectEquals(library.uniquePath("", "  "), juce::String("Untitled.addictive"));

            root.deleteRecursively();
        }

        beginTest("stepping wraps at both ends and starts from the first for an unknown path");
        {
            const auto root = makeRoot();
            const PresetLibrary library(root, "Global");
            touch(library, "a.addictive");
            touch(library, "b.addictive");

            expectEquals(library.step("b.addictive", 1), juce::String("a.addictive"));
            expectEquals(library.step("a.addictive", -1), juce::String("b.addictive"));
            expectEquals(library.step("missing.addictive", 1), juce::String("a.addictive"));

            root.deleteRecursively();
        }

        beginTest("rename onto a taken name numbers it, and a written tree reads back");
        {
            const auto root = makeRoot();
            const PresetLibrary library(root, "Global");

            juce::ValueTree state("PARAMETERS");
            state.setProperty("probe", 7, nullptr);

            expect(library.write("Lead.addictive", state));
            expect(library.write("Pad.addictive", state));
            expect(library.read("Lead.addictive").isEquivalentTo(state), "the written tree did not read back");

            expectEquals(library.rename("Pad.addictive", "Lead"), juce::String("Lead 2.addictive"));
            expect(! library.fileFor("Pad.addictive").exists(), "the renamed file stayed in place");

            root.deleteRecursively();
        }

        beginTest("a saved preset is clean until a value moves, and clean again when it moves back");
        {
            const auto root = makeRoot();
            AddictiveAudioProcessor processor;
            auto controller = makeController(processor, root);

            expect(controller.saveAs("Lead"));
            expect(! controller.isModified(), "a fresh save reads as modified");

            setOctave(processor, 2);
            expect(controller.isModified(), "a moved value does not read as modified");

            setOctave(processor, 0);
            expect(! controller.isModified(), "a value moved back still reads as modified");

            root.deleteRecursively();
        }

        beginTest("view-only values never mark a saved preset modified");
        {
            const auto root = makeRoot();
            AddictiveAudioProcessor processor;
            auto controller = makeController(processor, root);
            auto& domainState = processor.getDomainStateRegistry();

            expect(controller.saveAs("Lead"));

            setZoom(processor, 1.5f);
            domainState.set(domainState.resolve(EffectConfigs::positionID), 0, 40.0f, 0);
            auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
            apvts.getParameter(ParameterConfigs::modWheelID)->setValueNotifyingHost(0.7f);
            expect(! controller.isModified(), "a view-only value marked the preset modified");

            setOctave(processor, 2);
            expect(controller.isModified(), "a moved value does not read as modified");

            root.deleteRecursively();
        }

        beginTest("a view-only value still saves and loads");
        {
            const auto root = makeRoot();
            AddictiveAudioProcessor processor;
            auto controller = makeController(processor, root);
            auto& domainState = processor.getDomainStateRegistry();
            const auto view = domainState.resolve(EffectConfigs::viewID);

            setZoom(processor, 1.5f);
            expect(controller.saveAs("Lead"));
            setZoom(processor, 1.0f);

            expect(controller.load("Lead.addictive"));
            expectWithinAbsoluteError(domainState.get(view, 0, EffectConfigs::viewZoomLane), 1.5f, 1.0e-6f);

            root.deleteRecursively();
        }

        beginTest("loading a saved preset restores a changed value");
        {
            const auto root = makeRoot();
            AddictiveAudioProcessor processor;
            auto controller = makeController(processor, root);

            setOctave(processor, 1);
            expect(controller.saveAs("Lead"));
            setOctave(processor, -3);

            expect(controller.load("Lead.addictive"));
            expectEquals(getOctave(processor), 1);

            root.deleteRecursively();
        }

        beginTest("deleting the current preset leaves it Untitled with no file");
        {
            const auto root = makeRoot();
            AddictiveAudioProcessor processor;
            auto controller = makeController(processor, root);

            expect(controller.saveAs("Lead"));
            expect(controller.remove());

            expectEquals(controller.getCurrent().displayName, juce::String("Untitled"));
            expect(controller.getCurrent().relativePath.isEmpty());
            expect(! controller.getLibrary().list().contains("Lead.addictive"), "the deleted file is still listed");

            root.deleteRecursively();
        }
    }

private:
    static PresetController makeController(AddictiveAudioProcessor& processor, const juce::File& root)
    {
        return { processor.getGlobalPresetTarget(), PresetLibrary(root, "Global"), processor.getPresetSession(),
                 PresetSession::globalKey };
    }

    static void setOctave(AddictiveAudioProcessor& processor, const int value)
    {
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
        *dynamic_cast<juce::AudioParameterInt*>(apvts.getParameter(ParameterConfigs::octaveID)) = value;
    }

    static void setZoom(AddictiveAudioProcessor& processor, const float zoom)
    {
        auto& domainState = processor.getDomainStateRegistry();
        domainState.set(domainState.resolve(EffectConfigs::viewID), 0, zoom, EffectConfigs::viewZoomLane);
    }

    static int getOctave(AddictiveAudioProcessor& processor)
    {
        auto& apvts = processor.getParameterRegistry().getAudioProcessorValueTreeState();
        return *dynamic_cast<juce::AudioParameterInt*>(apvts.getParameter(ParameterConfigs::octaveID));
    }

    static juce::File makeRoot()
    {
        return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(juce::Uuid().toString());
    }

    static void touch(const PresetLibrary& library, const juce::String& relativePath)
    {
        const auto file = library.fileFor(relativePath);
        file.getParentDirectory().createDirectory();
        file.create();
    }
};

static PresetLibraryTests presetLibraryTests;
