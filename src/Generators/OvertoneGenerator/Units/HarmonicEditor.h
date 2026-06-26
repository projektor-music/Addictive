/*
  ==============================================================================

    HarmonicEditor.h
    Created: 25 Jun 2026 10:11:34pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColourManager.h"

#include "Core/Parameters/ParameterRegistry.h"
#include "Core/Parameters/ParameterConfigs.h"

#include "Core/Util/Constants.h"

#include "Graphics/Components/PanelComponent.h"
#include "Graphics/Components/HorizontalViewport.h"
#include "Graphics/LookAndFeels/BoxSliderLookAndFeel.h"

//==============================================================================
/*
*/

class HarmonicEditor : public juce::Component,
    public juce::AudioProcessorValueTreeState::Listener
{
public:
    HarmonicEditor(ParameterRegistry& registry);
    ~HarmonicEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void parameterChanged(const juce::String& paramID, float newValue) override;

private:
    struct Layout
    {
        int controlBarHeight = 24;
        int contentPadding = 2;   // top gap inside scroll content
        int labelHeight = 18;  // vertical gap between the two slider rows
        int textWidthThreshold = 12;  // min slider width before harmonic labels appear
        int defaultSliderWidth = 15;
        int minZoom = 5;
        int maxZoom = 40;
    };

    static inline constexpr Layout layout{};
    static inline constexpr float  snapAmount = 0.03f;

    ParameterRegistry& registry;

    std::unique_ptr<PanelComponent>     harmonic_border_panel;
    std::unique_ptr<HorizontalViewport> harmonic_viewport;
    std::unique_ptr<PanelComponent>     harmonic_content_panel;

    std::unique_ptr<juce::Slider> harmonic_volumes[Constants::harmonicAmount];
    std::unique_ptr<juce::Slider> harmonic_phases[Constants::harmonicAmount];
    std::unique_ptr<juce::Label>  harmonic_labels[Constants::harmonicAmount];

    std::unique_ptr<juce::Label>  zoomLabel;
    std::unique_ptr<juce::Slider> zoomSlider;
    std::unique_ptr<juce::Label>  slopeLabel;
    std::unique_ptr<juce::Slider> slopeSlider;

    int harmonicSliderWidth = layout.defaultSliderWidth;

    BoxSliderLookAndFeel boxSliderLookAndFeel{
        ColourManager::Background_2,
        ColourManager::Foreground_2,
        ColourManager::Colour_1
    };

    void  createControls();
    void  repositionViewport(juce::Rectangle<int> viewportArea);
    float calculateSlopedSliderValue(double paramValue, int harmonicIndex, double slopeAmount);
    float calculateInverseSlopedSliderValue(double sliderValue, int harmonicIndex, double slopeAmount);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HarmonicEditor)
};