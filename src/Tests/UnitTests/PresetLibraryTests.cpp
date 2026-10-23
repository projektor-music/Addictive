/*
  ==============================================================================

    PresetLibraryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Presets/PresetLibrary.h"

//==============================================================================

/**
    Covers the preset library's file operations: listing order, naming, stepping and the write, read
    and rename round trip.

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
    }

private:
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
