/*
  ==============================================================================

    BoxSliderLookAndFeel.cpp
    Created: 8 Nov 2025 11:17:32am
    Author:  Projektor

  ==============================================================================
*/

#include "BoxSliderLookAndFeel.h"

BoxSliderLookAndFeel::BoxSliderLookAndFeel()
{

}

BoxSliderLookAndFeel::BoxSliderLookAndFeel(ColourManager::Type background, ColourManager::Type outline, ColourManager::Type valueDisplay)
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

    g.fillAll(ColourManager::getInstance().get(background));

    g.setColour(ColourManager::getInstance().get(outline));
    g.drawRect(slider.getLocalBounds(), 1);

    g.setColour(ColourManager::getInstance().get(valueDisplay));

    juce::Rectangle bounds = slider.getLocalBounds().reduced(1);

    if (slider.getWidth() > slider.getHeight())
    {
        // Horizontal: fill from left to right
        const int fillWidth = int(slider.getWidth() * val);
        g.fillRect(bounds.removeFromLeft(fillWidth));
    }
    else
    {
        // Vertical: fill from bottom to top
        const int fillHeight = int(slider.getHeight() * val);
        g.fillRect(bounds.removeFromBottom(fillHeight));
    }
}
