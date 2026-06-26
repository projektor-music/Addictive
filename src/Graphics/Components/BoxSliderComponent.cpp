/*
  ==============================================================================

    BoxSliderComponent.cpp
    Created: 1 Nov 2025 9:05:14pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "BoxSliderComponent.h"

//==============================================================================

BoxSliderComponent::BoxSliderComponent()
{
}

BoxSliderComponent::BoxSliderComponent(ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay, bool modulatable, bool reverseValue)
    :background(background),
    outline(outline),
    valueDisplay(valueDisplay),
    modulatable(modulatable),
    reverseValue(reverseValue)
{
}

BoxSliderComponent::~BoxSliderComponent()
{
}

void BoxSliderComponent::mouseDrag(const juce::MouseEvent& e)
{
    juce::Slider::mouseDrag(e); 
    repaint();
}

void BoxSliderComponent::paint (juce::Graphics& g)
{
    auto val = juce::jlimit(0.0, 1.0, getValue());

    g.fillAll (ColorManager::getInstance().get(background));   // clear the background

    g.setColour (ColorManager::getInstance().get(outline));
    g.drawRect (getLocalBounds(), 1);   // draw an outline around the component

    g.setColour (ColorManager::getInstance().get(valueDisplay));

    juce::Rectangle bounds = getLocalBounds().reduced(1);
    int width = bounds.getWidth();
    int height = bounds.getHeight();

    if (width > height)
    {
        const int fillWidth = int(width * val);
        g.fillRect(bounds.removeFromLeft(fillWidth));
    }
    else
    {
        const int fillHeight = int(height * val);
        g.fillRect(bounds.removeFromBottom(fillHeight));
    }
}
