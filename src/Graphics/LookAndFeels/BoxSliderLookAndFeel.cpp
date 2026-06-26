/*
  ==============================================================================

    BoxSliderLookAndFeel.cpp
    Created: 8 Nov 2025 11:17:32am
    Author:  Projektor

  ==============================================================================
*/

#include "BoxSliderLookAndFeel.h"

//==============================================================================

BoxSliderLookAndFeel::BoxSliderLookAndFeel()
{

}

BoxSliderLookAndFeel::BoxSliderLookAndFeel(ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay)
    :background(background), outline(outline), valueDisplay(valueDisplay)
{
}
void BoxSliderLookAndFeel::setSlopeAmount(float slope) 
{ 
    slopeAmount = slope; 
}
float BoxSliderLookAndFeel::getSlopeAmount()
{ 
    return slopeAmount; 
}

void BoxSliderLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
    float sliderPos, float minSliderPos, float maxSliderPos,
    const juce::Slider::SliderStyle style, juce::Slider& slider)
{

    float val = (slider.getValue() - slider.getMinimum()) /
        (slider.getMaximum() - slider.getMinimum());
    val = juce::jlimit(0.0f, 1.0f, val);

    g.fillAll(ColorManager::getInstance().get(background));

    g.setColour(ColorManager::getInstance().get(outline));
    g.drawRect(slider.getLocalBounds(), 1);

    g.setColour(ColorManager::getInstance().get(valueDisplay));

    juce::Rectangle bounds = slider.getLocalBounds().reduced(1);

    if (style == juce::Slider::LinearHorizontal || style == juce::Slider::LinearBar)
    {
        const int fillWidth = int(slider.getWidth() * val);
        g.fillRect(bounds.removeFromLeft(fillWidth));
    }
    else
    {
        const int fillHeight = int(slider.getHeight() * val);
        g.fillRect(bounds.removeFromBottom(fillHeight));
    }
}
