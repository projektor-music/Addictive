/*
  ==============================================================================

    SkinManagerTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/ConfigRegistry.h"
#include "Graphics/Configs/SkinManager.h"

//==============================================================================

/**
    Pins a skin as the saved difference from the defaults: what a diff holds, and what a load resets.

    Every case starts from Default.json with the defaults captured there; the last case restores those
    defaults and the active skin name, since both are process-wide.
*/
class SkinManagerTests : public juce::UnitTest
{
public:
    SkinManagerTests() : juce::UnitTest("SkinManager", "Graphics") {}

    void runTest() override
    {
        auto& skins = SkinManager::getInstance();
        const auto originalActiveName = skins.getActiveSkinName();
        const auto folder = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SkinManagerTests");
        folder.deleteRecursively();

        beginTest("nothing differs at the defaults");
        {
            startFromDefaults();
            expectEquals(skins.countChangedValues(), 0);
        }

        beginTest("the diff holds exactly what changed");
        {
            startFromDefaults();
            setTop(7);
            setBackground("1A1A2E");

            const auto diff = skins.buildDiff();
            expectEquals(diff["Graphics"]["Configs"]["Edge"]["TextEntry_Margin"]["top"].toString(), juce::String("7"));
            expectEquals(diff["Graphics"]["Colours"]["Background_1"].toString(), juce::String("1A1A2E"));
            expectEquals(skins.countChangedValues(), 2);
        }

        beginTest("save then load round-trips");
        {
            startFromDefaults();
            setTop(7);
            setBackground("1A1A2E");

            const auto file = folder.getChildFile("RoundTrip.json");
            expect(skins.save(file), "save should succeed");
            expectEquals(skins.getActiveSkinName(), juce::String("RoundTrip"));

            skins.resetToDefaults();
            expectEquals(skins.countChangedValues(), 0);

            const auto result = skins.load(file);
            expect(result.readable, "the saved file should be readable");
            expectEquals(result.appliedCount, 2);
            expectEquals(top(), 7);
            expect(ColorManager::getInstance().get(ColorManager::Background_1) == juce::Colour(0xFF1A1A2Eu),
                   "the colour should be back");
        }

        beginTest("a load resets what the file does not mention");
        {
            startFromDefaults();
            const auto defaultTop = top();
            setTop(defaultTop + 3);

            const auto file = folder.getChildFile("ColourOnly.json");
            file.replaceWithText(R"({ "Graphics": { "Colours": { "Background_1": "1A1A2E" } } })");

            const auto result = skins.load(file);
            expect(result.readable, "the file should be readable");
            expectEquals(top(), defaultTop);
        }

        beginTest("a bad entry is refused and the rest still apply");
        {
            startFromDefaults();

            const auto file = folder.getChildFile("BadEntry.json");
            file.replaceWithText(R"({ "Graphics": { "Configs": { "Edge": { "TextEntry_Margin": { "top": "abc", "left": "5" } } } } })");

            const auto result = skins.load(file);
            expectEquals(result.rejected.size(), 1);
            expectEquals(result.appliedCount, 1);
            expectEquals(ConfigFactory::getInstance().getEdgeConfig(ConfigKeys::TextEntry_Margin).getLeft(), 5);
        }

        beginTest("an unreadable file changes nothing");
        {
            startFromDefaults();
            skins.setActiveSkinName("Before");
            const auto defaultTop = top();
            setTop(defaultTop + 3);

            const auto result = skins.load(folder.getChildFile("Missing.json"));
            expect(! result.readable, "a missing file is not readable");
            expectEquals(top(), defaultTop + 3);
            expectEquals(skins.getActiveSkinName(), juce::String("Before"));
        }

        beginTest("Default.json's own shape applies cleanly");
        {
            startFromDefaults();

            const auto result = skins.applyJson(juce::JSON::parse(defaultJson()));
            expect(result.readable, "Default.json is an object");
            expect(result.rejected.isEmpty(), result.rejected.joinIntoString("; "));
        }

        beginTest("the reference skin holds every default");
        {
            startFromDefaults();
            const auto defaultTop = top();
            setTop(defaultTop + 3);

            const auto file = folder.getChildFile("Reference").getChildFile("Default.json");
            expect(skins.installReferenceSkin(file), "the reference skin should be written");

            const auto parsed = juce::JSON::parse(file);
            expectEquals(parsed["Graphics"]["Configs"]["Edge"]["TextEntry_Margin"]["top"].toString(), juce::String(defaultTop));
            expect(parsed["Graphics"]["Colours"].hasProperty("Background_1"), "every colour is written");
        }

        beginTest("an existing reference skin is left alone");
        {
            const auto file = folder.getChildFile("Existing").getChildFile("Default.json");
            file.getParentDirectory().createDirectory();
            file.replaceWithText("{}");

            expect(skins.installReferenceSkin(file), "an existing file counts as installed");
            expectEquals(file.loadFileAsString(), juce::String("{}"));
        }

        skins.resetToDefaults();
        skins.setActiveSkinName(originalActiveName);
        folder.deleteRecursively();
    }

private:
    /** The embedded default skin's text. */
    static juce::String defaultJson()
    {
        return juce::String(BinaryData::Default_json, BinaryData::Default_jsonSize);
    }

    /** Puts every value back at Default.json's and captures that as the defaults. */
    static void startFromDefaults()
    {
        auto& skins = SkinManager::getInstance();

        // A previous case's defaults are reset to first, since Default.json alone never touches the configs.
        skins.resetToDefaults();
        ColorManager::getInstance().loadFromString(defaultJson());
        skins.captureDefaults();
    }

    /** TextEntry_Margin's current top. */
    static int top()
    {
        return ConfigFactory::getInstance().getEdgeConfig(ConfigKeys::TextEntry_Margin).getTop();
    }

    /** Writes TextEntry_Margin's top through the registry. */
    void setTop(int value)
    {
        auto& registry = ConfigRegistry::getInstance();
        const auto path = registry.parsePath("Edge.TextEntry_Margin.top").path;
        expect(path.has_value() && registry.set(*path, juce::String(value)).ok, "top should be writable");
    }

    /** Writes Background_1 through the registry. */
    void setBackground(const juce::String& hex)
    {
        auto& registry = ConfigRegistry::getInstance();
        const auto path = registry.parsePath("Color.Background_1").path;
        expect(path.has_value() && registry.set(*path, hex).ok, "Background_1 should be writable");
    }
};

static SkinManagerTests skinManagerTests;
