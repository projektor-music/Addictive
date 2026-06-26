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
    // In your constructor, you should add any child components, and
    // initialise any special settings that your component needs.

}

BoxSliderComponent::BoxSliderComponent(ColourManager::Type background, ColourManager::Type outline, ColourManager::Type valueDisplay, bool modulatable, bool reverseValue)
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

    g.fillAll (ColourManager::getInstance().get(background));   // clear the background

    g.setColour (ColourManager::getInstance().get(outline));
    g.drawRect (getLocalBounds(), 1);   // draw an outline around the component

    g.setColour (ColourManager::getInstance().get(valueDisplay));

    juce::Rectangle bounds = getLocalBounds().reduced(1);
    int width = bounds.getWidth();
    int height = bounds.getHeight();

    if (width > height)
    {
        // Horizontal: fill from left to right
        const int fillWidth = int(width * val);
        g.fillRect(bounds.removeFromLeft(fillWidth));
    }
    else
    {
        // Vertical: fill from bottom to top
        const int fillHeight = int(height * val);
        g.fillRect(bounds.removeFromBottom(fillHeight));
    }
	auto localBounds = getLocalBounds();
}
