/*
  ==============================================================================

    ConfigRegistry.cpp
    Created: 30 Sep 2026 10:31:52pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ConfigRegistry.h"

#include "Core/Managers/ColorManager.h"
#include "Core/Reflection/EnumNames.h"
#include "Core/Reflection/FieldTable.h"
#include "Graphics/Configs/ConfigFactory.h"

#include <stdexcept>

//==============================================================================

namespace
{
    /** Every segment of a dot-path, keeping empty ones, so "Edge." is two segments. */
    juce::StringArray splitPath(const juce::String& text)
    {
        juce::StringArray segments;
        int start = 0;

        for (int dot = text.indexOfChar('.'); dot >= 0; dot = text.indexOfChar(start, '.'))
        {
            segments.add(text.substring(start, dot));
            start = dot + 1;
        }

        segments.add(text.substring(start));
        return segments;
    }

    /** A failed write carrying `error`. */
    ConfigSetOutcome failure(const juce::String& error)
    {
        ConfigSetOutcome outcome;
        outcome.error = error;
        return outcome;
    }

    /** One config type over its ConfigKeys enum, read and written through ConfigFactory. */
    template <typename Config, typename Key>
    class ConfigFamilyOf final : public ConfigFamily
    {
    public:
        using Getter = const Config& (ConfigFactory::*)(Key);
        using Setter = void (ConfigFactory::*)(Key, const Config&);

        /**
            @param familyName the config type's name without "Config".
            @param getter     the factory's getter for this type.
            @param setter     the factory's setter for this type.
        */
        ConfigFamilyOf(const juce::String& familyName, Getter getter, Setter setter)
            : name(familyName), get(getter), set(setter)
        {
        }

        juce::String getName() const override { return name; }

        juce::StringArray getKeyNames() const override { return EnumNames::allNames<Key>(); }

        juce::StringArray getFieldNames() const override
        {
            juce::StringArray fieldNames;

            for (const auto& descriptor : Config::describeFields())
                fieldNames.add(descriptor.name);

            return fieldNames;
        }

        juce::String getTypeName(const juce::String& field) const override
        {
            const auto* descriptor = Fields::find(Config::describeFields(), field);
            return descriptor != nullptr ? descriptor->typeName : juce::String();
        }

        juce::StringArray getValueChoices(const juce::String& field) const override
        {
            const auto* descriptor = Fields::find(Config::describeFields(), field);
            return descriptor != nullptr ? descriptor->choices : juce::StringArray();
        }

        std::optional<juce::String> getValue(const juce::String& key, const juce::String& field) const override
        {
            const auto keyValue = EnumNames::fromString<Key>(key);
            const auto* descriptor = Fields::find(Config::describeFields(), field);

            if (! keyValue.has_value() || descriptor == nullptr)
                return std::nullopt;

            try
            {
                return descriptor->format((ConfigFactory::getInstance().*get)(*keyValue));
            }
            catch (const std::out_of_range&)
            {
                return std::nullopt;
            }
        }

        ConfigSetOutcome setValue(const juce::String& key, const juce::String& field,
                                  const juce::String& text) override
        {
            const auto keyValue = EnumNames::fromString<Key>(key);

            if (! keyValue.has_value())
                return failure("unknown key '" + key + "' in " + name);

            const auto* descriptor = Fields::find(Config::describeFields(), field);

            if (descriptor == nullptr)
                return failure("unknown field '" + field + "' in " + name);

            auto& factory = ConfigFactory::getInstance();
            std::optional<Config> current;

            try
            {
                current = (factory.*get)(*keyValue);
            }
            catch (const std::out_of_range&)
            {
                return failure(name + "." + key + " is not populated");
            }

            // The field is parsed into a copy, so a refused write never reaches the factory.
            auto edited = *current;
            const auto result = descriptor->parse(edited, text);

            if (result.failed())
                return failure(result.getErrorMessage());

            (factory.*set)(*keyValue, edited);

            ConfigSetOutcome outcome;
            outcome.ok = true;
            outcome.oldValue = descriptor->format(*current);
            outcome.newValue = descriptor->format(edited);
            return outcome;
        }

    private:
        juce::String name;
        Getter get;
        Setter set;
    };

    /** The palette, one key per colour role except Transparent, which means "don't draw" rather than a colour. */
    class PaletteFamily final : public ConfigFamily
    {
    public:
        juce::String getName() const override { return "Color"; }

        juce::StringArray getKeyNames() const override
        {
            auto names = EnumNames::allNames<ColorManager::Type>();
            names.removeString(EnumNames::toString(ColorManager::Transparent));
            return names;
        }

        juce::StringArray getFieldNames() const override { return {}; }

        juce::String getTypeName(const juce::String&) const override { return FieldCodec<juce::Colour>::typeName(); }

        juce::StringArray getValueChoices(const juce::String&) const override { return {}; }

        std::optional<juce::String> getValue(const juce::String& key, const juce::String&) const override
        {
            const auto type = typeOf(key);

            if (! type.has_value())
                return std::nullopt;

            return FieldCodec<juce::Colour>::format(ColorManager::getInstance().get(*type));
        }

        ConfigSetOutcome setValue(const juce::String& key, const juce::String&, const juce::String& text) override
        {
            const auto type = typeOf(key);

            if (! type.has_value())
                return failure("unknown key '" + key + "' in Color");

            const auto colour = FieldCodec<juce::Colour>::parse(text);

            if (! colour.has_value())
                return failure("expected " + FieldCodec<juce::Colour>::typeName() + ", got '" + text.trim() + "'");

            auto& palette = ColorManager::getInstance();

            ConfigSetOutcome outcome;
            outcome.ok = true;
            outcome.oldValue = FieldCodec<juce::Colour>::format(palette.get(*type));
            palette.set(*type, *colour);
            outcome.newValue = FieldCodec<juce::Colour>::format(*colour);
            return outcome;
        }

    private:
        /** The addressable role spelled `key`, or std::nullopt for an unknown name or Transparent. */
        static std::optional<ColorManager::Type> typeOf(const juce::String& key)
        {
            const auto type = EnumNames::fromString<ColorManager::Type>(key);

            if (type == ColorManager::Transparent)
                return std::nullopt;

            return type;
        }
    };
}

//==============================================================================

juce::String ConfigPath::toString() const
{
    return field.isEmpty() ? family + "." + key : family + "." + key + "." + field;
}

ConfigRegistry& ConfigRegistry::getInstance()
{
    static ConfigRegistry instance;
    return instance;
}

template <typename Config, typename Key>
void ConfigRegistry::addFamily(const juce::String& name, const Config& (ConfigFactory::*getter)(Key),
                               void (ConfigFactory::*setter)(Key, const Config&))
{
    families.push_back(std::make_unique<ConfigFamilyOf<Config, Key>>(name, getter, setter));
}

ConfigRegistry::ConfigRegistry()
{
    addFamily("Ahdsr",                &ConfigFactory::getAhdsrConfig,                &ConfigFactory::setAhdsrConfig);
    addFamily("AhdsrGraph",           &ConfigFactory::getAhdsrGraphConfig,           &ConfigFactory::setAhdsrGraphConfig);
    addFamily("BoxSliderHorizontal",  &ConfigFactory::getBoxSliderHorizontalConfig,  &ConfigFactory::setBoxSliderHorizontalConfig);
    addFamily("BoxSliderVertical",    &ConfigFactory::getBoxSliderVerticalConfig,    &ConfigFactory::setBoxSliderVerticalConfig);
    addFamily("ButtonIcon",           &ConfigFactory::getButtonIconConfig,           &ConfigFactory::setButtonIconConfig);
    addFamily("ButtonText",           &ConfigFactory::getButtonTextConfig,           &ConfigFactory::setButtonTextConfig);
    addFamily("ConfirmPopup",         &ConfigFactory::getConfirmPopupConfig,         &ConfigFactory::setConfirmPopupConfig);
    addFamily("Console",              &ConfigFactory::getConsoleConfig,              &ConfigFactory::setConsoleConfig);
    addFamily("CurveEditor",          &ConfigFactory::getCurveEditorConfig,          &ConfigFactory::setCurveEditorConfig);
    addFamily("ChannelStrip",         &ConfigFactory::getChannelStripConfig,         &ConfigFactory::setChannelStripConfig);
    addFamily("MixMatrix",            &ConfigFactory::getMixMatrixConfig,            &ConfigFactory::setMixMatrixConfig);
    addFamily("RoutingStrip",         &ConfigFactory::getRoutingStripConfig,         &ConfigFactory::setRoutingStripConfig);
    addFamily("GeneratorList",        &ConfigFactory::getGeneratorListConfig,        &ConfigFactory::setGeneratorListConfig);
    addFamily("GeneratorAddSlot",     &ConfigFactory::getGeneratorAddSlotConfig,     &ConfigFactory::setGeneratorAddSlotConfig);
    addFamily("Edge",                 &ConfigFactory::getEdgeConfig,                 &ConfigFactory::setEdgeConfig);
    addFamily("EffectsStrip",         &ConfigFactory::getEffectsStripConfig,         &ConfigFactory::setEffectsStripConfig);
    addFamily("FloatingWindow",       &ConfigFactory::getFloatingWindowConfig,       &ConfigFactory::setFloatingWindowConfig);
    addFamily("HarmonicEditor",       &ConfigFactory::getHarmonicEditorConfig,       &ConfigFactory::setHarmonicEditorConfig);
    addFamily("HarmonicGlobals",      &ConfigFactory::getHarmonicGlobalsConfig,      &ConfigFactory::setHarmonicGlobalsConfig);
    addFamily("Header",               &ConfigFactory::getHeaderConfig,               &ConfigFactory::setHeaderConfig);
    addFamily("InsertSlot",           &ConfigFactory::getInsertSlotConfig,           &ConfigFactory::setInsertSlotConfig);
    addFamily("EffectFace",           &ConfigFactory::getEffectFaceConfig,           &ConfigFactory::setEffectFaceConfig);
    addFamily("NodePopup",            &ConfigFactory::getNodePopupConfig,            &ConfigFactory::setNodePopupConfig);
    addFamily("EffectsCanvas",        &ConfigFactory::getEffectsCanvasConfig,        &ConfigFactory::setEffectsCanvasConfig);
    addFamily("KeyboardStrip",        &ConfigFactory::getKeyboardStripConfig,        &ConfigFactory::setKeyboardStripConfig);
    addFamily("Fader",                &ConfigFactory::getFaderConfig,                &ConfigFactory::setFaderConfig);
    addFamily("Knob",                 &ConfigFactory::getKnobConfig,                 &ConfigFactory::setKnobConfig);
    addFamily("Lfo",                  &ConfigFactory::getLfoConfig,                  &ConfigFactory::setLfoConfig);
    addFamily("Manual",               &ConfigFactory::getManualConfig,               &ConfigFactory::setManualConfig);
    addFamily("MenuDropdown",         &ConfigFactory::getMenuDropdownConfig,         &ConfigFactory::setMenuDropdownConfig);
    addFamily("MenuItem",             &ConfigFactory::getMenuItemConfig,             &ConfigFactory::setMenuItemConfig);
    addFamily("ModWheel",             &ConfigFactory::getModWheelConfig,             &ConfigFactory::setModWheelConfig);
    addFamily("MenuStepper",          &ConfigFactory::getMenuStepperConfig,          &ConfigFactory::setMenuStepperConfig);
    addFamily("ModulationBar",        &ConfigFactory::getModulationBarConfig,        &ConfigFactory::setModulationBarConfig);
    addFamily("ModulationChip",       &ConfigFactory::getModulationChipConfig,       &ConfigFactory::setModulationChipConfig);
    addFamily("ModulationRow",        &ConfigFactory::getModulationRowConfig,        &ConfigFactory::setModulationRowConfig);
    addFamily("ModMatrix",            &ConfigFactory::getModMatrixConfig,            &ConfigFactory::setModMatrixConfig);
    addFamily("MusicalScale",         &ConfigFactory::getMusicalScaleConfig,         &ConfigFactory::setMusicalScaleConfig);
    addFamily("OutputSection",        &ConfigFactory::getOutputSectionConfig,        &ConfigFactory::setOutputSectionConfig);
    addFamily("Overtone",             &ConfigFactory::getOvertoneConfig,             &ConfigFactory::setOvertoneConfig);
    addFamily("Panel",                &ConfigFactory::getPanelConfig,                &ConfigFactory::setPanelConfig);
    addFamily("ParameterPopup",       &ConfigFactory::getParameterPopupConfig,       &ConfigFactory::setParameterPopupConfig);
    addFamily("PresetBrowser",        &ConfigFactory::getPresetBrowserConfig,        &ConfigFactory::setPresetBrowserConfig);
    addFamily("ScrollBarHorizontal",  &ConfigFactory::getScrollBarHorizontalConfig,  &ConfigFactory::setScrollBarHorizontalConfig);
    addFamily("SpectrumMeasuredView", &ConfigFactory::getSpectrumMeasuredViewConfig, &ConfigFactory::setSpectrumMeasuredViewConfig);
    addFamily("StateColor",           &ConfigFactory::getStateColorConfig,           &ConfigFactory::setStateColorConfig);
    addFamily("TextEntry",            &ConfigFactory::getTextEntryConfig,            &ConfigFactory::setTextEntryConfig);
    addFamily("TextLabelDraggable",   &ConfigFactory::getTextLabelDraggableConfig,   &ConfigFactory::setTextLabelDraggableConfig);
    addFamily("TextLabelStatic",      &ConfigFactory::getTextLabelStaticConfig,      &ConfigFactory::setTextLabelStaticConfig);
    addFamily("TextTerminal",         &ConfigFactory::getTextTerminalConfig,         &ConfigFactory::setTextTerminalConfig);
    addFamily("Tuning",               &ConfigFactory::getTuningConfig,               &ConfigFactory::setTuningConfig);
    addFamily("ViewportHorizontal",   &ConfigFactory::getViewportHorizontalConfig,   &ConfigFactory::setViewportHorizontalConfig);
    addFamily("ViewportVertical",     &ConfigFactory::getViewportVerticalConfig,     &ConfigFactory::setViewportVerticalConfig);
    addFamily("VoiceSection",         &ConfigFactory::getVoiceSectionConfig,         &ConfigFactory::setVoiceSectionConfig);
    addFamily("WaveformComputedView", &ConfigFactory::getWaveformComputedViewConfig, &ConfigFactory::setWaveformComputedViewConfig);
    addFamily("WaveformDisplay",      &ConfigFactory::getWaveformDisplayConfig,      &ConfigFactory::setWaveformDisplayConfig);
    addFamily("WaveformMeasuredView", &ConfigFactory::getWaveformMeasuredViewConfig, &ConfigFactory::setWaveformMeasuredViewConfig);
    addFamily("Wheel",                &ConfigFactory::getWheelConfig,                &ConfigFactory::setWheelConfig);

    families.push_back(std::make_unique<PaletteFamily>());
}

ConfigPathParse ConfigRegistry::parsePath(const juce::String& text) const
{
    const auto segments = splitPath(text.trim());
    const auto* family = findFamily(segments[0]);

    if (family == nullptr)
        return { std::nullopt, "unknown family '" + segments[0] + "'" };

    const auto familyName = family->getName();
    const bool isPalette = family->getFieldNames().isEmpty();

    if (isPalette && segments.size() != 2)
        return { std::nullopt, familyName + " paths are " + familyName + ".<Name>" };

    if (! isPalette && segments.size() != 3)
        return { std::nullopt, familyName + " paths are " + familyName + ".<Key>.<field>" };

    if (! family->getKeyNames().contains(segments[1], false))
        return { std::nullopt, "unknown key '" + segments[1] + "' in " + familyName };

    if (! isPalette && ! family->getFieldNames().contains(segments[2], false))
        return { std::nullopt, "unknown field '" + segments[2] + "' in " + familyName };

    return { ConfigPath { familyName, segments[1], isPalette ? juce::String() : segments[2] }, {} };
}

std::optional<juce::String> ConfigRegistry::get(const ConfigPath& path) const
{
    const auto* family = findFamily(path.family);
    return family != nullptr ? family->getValue(path.key, path.field) : std::nullopt;
}

ConfigSetOutcome ConfigRegistry::set(const ConfigPath& path, const juce::String& text)
{
    auto* family = findMutableFamily(path.family);
    return family != nullptr ? family->setValue(path.key, path.field, text)
                             : failure("unknown family '" + path.family + "'");
}

juce::String ConfigRegistry::getTypeName(const ConfigPath& path) const
{
    const auto* family = findFamily(path.family);
    return family != nullptr ? family->getTypeName(path.field) : juce::String();
}

juce::StringArray ConfigRegistry::getValueChoices(const ConfigPath& path) const
{
    const auto* family = findFamily(path.family);
    return family != nullptr ? family->getValueChoices(path.field) : juce::StringArray();
}

juce::StringArray ConfigRegistry::getAllPaths() const
{
    juce::StringArray paths;

    for (const auto& family : families)
    {
        const auto fieldNames = family->getFieldNames();

        for (const auto& key : family->getKeyNames())
        {
            if (fieldNames.isEmpty())
                paths.add(family->getName() + "." + key);

            for (const auto& field : fieldNames)
                paths.add(family->getName() + "." + key + "." + field);
        }
    }

    return paths;
}

ConfigPathCompletion ConfigRegistry::complete(const juce::String& partialPath) const
{
    const auto segments = splitPath(partialPath.trim());
    const auto& last = segments[segments.size() - 1];
    ConfigPathCompletion completion;

    if (segments.size() == 1)
    {
        for (const auto& family : families)
            if (family->getName().startsWith(last))
                completion.candidates.add(family->getName());

        return completion;
    }

    const auto* family = findFamily(segments[0]);

    if (family == nullptr)
        return completion;

    const auto prefix = family->getName() + ".";
    const bool isPalette = family->getFieldNames().isEmpty();

    if (segments.size() == 2)
    {
        for (const auto& key : family->getKeyNames())
            if (key.startsWith(last))
                completion.candidates.add(prefix + key);

        completion.leaf = isPalette;
        return completion;
    }

    if (segments.size() == 3 && ! isPalette && family->getKeyNames().contains(segments[1], false))
    {
        for (const auto& field : family->getFieldNames())
            if (field.startsWith(last))
                completion.candidates.add(prefix + segments[1] + "." + field);

        completion.leaf = true;
    }

    return completion;
}

const ConfigFamily* ConfigRegistry::findFamily(const juce::String& name) const
{
    for (const auto& family : families)
        if (family->getName() == name)
            return family.get();

    return nullptr;
}

ConfigFamily* ConfigRegistry::findMutableFamily(const juce::String& name)
{
    for (const auto& family : families)
        if (family->getName() == name)
            return family.get();

    return nullptr;
}
