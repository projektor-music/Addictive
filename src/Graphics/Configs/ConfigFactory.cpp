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
    // --- Leaf configs (no embedded children) -------------------------------------------
    buttonConfigs.emplace(TabButton,
        ButtonConfig(ColorManager::Background_2, ColorManager::Background_3, ColorManager::Selected,
                     ColorManager::Foreground_2, ColorManager::Foreground_3, ColorManager::Foreground_2,
                     ColorManager::Text_alt, 2.0f, 4.0f, true));

    verticalBoxSliderConfigs.emplace(HarmonicSlider,
        VerticalBoxSliderConfig(ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                                false, false, 75, true));

    horizontalBoxSliderConfigs.emplace(ControlSlider,
        HorizontalBoxSliderConfig(ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                                  false, false, 150, true));

    labelConfigs.emplace(TuningField,
        DraggableTextLabelConfig(ColorManager::Textfield, ColorManager::Foreground_2, ColorManager::Text_main, true));

    viewportConfigs.emplace(HarmonicViewport,
        HorizontalViewportConfig(true));

    // --- Headers (embed a ButtonConfig for their close/minimize buttons) ----------------
    // The button colours mirror what HeaderComponent used to build inline from the header's
    // own colours, so each header keeps its distinct button styling.
    headerConfigs.emplace(ModulationHeader,
        HeaderConfig("Modulation", ColorManager::Text_header, ColorManager::Foreground_3, ColorManager::Color_1,
                     false, true, false, 11, 5,
                     ButtonConfig(ColorManager::Text_header, ColorManager::Foreground_3, ColorManager::Color_1,
                                  ColorManager::Foreground_3, ColorManager::Color_1, ColorManager::Foreground_3,
                                  ColorManager::Foreground_3, 2.0f, 4.0f, true),
                     true));

    headerConfigs.emplace(OscillatorHeader,
        HeaderConfig("OvertoneGenerator", ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                     true, true, false, 11, 5,
                     ButtonConfig(ColorManager::Text_header, ColorManager::Foreground_2, ColorManager::Color_1,
                                  ColorManager::Foreground_2, ColorManager::Color_1, ColorManager::Foreground_2,
                                  ColorManager::Foreground_2, 2.0f, 4.0f, true),
                     true));

    // --- Panels (MainPanel/TabPanel headerless; others embed a header) ------------------
    panelConfigs.emplace(MainPanel,
        PanelConfig(std::nullopt, true,
                    ColorManager::Background_1, ColorManager::Foreground_1, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_2, true));

    panelConfigs.emplace(TabPanel,
        PanelConfig(std::nullopt, true,
                    ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_3, true));

    panelConfigs.emplace(ModulationPanel,
        PanelConfig(getHeaderConfig(ModulationHeader), true,
                    ColorManager::Background_3, ColorManager::Foreground_3, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_2, true));

    panelConfigs.emplace(OscillatorPanel,
        PanelConfig(getHeaderConfig(OscillatorHeader), true,
                    ColorManager::Background_2, ColorManager::Foreground_2, ColorManager::Color_1,
                    ColorManager::Selected, ColorManager::Background_3, true));

    // --- Units (embed leaf configs) -----------------------------------------------------
    tuningConfigs.emplace(TuningDefault,
        TuningConfig(getDraggableTextLabelConfig(TuningField), ColorManager::Foreground_2, true));
}

ConfigFactory& ConfigFactory::getInstance()
{
    static ConfigFactory instance;
    return instance;
}

const PanelConfig& ConfigFactory::getPanelConfig(PanelType key)
{
    return panelConfigs.at(key);
}

const HeaderConfig& ConfigFactory::getHeaderConfig(HeaderType key)
{
    return headerConfigs.at(key);
}

const ButtonConfig& ConfigFactory::getButtonConfig(ButtonType key)
{
    return buttonConfigs.at(key);
}

const VerticalBoxSliderConfig& ConfigFactory::getVerticalBoxSliderConfig(VerticalBoxSliderType key)
{
    return verticalBoxSliderConfigs.at(key);
}

const HorizontalBoxSliderConfig& ConfigFactory::getHorizontalBoxSliderConfig(HorizontalBoxSliderType key)
{
    return horizontalBoxSliderConfigs.at(key);
}

const DraggableTextLabelConfig& ConfigFactory::getDraggableTextLabelConfig(LabelType key)
{
    return labelConfigs.at(key);
}

const HorizontalViewportConfig& ConfigFactory::getHorizontalViewportConfig(ViewportType key)
{
    return viewportConfigs.at(key);
}

const TuningConfig& ConfigFactory::getTuningConfig(TuningType key)
{
    return tuningConfigs.at(key);
}

void ConfigFactory::setPanelConfig(PanelType key, const PanelConfig& config)
{
    panelConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHeaderConfig(HeaderType key, const HeaderConfig& config)
{
    headerConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setButtonConfig(ButtonType key, const ButtonConfig& config)
{
    buttonConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setVerticalBoxSliderConfig(VerticalBoxSliderType key, const VerticalBoxSliderConfig& config)
{
    verticalBoxSliderConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHorizontalBoxSliderConfig(HorizontalBoxSliderType key, const HorizontalBoxSliderConfig& config)
{
    horizontalBoxSliderConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setDraggableTextLabelConfig(LabelType key, const DraggableTextLabelConfig& config)
{
    labelConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setHorizontalViewportConfig(ViewportType key, const HorizontalViewportConfig& config)
{
    viewportConfigs.insert_or_assign(key, config);
}

void ConfigFactory::setTuningConfig(TuningType key, const TuningConfig& config)
{
    tuningConfigs.insert_or_assign(key, config);
}
