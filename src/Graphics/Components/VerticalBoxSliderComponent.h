/*
  ==============================================================================

    VerticalBoxSliderComponent.h
    Created: 1 Nov 2025 9:05:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/Components/VerticalBoxSliderConfig.h"

//==============================================================================
/*
*/

class VerticalBoxSliderComponent  : public juce::Slider
{
public:
    // A vertical 0..1 box slider. Style (vertical, no text box, 0..1 range, linear skew) and
    // drag behaviour (relative drag at config.getDragSensitivity(), Ctrl for fine adjustment)
    // are all set up here, so callers only supply the config.
    explicit VerticalBoxSliderComponent(const VerticalBoxSliderConfig& config);
    ~VerticalBoxSliderComponent() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    void paint (juce::Graphics&) override;

private:
    const VerticalBoxSliderConfig& config;

    juce::Point<float> lastDragPos;   // previous mouse position, for incremental drag
    double dragProportion = 0.0;      // accumulated 0..1 position, unsnapped, so snapping never stalls fine drags

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VerticalBoxSliderComponent)
};
