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
        order-independent. A StateColorType key names one colour role for one owner; it may be
        shared across owners only when they are permanently co-located by design, named as
        <GroupingOwner><ComponentFamily>_<Role> (e.g. HeaderButton_Background), with exactly
        one underscore before the role no matter how the prefix itself was built.
    */

    stateColorConfigs.emplace(ControlBoxSliderHorizontal_Background,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ControlBoxSliderHorizontal_Outline,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ControlBoxSliderHorizontal_ValueDisplay,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(HarmonicBorderPanel_Background,
        StateColorConfig(ColorManager::Background_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicBorderPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicBorderPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicBorderPanel_Selected,
        StateColorConfig(ColorManager::Selected, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicBorderPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(HarmonicBoxSliderVertical_Background,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicBoxSliderVertical_Outline,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicBoxSliderVertical_ValueDisplay,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(HarmonicContentPanel_Background,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicContentPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicContentPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicContentPanel_Selected,
        StateColorConfig(ColorManager::Selected, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(HarmonicContentPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(HeaderButton_Background,
        StateColorConfig(ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1));
    stateColorConfigs.emplace(HeaderButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, ColorManager::Color_1, ColorManager::Foreground_2));
    stateColorConfigs.emplace(HeaderButton_Text,
        StateColorConfig(ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::White));

    stateColorConfigs.emplace(MainPanel_Background,
        StateColorConfig(ColorManager::Background_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(MainPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(MainPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(MainPanel_Selected,
        StateColorConfig(ColorManager::Selected, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(MainPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(ModulationHeader_Text,
        StateColorConfig(ColorManager::Text_header, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ModulationHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ModulationHeader_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(ModulationPanel_Background,
        StateColorConfig(ColorManager::Background_3, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ModulationPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_3, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ModulationPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ModulationPanel_Selected,
        StateColorConfig(ColorManager::Selected, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(ModulationPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(OscillatorHeader_Text,
        StateColorConfig(ColorManager::Text_header, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(OscillatorHeader_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(OscillatorHeader_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(OscillatorPanel_Background,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(OscillatorPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(OscillatorPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(OscillatorPanel_Selected,
        StateColorConfig(ColorManager::Selected, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(OscillatorPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(PresetBrowserButtonIcon_Background,
        StateColorConfig(ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected));
    stateColorConfigs.emplace(PresetBrowserButtonIcon_Outline,
        StateColorConfig(ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::Foreground_2));
    stateColorConfigs.emplace(PresetBrowserButtonIcon_Icon,
        StateColorConfig(ColorManager::Text_alt, ColorManager::Text_header, ColorManager::White));

    stateColorConfigs.emplace(PresetBrowserMenu_Background,
        StateColorConfig(ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected));
    stateColorConfigs.emplace(PresetBrowserMenu_Outline,
        StateColorConfig(ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::Foreground_2));
    stateColorConfigs.emplace(PresetBrowserMenu_Text,
        StateColorConfig(ColorManager::Text_alt, ColorManager::Text_header, ColorManager::White));

    stateColorConfigs.emplace(PresetBrowserMenuDropdown_ListBackground,
        StateColorConfig(ColorManager::Background_popup, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(PresetBrowserMenuDropdown_ListOutline,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(TabButton_Background,
        StateColorConfig(ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected));
    stateColorConfigs.emplace(TabButton_Outline,
        StateColorConfig(ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::Foreground_2));
    stateColorConfigs.emplace(TabButton_Text,
        StateColorConfig(ColorManager::Text_alt, ColorManager::Text_header, ColorManager::White));

    stateColorConfigs.emplace(TabPanel_Background,
        StateColorConfig(ColorManager::Background_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(TabPanel_OutlineMain,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(TabPanel_OutlineAccent,
        StateColorConfig(ColorManager::Color_1, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(TabPanel_Selected,
        StateColorConfig(ColorManager::Selected, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(TabPanel_BackgroundHover,
        StateColorConfig(ColorManager::Background_3, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(TuningComponent_Outline,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(TuningTextLabelDraggable_Background,
        StateColorConfig(ColorManager::Textfield, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(TuningTextLabelDraggable_Outline,
        StateColorConfig(ColorManager::Foreground_2, std::nullopt, std::nullopt));
    stateColorConfigs.emplace(TuningTextLabelDraggable_ValueDisplay,
        StateColorConfig(ColorManager::Text_main, std::nullopt, std::nullopt));

    stateColorConfigs.emplace(TuningTextLabelStatic_Text,
        StateColorConfig(ColorManager::Text_main, std::nullopt, std::nullopt));

    boxSliderHorizontalConfigs.emplace(ControlBoxSliderHorizontal,
        BoxSliderHorizontalConfig(ControlBoxSliderHorizontal_Background, ControlBoxSliderHorizontal_Outline,
                                  ControlBoxSliderHorizontal_ValueDisplay, false, false, 150, true));

    boxSliderVerticalConfigs.emplace(HarmonicBoxSliderVertical,
        BoxSliderVerticalConfig(HarmonicBoxSliderVertical_Background, HarmonicBoxSliderVertical_Outline,
                                HarmonicBoxSliderVertical_ValueDisplay, false, false, 75, true));

    buttonIconConfigs.emplace(PresetBrowserButtonIcon,
        ButtonIconConfig(PresetBrowserButtonIcon_Background, PresetBrowserButtonIcon_Outline, PresetBrowserButtonIcon_Icon,
                         FontManager::Icon, 2.0f, 4.0f, true));

    buttonTextConfigs.emplace(CloseButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Small, 2.0f, 4.0f, true));

    buttonTextConfigs.emplace(MinimizeButton,
        ButtonTextConfig(HeaderButton_Background, HeaderButton_Outline, HeaderButton_Text,
                         FontManager::Small, 2.0f, 4.0f, true));

    buttonTextConfigs.emplace(TabButton,
        ButtonTextConfig(TabButton_Background, TabButton_Outline, TabButton_Text,
                         FontManager::Small, 2.0f, 4.0f, true));

    headerConfigs.emplace(ModulationHeader,
        HeaderConfig(std::nullopt, MinimizeButton, PresetBrowserComponent,
                     "Modulation", ModulationHeader_Text, ModulationHeader_OutlineMain, ModulationHeader_OutlineAccent,
                     false, 11, 5, 20, true));

    headerConfigs.emplace(OscillatorHeader,
        HeaderConfig(CloseButton, MinimizeButton, PresetBrowserComponent,
                     "OvertoneGenerator", OscillatorHeader_Text, OscillatorHeader_OutlineMain, OscillatorHeader_OutlineAccent,
                     false, 11, 5, 20, true));

    menuItemConfigs.emplace(PresetBrowserMenuItem,
        MenuItemConfig(PresetBrowserMenu_Background, PresetBrowserMenu_Outline, PresetBrowserMenu_Text,
                       FontManager::Small, 13, 6, 1.0f, 22, true));

    menuDropdownConfigs.emplace(PresetBrowserMenuDropdown,
        MenuDropdownConfig(PresetBrowserMenuItem,
                            PresetBrowserMenu_Background, PresetBrowserMenu_Outline, PresetBrowserMenu_Text,
                            FontManager::Small, 2.0f, 4.0f, 6,
                            PresetBrowserMenuDropdown_ListBackground, PresetBrowserMenuDropdown_ListOutline, true));

    panelConfigs.emplace(HarmonicBorderPanel,
        PanelConfig(std::nullopt,
                    HarmonicBorderPanel_Background, HarmonicBorderPanel_OutlineMain, HarmonicBorderPanel_OutlineAccent,
                    HarmonicBorderPanel_Selected, HarmonicBorderPanel_BackgroundHover, true));

    panelConfigs.emplace(HarmonicContentPanel,
        PanelConfig(std::nullopt,
                    HarmonicContentPanel_Background, HarmonicContentPanel_OutlineMain, HarmonicContentPanel_OutlineAccent,
                    HarmonicContentPanel_Selected, HarmonicContentPanel_BackgroundHover, true));

    panelConfigs.emplace(MainPanel,
        PanelConfig(std::nullopt,
                    MainPanel_Background, MainPanel_OutlineMain, MainPanel_OutlineAccent,
                    MainPanel_Selected, MainPanel_BackgroundHover, true));

    panelConfigs.emplace(ModulationPanel,
        PanelConfig(ModulationHeader,
                    ModulationPanel_Background, ModulationPanel_OutlineMain, ModulationPanel_OutlineAccent,
                    ModulationPanel_Selected, ModulationPanel_BackgroundHover, true));

    panelConfigs.emplace(OscillatorPanel,
        PanelConfig(OscillatorHeader,
                    OscillatorPanel_Background, OscillatorPanel_OutlineMain, OscillatorPanel_OutlineAccent,
                    OscillatorPanel_Selected, OscillatorPanel_BackgroundHover, true));

    panelConfigs.emplace(TabPanel,
        PanelConfig(std::nullopt,
                    TabPanel_Background, TabPanel_OutlineMain, TabPanel_OutlineAccent,
                    TabPanel_Selected, TabPanel_BackgroundHover, true));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable,
        TextLabelDraggableConfig(TuningTextLabelDraggable_Background, TuningTextLabelDraggable_Outline,
                                 TuningTextLabelDraggable_ValueDisplay, FontManager::Main, 0, true, 0.0005f));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable_CoarsePitch,
        TextLabelDraggableConfig(TuningTextLabelDraggable_Background, TuningTextLabelDraggable_Outline,
                                 TuningTextLabelDraggable_ValueDisplay, FontManager::Main, 2, true, 0.0005f));

    textLabelDraggableConfigs.emplace(TuningTextLabelDraggable_Octave,
        TextLabelDraggableConfig(TuningTextLabelDraggable_Background, TuningTextLabelDraggable_Outline,
                                 TuningTextLabelDraggable_ValueDisplay, FontManager::Main, 0, true, 0.00002f));

    textLabelStaticConfigs.emplace(TuningTextLabelStatic,
        TextLabelStaticConfig(TuningTextLabelStatic_Text, FontManager::Small, 14, false,
                              juce::Justification::centredLeft, true));

    viewportHorizontalConfigs.emplace(HarmonicViewportHorizontal,
        ViewportHorizontalConfig(true));

    presetBrowserConfigs.emplace(PresetBrowserComponent,
        PresetBrowserConfig(PresetBrowserButtonIcon, PresetBrowserMenuDropdown, 300, 2));

    presetBrowserConfigs.emplace(PresetBrowserComponentMain,
        PresetBrowserConfig(PresetBrowserButtonIcon, PresetBrowserMenuDropdown, 500, 0));

    tuningConfigs.emplace(TuningComponent,
        TuningConfig(TuningTextLabelDraggable, TuningTextLabelDraggable_Octave, TuningTextLabelDraggable_CoarsePitch,
                     TuningTextLabelStatic, TuningComponent_Outline, false));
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

const MenuDropdownConfig& ConfigFactory::getMenuDropdownConfig(ConfigKeys::MenuDropdownType key)
{
    return menuDropdownConfigs.at(key);
}

const MenuItemConfig& ConfigFactory::getMenuItemConfig(ConfigKeys::MenuItemType key)
{
    return menuItemConfigs.at(key);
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

const PresetBrowserConfig& ConfigFactory::getPresetBrowserConfig(ConfigKeys::PresetType key)
{
    return presetBrowserConfigs.at(key);
}

const TuningConfig& ConfigFactory::getTuningConfig(ConfigKeys::TuningType key)
{
    return tuningConfigs.at(key);
}

const StateColorConfig& ConfigFactory::getStateColorConfig(ConfigKeys::StateColorType key)
{
    return stateColorConfigs.at(key);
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

void ConfigFactory::setMenuDropdownConfig(ConfigKeys::MenuDropdownType key, const MenuDropdownConfig& config)
{
    menuDropdownConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setMenuItemConfig(ConfigKeys::MenuItemType key, const MenuItemConfig& config)
{
    menuItemConfigs.insert_or_assign(key, config);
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

void ConfigFactory::setPresetBrowserConfig(ConfigKeys::PresetType key, const PresetBrowserConfig& config)
{
    presetBrowserConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTuningConfig(ConfigKeys::TuningType key, const TuningConfig& config)
{
    tuningConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setStateColorConfig(ConfigKeys::StateColorType key, const StateColorConfig& config)
{
    stateColorConfigs.insert_or_assign(key, config);
}
