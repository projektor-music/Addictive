/*
  ==============================================================================

    DraggableTextLabel.cpp
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "DraggableTextLabel.h"

//==============================================================================

DraggableTextLabel::DraggableTextLabel(juce::RangedAudioParameter& parameter, int decimalPlaces, ColorManager::Type background, ColorManager::Type outline, ColorManager::Type valueDisplay)
    : parameter(parameter), decimalPlaces(decimalPlaces), background(background), outline(outline), valueDisplay(valueDisplay)  
{
    // In your constructor, you should add any child components, and
    // initialise any special settings that your component needs.

}

DraggableTextLabel::~DraggableTextLabel()
{
}

void DraggableTextLabel::paint(juce::Graphics& g)
{
	g.fillAll(ColorManager::getInstance().get(background));   // set the background

    auto font = FontManager::getInstance().get(FontManager::Main);
    g.setFont(font.withHeight(18.0f));
	g.setColour(ColorManager::getInstance().get(valueDisplay));

    float actualValue = parameter.convertFrom0to1(parameter.getValue());
    g.drawText(juce::String(actualValue, decimalPlaces), getLocalBounds(), juce::Justification::centred);

	g.setColour(ColorManager::getInstance().get(outline));
	g.drawRect(getLocalBounds(), 1);    
}

void DraggableTextLabel::resized()
{
    // This method is where you should set the bounds of any child
    // components that your component contains..

}
