/*
  ==============================================================================

    BoxSliderHorizontalComponent.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/BoxSliderHorizontalConfig.h"

#include "Graphics/Components/BaseInteractiveSliderComponent.h"

//==============================================================================
/*
*/

class BoxSliderHorizontalComponent  : public BaseInteractiveSliderComponent
{
public:
    // A horizontal box slider. Style (horizontal, no text box) and drag behaviour (relative
    // drag at config.getDragSensitivity(), Ctrl for fine adjustment) are set up here; the
    // caller still supplies the value range, since horizontal sliders vary (zoom, slope, ...).
    explicit BoxSliderHorizontalComponent(ConfigKeys::BoxSliderHorizontalType key);
    ~BoxSliderHorizontalComponent() override;

    // Duplicated derivation, not forwarded: BoxSliderHorizontalConfig no longer carries its own
    // isResizable() (the two per-axis optionals are the single source of truth), and this class
    // stands outside the BaseComponent hierarchy (it derives juce::Slider, which can't be
    // multiple-inherited alongside a Component-rooted base) so it can't share BaseComponent's own
    // derived isResizable(). Keep this expression identical to BaseComponent's.
    [[nodiscard]] bool isResizable() const override
    { return !config.getFixedWidth().has_value() && !config.getFixedHeight().has_value(); }

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    void paint (juce::Graphics&) override;

private:
    const BoxSliderHorizontalConfig& config;

    juce::Point<float> lastDragPos;   // previous mouse position, for incremental drag
    double dragProportion = 0.0;      // accumulated 0..1 position, unsnapped, so snapping never stalls fine drags

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoxSliderHorizontalComponent)
};
