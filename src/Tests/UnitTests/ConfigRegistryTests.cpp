/*
  ==============================================================================

    ConfigRegistryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Reflection/EnumNames.h"
#include "Core/Reflection/FieldTable.h"

#include <optional>
#include <vector>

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

        beginTest("every codec round-trips its own output");
        {
            expectRoundTrip(0.1f);
            expectRoundTrip(-3);
            expectRoundTrip(true);
            expectRoundTrip(juce::String("Name"));
            expectRoundTrip(juce::Colour(0x801A1A2Eu));
            expectRoundTrip(juce::Justification(juce::Justification::centredLeft));
            expectRoundTrip(std::vector<double> { 1.0, 2.5 });
            expectRoundTrip(std::optional<int>());
            expectRoundTrip(ConfigKeys::TextEntry_Margin);
        }

        beginTest("a codec refuses what is not its type");
        {
            expect(! FieldCodec<int>::parse("12px").has_value(), "12px is not an int");
            expect(! FieldCodec<float>::parse("1.2.3").has_value(), "1.2.3 is not a float");
            expect(! FieldCodec<bool>::parse("yes").has_value(), "yes is not a bool");
            expect(! FieldCodec<juce::Colour>::parse("#12345").has_value(), "five digits are not a colour");
            expect(! FieldCodec<std::vector<double>>::parse("[1, x]").has_value(), "x is not a number");
        }

        beginTest("a bounded member refuses a value outside its bounds and leaves the config alone");
        {
            BoundedConfig config;
            const auto field = Fields::member("size", &BoundedConfig::size, FieldBounds::nonNegative());

            expect(field.parse(config, "-1").failed(), "-1 is below the bound");
            expectEquals(config.size, 5);

            expect(field.parse(config, "7").wasOk(), "7 is inside the bound");
            expectEquals(config.size, 7);
        }
    }

private:
    /** A stand-in config with one bounded field. */
    struct BoundedConfig
    {
        int size = 5;
    };

    /** Expects `value` to print and parse back as itself. */
    template <typename T>
    void expectRoundTrip(const T& value)
    {
        const auto text = FieldCodec<T>::format(value);
        const auto parsed = FieldCodec<T>::parse(text);
        expect(parsed.has_value() && *parsed == value, text + " did not round-trip");
    }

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
