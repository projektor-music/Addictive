/*
  ==============================================================================

    HarmonicEditor.h
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Core/Util/Constants.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"

//==============================================================================
/*
*/

class HarmonicEditor : public BaseComponent,
    public juce::AudioProcessorValueTreeState::Listener
{
public:
    HarmonicEditor(ParameterRegistry& registry);
    ~HarmonicEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void parameterChanged(const juce::String& paramID, float newValue) override;

    // Meant to flex and fill whatever space its row leaves over -- no config field backing a
    // fixed size, so BaseComponent's default getFixedWidth()/getFixedHeight() (std::nullopt on
    // both axes) already makes this unconditionally resizable; no override needed.

private:
    struct Layout
    {
        int controlBarHeight = 12;
        int controlGap = 4;        // gap between viewport and control bar
        int contentPadding = 2;
        int labelHeight = 14;      // gap between volume and phase rows
        int textWidthThreshold = 12;
        int defaultSliderWidth = 15;
        int minZoom = 5;
        int maxZoom = 40;
        float harmonicTextScale = 0.561f;
    };

    static inline constexpr Layout layout = { 12, 4, 2, 14, 12, 15, 5, 40, 0.561f };
    static inline constexpr float  snapAmount = 0.03f;

    ParameterRegistry& registry;

    std::unique_ptr<PanelComponent>     harmonic_border_panel;
    std::unique_ptr<ViewportHorizontalComponent> harmonic_viewport;
    std::unique_ptr<PanelComponent>     harmonic_content_panel;

    std::unique_ptr<juce::Slider> harmonic_volumes[Constants::harmonicAmount];
    std::unique_ptr<juce::Slider> harmonic_phases[Constants::harmonicAmount];
    std::unique_ptr<juce::Label>  harmonic_labels[Constants::harmonicAmount];

    std::unique_ptr<juce::Label>  zoomLabel;
    std::unique_ptr<juce::Slider> zoomSlider;
    std::unique_ptr<juce::Label>  slopeLabel;
    std::unique_ptr<juce::Slider> slopeSlider;

    int harmonicSliderWidth = layout.defaultSliderWidth;

    void  createControls();
    void  repositionViewport(juce::Rectangle<int> viewportArea);
    static float calculateSlopedSliderValue(double paramValue, int harmonicIndex, double slopeAmount, bool snapToHalf = true);
    static float calculateInverseSlopedSliderValue(double sliderValue, int harmonicIndex, double slopeAmount, bool snapToHalf = true);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicEditor)
};