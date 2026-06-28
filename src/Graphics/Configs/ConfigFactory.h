/*
  ==============================================================================

    ConfigFactory.h
    Created: 27 Jun 2026 11:03:15am
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <map>

#include "Graphics/Configs/Components/PanelConfig.h"
#include "Graphics/Configs/Components/HeaderConfig.h"
#include "Graphics/Configs/Components/ButtonConfig.h"
#include "Graphics/Configs/Components/VerticalBoxSliderConfig.h"
#include "Graphics/Configs/Components/HorizontalBoxSliderConfig.h"
#include "Graphics/Configs/Components/DraggableTextLabelConfig.h"
#include "Graphics/Configs/Components/HorizontalViewportConfig.h"
#include "Graphics/Configs/Units/TuningConfig.h"

//==============================================================================

class ConfigFactory
{
public:
    static ConfigFactory& getInstance();

    ConfigFactory(const ConfigFactory&) = delete;
    ConfigFactory& operator=(const ConfigFactory&) = delete;

    enum PanelType
    {
        MainPanel,                  // The root container panel that hosts everything
        TabPanel,                   // All the main tabs in the interface (GENERATE, MIX, EFFECT, ASSIGN)
        ModulationPanel,            // The bottom modulation panel

        //Components

        OscillatorPanel,              // The panel for the overtoneComponent
    };

    enum HeaderType
    {
        ModulationHeader,           // The header component for the modulation panel
        OscillatorHeader,             // The header for the overtoneComponent
    };

    enum ButtonType
    {
        TabButton,                  // The GENERATE/MIX/EFFECT/ASSIGN tab buttons
    };

    enum VerticalBoxSliderType
    {
        HarmonicSlider,             // The vertical volume/phase sliders in the harmonic grid
    };

    enum HorizontalBoxSliderType
    {
        ControlSlider,              // The zoom/slope sliders in the harmonic editor control bar
    };

    enum LabelType
    {
        TuningField,                // The draggable value fields inside TuningComponent
    };

    enum ViewportType
    {
        HarmonicViewport,           // The horizontal viewport inside HarmonicEditor
    };

    enum TuningType
    {
        TuningDefault,              // The tuning unit used by the oscillator
    };

    [[nodiscard]] const PanelConfig&              getPanelConfig(PanelType key);
    [[nodiscard]] const HeaderConfig&             getHeaderConfig(HeaderType key);
    [[nodiscard]] const ButtonConfig&             getButtonConfig(ButtonType key);
    [[nodiscard]] const VerticalBoxSliderConfig&  getVerticalBoxSliderConfig(VerticalBoxSliderType key);
    [[nodiscard]] const HorizontalBoxSliderConfig& getHorizontalBoxSliderConfig(HorizontalBoxSliderType key);
    [[nodiscard]] const DraggableTextLabelConfig& getDraggableTextLabelConfig(LabelType key);
    [[nodiscard]] const HorizontalViewportConfig& getHorizontalViewportConfig(ViewportType key);
    [[nodiscard]] const TuningConfig&             getTuningConfig(TuningType key);

    void setPanelConfig(PanelType key, const PanelConfig& config);
    void setHeaderConfig(HeaderType key, const HeaderConfig& config);
    void setButtonConfig(ButtonType key, const ButtonConfig& config);
    void setVerticalBoxSliderConfig(VerticalBoxSliderType key, const VerticalBoxSliderConfig& config);
    void setHorizontalBoxSliderConfig(HorizontalBoxSliderType key, const HorizontalBoxSliderConfig& config);
    void setDraggableTextLabelConfig(LabelType key, const DraggableTextLabelConfig& config);
    void setHorizontalViewportConfig(ViewportType key, const HorizontalViewportConfig& config);
    void setTuningConfig(TuningType key, const TuningConfig& config);

private:
    ConfigFactory();

    std::map<PanelType, PanelConfig>                    panelConfigs;
    std::map<HeaderType, HeaderConfig>                  headerConfigs;
    std::map<ButtonType, ButtonConfig>                          buttonConfigs;
    std::map<VerticalBoxSliderType, VerticalBoxSliderConfig>    verticalBoxSliderConfigs;
    std::map<HorizontalBoxSliderType, HorizontalBoxSliderConfig> horizontalBoxSliderConfigs;
    std::map<LabelType, DraggableTextLabelConfig>               labelConfigs;
    std::map<ViewportType, HorizontalViewportConfig>    viewportConfigs;
    std::map<TuningType, TuningConfig>                  tuningConfigs;
};
