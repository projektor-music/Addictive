/*
  ==============================================================================

    ConfigFactory.cpp
    Created: 27 Jun 2026 11:03:15am
    Author:  projektor-music

  ==============================================================================
*/

#include "ConfigFactory.h"

//==============================================================================

ConfigFactory::ConfigFactory()
{
    using namespace ConfigKeys;

    /*
        Config key & naming conventions (full version in ConfigKeys.h):
        enums/maps in alphabetical order (mirroring Graphics/Components); a config shares its
        component's name with "Config" for "Component"; keys are grouped per element, general
        first then underscore-specific. Parents hold child KEYS, so construction is flat and
        order-independent.
    */

    boxSliderHorizontalConfigs.emplace(ControlBoxSliderHorizontal,
        BoxSliderHorizontalConfig(ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                                  false, false, 150, true));

    boxSliderVerticalConfigs.emplace(HarmonicBoxSliderVertical,
        BoxSliderVerticalConfig(ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                                false, false, 75, true));

    buttonIconConfigs.emplace(PresetBrowserButtonIcon,
        ButtonIconConfig(ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
                     ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::Foreground_2,
                     ColorManager::Text_alt, ColorManager::Text_header, ColorManager::White, FontManager::Icon, 2.0f, 4.0f, true));

    buttonTextConfigs.emplace(CloseButton,
        ButtonTextConfig(ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     ColorManager::Foreground_2, ColorManager::Color_1, ColorManager::Foreground_2,
                     ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::White, FontManager::Small, 2.0f, 4.0f, true));

    buttonTextConfigs.emplace(MinimizeButton,
        ButtonTextConfig(ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     ColorManager::Foreground_2, ColorManager::Color_1, ColorManager::Foreground_2,
                     ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::White, FontManager::Small, 2.0f, 4.0f, true));

    buttonTextConfigs.emplace(TabButton,
        ButtonTextConfig(ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
                     ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::Foreground_2,
                     ColorManager::Text_alt, ColorManager::Text_header, ColorManager::White, FontManager::Small, 2.0f, 4.0f, true));

    headerConfigs.emplace(ModulationHeader,
        HeaderConfig(std::nullopt, MinimizeButton,
                     "Modulation", ColorManager::Text_header, ColorManager::Foreground_3, ColorManager::Color_1,
                     false, 11, 5, true));

    headerConfigs.emplace(OscillatorHeader,
        HeaderConfig(CloseButton, MinimizeButton,
                     "OvertoneGenerator", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     false, 11, 5, true));

    panelConfigs.emplace(HarmonicBorderPanel,
        PanelConfig(std::nullopt, true,
                    ColorManager::Background_1, ColorManager::Foreground_2, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_3, true));

    panelConfigs.emplace(HarmonicContentPanel,
        PanelConfig(std::nullopt, false,
                    ColorManager::Background_2, ColorManager::Foreground_3, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_3, true));

    panelConfigs.emplace(MainPanel,
        PanelConfig(std::nullopt, true,
                    ColorManager::Background_1, ColorManager::Foreground_1, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_2, true));

    panelConfigs.emplace(ModulationPanel,
        PanelConfig(ModulationHeader, true,
                    ColorManager::Background_3, ColorManager::Foreground_3, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_2, true));

    panelConfigs.emplace(OscillatorPanel,
        PanelConfig(OscillatorHeader, true,
                    ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_3, true));

    panelConfigs.emplace(TabPanel,
        PanelConfig(std::nullopt, true,
                    ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_3, true));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable,
        TextLabelDraggableConfig(ColorManager::Textfield, ColorManager::Foreground_2, ColorManager::Text_main, FontManager::Main, 0, true, 0.0005f));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable_CoarsePitch,
        TextLabelDraggableConfig(ColorManager::Textfield, ColorManager::Foreground_2, ColorManager::Text_main, FontManager::Main, 2, true, 0.0005f));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable_Octave,
        TextLabelDraggableConfig(ColorManager::Textfield, ColorManager::Foreground_2, ColorManager::Text_main, FontManager::Main, 0, true, 0.00002f));

    textLabelStaticConfigs.emplace(TuningTextLabelStatic,
        TextLabelStaticConfig(ColorManager::Text_main, FontManager::Small, 14, false,
                              juce::Justification::centredLeft, true));

    viewportHorizontalConfigs.emplace(HarmonicViewportHorizontal,
        ViewportHorizontalConfig(true));

    tuningConfigs.emplace(TuningComponent,
        TuningConfig(TuningTextLabelDraggable, TuningTextLabelDraggable_Octave, TuningTextLabelDraggable_CoarsePitch,
                     TuningTextLabelStatic, ColorManager::Foreground_2, false));
}

ConfigFactory& ConfigFactory::getInstance()
{
    static ConfigFactory instance;
    return instance;
}

const BoxSliderHorizontalConfig& ConfigFactory::getBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key)
{
    return boxSliderHorizontalConfigs.at(key);
}

const BoxSliderVerticalConfig& ConfigFactory::getBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key)
{
    return boxSliderVerticalConfigs.at(key);
}

const ButtonIconConfig& ConfigFactory::getButtonIconConfig(ConfigKeys::ButtonIconType key)
{
    return buttonIconConfigs.at(key);
}

const ButtonTextConfig& ConfigFactory::getButtonTextConfig(ConfigKeys::ButtonTextType key)
{
    return buttonTextConfigs.at(key);
}

const HeaderConfig& ConfigFactory::getHeaderConfig(ConfigKeys::HeaderType key)
{
    return headerConfigs.at(key);
}

const PanelConfig& ConfigFactory::getPanelConfig(ConfigKeys::PanelType key)
{
    return panelConfigs.at(key);
}

const TextLabelDraggableConfig& ConfigFactory::getTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key)
{
    return textLabelDraggableConfigs.at(key);
}

const TextLabelStaticConfig& ConfigFactory::getTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key)
{
    return textLabelStaticConfigs.at(key);
}

const ViewportHorizontalConfig& ConfigFactory::getViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key)
{
    return viewportHorizontalConfigs.at(key);
}

const TuningConfig& ConfigFactory::getTuningConfig(ConfigKeys::TuningType key)
{
    return tuningConfigs.at(key);
}

void ConfigFactory::setBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key, const BoxSliderHorizontalConfig& config)
{
    boxSliderHorizontalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key, const BoxSliderVerticalConfig& config)
{
    boxSliderVerticalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setButtonIconConfig(ConfigKeys::ButtonIconType key, const ButtonIconConfig& config)
{
    buttonIconConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setButtonTextConfig(ConfigKeys::ButtonTextType key, const ButtonTextConfig& config)
{
    buttonTextConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHeaderConfig(ConfigKeys::HeaderType key, const HeaderConfig& config)
{
    headerConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setPanelConfig(ConfigKeys::PanelType key, const PanelConfig& config)
{
    panelConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key, const TextLabelDraggableConfig& config)
{
    textLabelDraggableConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key, const TextLabelStaticConfig& config)
{
    textLabelStaticConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key, const ViewportHorizontalConfig& config)
{
    viewportHorizontalConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTuningConfig(ConfigKeys::TuningType key, const TuningConfig& config)
{
    tuningConfigs.insert_or_assign(key, config);
}
