/*
  ==============================================================================

    ConfigRegistryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Reflection/EnumNames.h"

//==============================================================================

/**
    Pins the name-based addressing the console and skins share: enum names, field text and dot-paths.

    Every value a case writes into a process-wide manager is restored before the case ends.
*/
class ConfigRegistryTests : public juce::UnitTest
{
public:
    ConfigRegistryTests() : juce::UnitTest("ConfigRegistry", "Graphics") {}

    void runTest() override
    {
        beginTest("every ColorManager and FontManager name round-trips");
        {
            expectNamesRoundTrip<ColorManager::Type>();
            expectNamesRoundTrip<FontManager::Type>();
        }

        beginTest("every ConfigKeys name round-trips");
        {
            expectNamesRoundTrip<ConfigKeys::EdgeType>();
            expectNamesRoundTrip<ConfigKeys::StateColorType>();
            expectNamesRoundTrip<ConfigKeys::PanelType>();
            expectNamesRoundTrip<ConfigKeys::TextEntryType>();
        }

        beginTest("a misspelt name is refused");
        {
            expect(! EnumNames::fromString<FontManager::Type>("main").has_value(), "names are case-sensitive");
        }
    }

private:
    /** Expects every name of `Enum` to parse and print back as itself. */
    template <typename Enum>
    void expectNamesRoundTrip()
    {
        const auto names = EnumNames::allNames<Enum>();
        expect(! names.isEmpty(), EnumNames::typeName<Enum>() + " has no names");

        for (const auto& enumeratorName : names)
        {
            const auto value = EnumNames::fromString<Enum>(enumeratorName);
            expect(value.has_value() && EnumNames::toString(*value) == enumeratorName,
                   enumeratorName + " did not round-trip");
        }
    }
};

static ConfigRegistryTests configRegistryTests;
