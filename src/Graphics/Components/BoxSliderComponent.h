/*
  ==============================================================================

    BoxSliderComponent.h
    Created: 1 Nov 2025 9:05:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

//==============================================================================
/*
*/

class BoxSliderComponent  : public juce::Slider
{
public:
    BoxSliderComponent();
    BoxSliderComponent(ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay, bool modulatable, bool reverseValue);
    ~BoxSliderComponent() override;
    void mouseDrag(const juce::MouseEvent& e);

    void paint (juce::Graphics&) override;

private:
    ColorManager::Type background;
    ColorManager::Type outline;
    ColorManager::Type valueDisplay;

    bool modulatable;
    bool reverseValue;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoxSliderComponent)
};
