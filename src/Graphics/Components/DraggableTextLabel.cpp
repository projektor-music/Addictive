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

DraggableTextLabel::DraggableTextLabel(const DraggableTextLabelConfig& config, juce::RangedAudioParameter& parameter, int decimalPlaces)
    : config(config), parameter(parameter), decimalPlaces(decimalPlaces)
{
}

DraggableTextLabel::~DraggableTextLabel()
{
}

void DraggableTextLabel::mouseDown(const juce::MouseEvent& e)
{
    dragStartY = e.getPosition().y;
    dragStartValue = parameter.getValue(); // normalised 0..1
    parameter.beginChangeGesture();
}

void DraggableTextLabel::mouseDrag(const juce::MouseEvent& e)
{
    float dy = dragStartY - e.getPosition().y; // up = positive
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy * Constants::draggableTextLabelSensitivity);
    parameter.setValueNotifyingHost(newValue);
    repaint();
}

void DraggableTextLabel::mouseUp(const juce::MouseEvent&)
{
    parameter.endChangeGesture();
}

void DraggableTextLabel::mouseDoubleClick(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
    repaint();
}

void DraggableTextLabel::paint(juce::Graphics& g)
{
	g.fillAll(ColorManager::getInstance().get(config.getBackground()));   // set the background

    auto font = FontManager::getInstance().get(FontManager::Main);
    g.setFont(font.withHeight(18.0f));
	g.setColour(ColorManager::getInstance().get(config.getValueDisplay()));
    float actualValue = parameter.convertFrom0to1(parameter.getValue());
    g.drawText(juce::String(actualValue, decimalPlaces), getLocalBounds(), juce::Justification::centred);

	g.setColour(ColorManager::getInstance().get(config.getOutline()));
	g.drawRect(getLocalBounds(), 1);
}

void DraggableTextLabel::resized()
{
    // This method is where you should set the bounds of any child
    // components that your component contains..

}
