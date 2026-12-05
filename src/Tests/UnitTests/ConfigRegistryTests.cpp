/*
  ==============================================================================

    ConfigRegistryTests.cpp

  ==============================================================================
*/

#include <JuceHeader.h>

#include "Core/Reflection/EnumNames.h"
#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/ConfigRegistry.h"

#include <limits>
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

        beginTest("the stream path for libraries without floating-point charconv round-trips and refuses what charconv refuses");
        {
            for (const float value : { 0.1f, -3.25f, 1.0e-5f, 123456.79f, std::numeric_limits<float>::max(), std::numeric_limits<float>::denorm_min() })
                expect(NumberCodec::parseThroughStream<float>(NumberCodec::formatThroughStream(value).toStdString()) == value,
                       "float " + NumberCodec::format(value) + " reads back changed");

            for (const double value : { 0.1, -3.25, 1.0e-300, 2.0 / 3.0, std::numeric_limits<double>::max() })
                expect(NumberCodec::parseThroughStream<double>(NumberCodec::formatThroughStream(value).toStdString()) == value,
                       "double " + NumberCodec::format(value) + " reads back changed");

            expectEquals(NumberCodec::formatThroughStream(0.1f), juce::String("0.1"));
            expectEquals(NumberCodec::formatThroughStream(-3.25), juce::String("-3.25"));

            for (const char* text : { "1.2.3", "12px", "+1", " 1", "" })
                expect(! NumberCodec::parseThroughStream<double>(text).has_value(), juce::String("accepted ") + text);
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

        auto& registry = ConfigRegistry::getInstance();
        auto& factory = ConfigFactory::getInstance();

        beginTest("every path reads a value");
        {
            const auto paths = registry.getAllPaths();
            expect(! paths.isEmpty(), "there should be addressable paths");

            for (const auto& text : paths)
                expect(registry.get(parse(text)).has_value(), text + " has no value");
        }

        beginTest("writing every path's own value back changes nothing");
        {
            for (const auto& text : registry.getAllPaths())
            {
                const auto path = parse(text);
                const auto before = registry.get(path);

                if (! before.has_value())
                    continue;

                const auto outcome = registry.set(path, *before);
                expect(outcome.ok, text + ": " + outcome.error);
                expectEquals(registry.get(path).value_or(""), *before);
            }
        }

        beginTest("a write reaches the factory");
        {
            const auto original = factory.getEdgeConfig(ConfigKeys::TextEntry_Margin);

            expect(registry.set(parse("Edge.TextEntry_Margin.top"), "7").ok, "7 is a valid top");
            expectEquals(factory.getEdgeConfig(ConfigKeys::TextEntry_Margin).getTop(), 7);

            factory.setEdgeConfig(ConfigKeys::TextEntry_Margin, original);
        }

        beginTest("a wrong type is refused and the value kept");
        {
            const auto path = parse("Edge.TextEntry_Margin.top");
            const auto before = registry.get(path);
            const auto outcome = registry.set(path, "abc");

            expect(! outcome.ok, "abc is not an int");
            expect(outcome.error.contains("expected int"), outcome.error);
            expect(registry.get(path) == before, "a refused write must change nothing");
        }

        beginTest("value choices name every accepted text");
        {
            expect(registry.getValueChoices(parse("TextLabelStatic.TuningTextLabelStatic.italic"))
                   == juce::StringArray { "true", "false" }, "a bool offers true and false");
            expect(registry.getValueChoices(parse("TextEntry.TextEntry.font"))
                   == EnumNames::allNames<FontManager::Type>(), "an enum offers every name");
            expect(registry.getValueChoices(parse("TextEntry.TextEntry.fixedWidth"))
                   == juce::StringArray { "none" }, "an optional int offers only none");
            expect(registry.getValueChoices(parse("Edge.TextEntry_Margin.top")).isEmpty(), "an int offers nothing");
        }

        beginTest("an unknown enum name is refused");
        {
            const auto outcome = registry.set(parse("TextEntry.TextEntry.font"), "Nope");
            expect(! outcome.ok, "Nope is not a font");
        }

        beginTest("a bound is enforced");
        {
            const auto path = parse("Edge.TextEntry_Margin.top");
            const auto before = registry.get(path);
            const auto outcome = registry.set(path, "-1");

            expect(! outcome.ok && outcome.error.contains("outside"), outcome.error);
            expect(registry.get(path) == before, "a refused write must change nothing");
        }

        beginTest("an optional accepts none");
        {
            const auto original = factory.getTextEntryConfig(ConfigKeys::TextEntry);
            const auto path = parse("TextEntry.TextEntry.marginKey");

            expect(registry.set(path, "none").ok, "none is a valid optional");
            expectEquals(registry.get(path).value_or(""), juce::String("none"));

            factory.setTextEntryConfig(ConfigKeys::TextEntry, original);
        }

        beginTest("the palette reads and writes hex");
        {
            auto& colours = ColorManager::getInstance();
            const auto original = colours.get(ColorManager::Background_1);
            const auto path = parse("Color.Background_1");

            expect(registry.set(path, "#1A1A2E").ok, "#1A1A2E is a valid colour");
            expectEquals(registry.get(path).value_or(""), juce::String("1A1A2E"));
            expect(colours.get(ColorManager::Background_1) == juce::Colour(0xFF1A1A2Eu), "the palette should hold it");

            colours.set(ColorManager::Background_1, original);
        }

        beginTest("Transparent is not addressable");
        {
            expect(! registry.parsePath("Color.Transparent").path.has_value(), "Transparent means don't draw");
        }

        beginTest("a malformed path names what is wrong");
        {
            expectParseError("Nope.X.y", "unknown family 'Nope'");
            expectParseError("Header.Nope.name", "unknown key 'Nope' in Header");
            expectParseError("Header.LfoHeader.nope", "unknown field 'nope' in Header");
            expectParseError("Header.LfoHeader", "Header paths are Header.<Key>.<field>");
            expectParseError("Color.Background_1.x", "Color paths are Color.<Name>");
        }

        beginTest("completion goes one level at a time");
        {
            const auto family = registry.complete("Hea");
            expect(family.candidates == juce::StringArray { "Header" } && ! family.leaf,
                   family.candidates.joinIntoString(","));

            const auto colour = registry.complete("Color.Background_");
            expect(colour.candidates.size() == 4 && colour.leaf, colour.candidates.joinIntoString(","));

            const auto field = registry.complete("Edge.TextEntry_Margin.t");
            expect(field.candidates == juce::StringArray { "Edge.TextEntry_Margin.top" } && field.leaf,
                   field.candidates.joinIntoString(","));
        }
    }

private:
    /** The path `text` names; fails the case when it does not parse. */
    ConfigPath parse(const juce::String& text)
    {
        const auto result = ConfigRegistry::getInstance().parsePath(text);
        expect(result.path.has_value(), text + ": " + result.error);
        return result.path.value_or(ConfigPath {});
    }

    /** Expects `text` to fail to parse with exactly `error`. */
    void expectParseError(const juce::String& text, const juce::String& error)
    {
        const auto result = ConfigRegistry::getInstance().parsePath(text);
        expect(! result.path.has_value(), text + " should not parse");
        expectEquals(result.error, error);
    }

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
