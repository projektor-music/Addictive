/*
  ==============================================================================

    ConfigFactory.h
    Created: 27 Jun 2026 11:03:15am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <map>

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Configs/Components/BoxSliderHorizontalConfig.h"
#include "Graphics/Configs/Components/BoxSliderVerticalConfig.h"
#include "Graphics/Configs/Components/ButtonIconConfig.h"
#include "Graphics/Configs/Components/ButtonTextConfig.h"
#include "Graphics/Configs/Components/HeaderConfig.h"
#include "Graphics/Configs/Components/MenuDropdownConfig.h"
#include "Graphics/Configs/Components/MenuItemConfig.h"
#include "Graphics/Configs/Components/PanelConfig.h"
#include "Graphics/Configs/Components/TextLabelDraggableConfig.h"
#include "Graphics/Configs/Components/TextLabelStaticConfig.h"
#include "Graphics/Configs/Components/ViewportHorizontalConfig.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"
#include "Graphics/Configs/Units/PresetBrowserConfig.h"
#include "Graphics/Configs/Units/TuningConfig.h"

//==============================================================================

// Key enums and the naming/ordering conventions live in ConfigKeys.h. Maps, getters and
// setters below stay in the same alphabetical order as those enums.
class ConfigFactory
{
public:
    static ConfigFactory& getInstance();

    ConfigFactory(const ConfigFactory&) = delete;
    ConfigFactory& operator=(const ConfigFactory&) = delete;

    [[nodiscard]] const BoxSliderHorizontalConfig& getBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key);
    [[nodiscard]] const BoxSliderVerticalConfig&   getBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key);
    [[nodiscard]] const ButtonIconConfig&          getButtonIconConfig(ConfigKeys::ButtonIconType key);
    [[nodiscard]] const ButtonTextConfig&          getButtonTextConfig(ConfigKeys::ButtonTextType key);
    [[nodiscard]] const HeaderConfig&              getHeaderConfig(ConfigKeys::HeaderType key);
    [[nodiscard]] const MenuDropdownConfig&        getMenuDropdownConfig(ConfigKeys::MenuDropdownType key);
    [[nodiscard]] const MenuItemConfig&            getMenuItemConfig(ConfigKeys::MenuItemType key);
    [[nodiscard]] const PanelConfig&               getPanelConfig(ConfigKeys::PanelType key);
    [[nodiscard]] const TextLabelDraggableConfig&  getTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key);
    [[nodiscard]] const TextLabelStaticConfig&     getTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key);
    [[nodiscard]] const ViewportHorizontalConfig&  getViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key);
    [[nodiscard]] const PresetBrowserConfig&       getPresetBrowserConfig(ConfigKeys::PresetType key);
    [[nodiscard]] const TuningConfig&              getTuningConfig(ConfigKeys::TuningType key);
    [[nodiscard]] const StateColorConfig&          getStateColorConfig(ConfigKeys::StateColorType key);

    void setBoxSliderHorizontalConfig(ConfigKeys::BoxSliderHorizontalType key, const BoxSliderHorizontalConfig& config);
    void setBoxSliderVerticalConfig(ConfigKeys::BoxSliderVerticalType key, const BoxSliderVerticalConfig& config);
    void setButtonIconConfig(ConfigKeys::ButtonIconType key, const ButtonIconConfig& config);
    void setButtonTextConfig(ConfigKeys::ButtonTextType key, const ButtonTextConfig& config);
    void setHeaderConfig(ConfigKeys::HeaderType key, const HeaderConfig& config);
    void setMenuDropdownConfig(ConfigKeys::MenuDropdownType key, const MenuDropdownConfig& config);
    void setMenuItemConfig(ConfigKeys::MenuItemType key, const MenuItemConfig& config);
    void setPanelConfig(ConfigKeys::PanelType key, const PanelConfig& config);
    void setTextLabelDraggableConfig(ConfigKeys::TextLabelDraggableType key, const TextLabelDraggableConfig& config);
    void setTextLabelStaticConfig(ConfigKeys::TextLabelStaticType key, const TextLabelStaticConfig& config);
    void setViewportHorizontalConfig(ConfigKeys::ViewportHorizontalType key, const ViewportHorizontalConfig& config);
    void setPresetBrowserConfig(ConfigKeys::PresetType key, const PresetBrowserConfig& config);
    void setTuningConfig(ConfigKeys::TuningType key, const TuningConfig& config);
    void setStateColorConfig(ConfigKeys::StateColorType key, const StateColorConfig& config);

private:
    ConfigFactory();

    std::map<ConfigKeys::BoxSliderHorizontalType, BoxSliderHorizontalConfig> boxSliderHorizontalConfigs;
    std::map<ConfigKeys::BoxSliderVerticalType,   BoxSliderVerticalConfig>   boxSliderVerticalConfigs;
    std::map<ConfigKeys::ButtonIconType,          ButtonIconConfig>          buttonIconConfigs;
    std::map<ConfigKeys::ButtonTextType,          ButtonTextConfig>          buttonTextConfigs;
    std::map<ConfigKeys::HeaderType,              HeaderConfig>              headerConfigs;
    std::map<ConfigKeys::MenuDropdownType,        MenuDropdownConfig>        menuDropdownConfigs;
    std::map<ConfigKeys::MenuItemType,            MenuItemConfig>            menuItemConfigs;
    std::map<ConfigKeys::PanelType,               PanelConfig>               panelConfigs;
    std::map<ConfigKeys::TextLabelDraggableType,  TextLabelDraggableConfig>  textLabelDraggableConfigs;
    std::map<ConfigKeys::TextLabelStaticType,     TextLabelStaticConfig>     textLabelStaticConfigs;
    std::map<ConfigKeys::ViewportHorizontalType,  ViewportHorizontalConfig>  viewportHorizontalConfigs;
    std::map<ConfigKeys::PresetType,              PresetBrowserConfig>       presetBrowserConfigs;
    std::map<ConfigKeys::TuningType,              TuningConfig>              tuningConfigs;
    std::map<ConfigKeys::StateColorType,          StateColorConfig>          stateColorConfigs;
};
