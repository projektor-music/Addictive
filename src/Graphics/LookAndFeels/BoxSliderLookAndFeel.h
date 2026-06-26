/*
  ==============================================================================

    BoxSliderLookAndFeel.h
    Created: 8 Nov 2025 11:17:32am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Core/Managers/ColorManager.h"

//==============================================================================
/*
*/

class BoxSliderLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BoxSliderLookAndFeel();
    BoxSliderLookAndFeel(ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay);

    void setSlopeAmount(float slope);
    float getSlopeAmount();

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
        float sliderPos, float minSliderPos, float maxSliderPos,
        const juce::Slider::SliderStyle style, juce::Slider& slider) override;
private:
    ColorManager::Type background;
    ColorManager::Type outline;
    ColorManager::Type valueDisplay;

    float slopeAmount = 0.0f;
};