/*
  ==============================================================================

    TextLabelDraggableComponent.cpp
    Created: 11 Jun 2026 10:12:39pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "TextLabelDraggableComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

TextLabelDraggableComponent::TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter)
    : config(ConfigFactory::getInstance().getTextLabelDraggableConfig(key)), parameter(parameter)
{
}

TextLabelDraggableComponent::~TextLabelDraggableComponent()
{
}

void TextLabelDraggableComponent::mouseDown(const juce::MouseEvent& e)
{
    dragStartY = e.getPosition().y;
    dragStartValue = parameter.getValue(); // normalised 0..1
    parameter.beginChangeGesture();
}

void TextLabelDraggableComponent::mouseDrag(const juce::MouseEvent& e)
{
    float dy = dragStartY - e.getPosition().y; // up = positive
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy * config.getSensitivity());
    parameter.setValueNotifyingHost(newValue);
    repaint();
}

void TextLabelDraggableComponent::mouseUp(const juce::MouseEvent&)
{
    parameter.endChangeGesture();
}

void TextLabelDraggableComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost(parameter.getDefaultValue());
    parameter.endChangeGesture();
    repaint();
}

void TextLabelDraggableComponent::paint(juce::Graphics& g)
{
    const auto& background   = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    const auto& outline      = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    const auto& valueDisplay = ConfigFactory::getInstance().getStateColorConfig(config.getValueDisplayKey());

	g.fillAll(ColorManager::getInstance().get(background.getBase()));   // set the background

    auto font = FontManager::getInstance().get(config.getFont());
    g.setFont(font.withHeight(18.0f));
	g.setColour(ColorManager::getInstance().get(valueDisplay.getBase()));
    float actualValue = parameter.convertFrom0to1(parameter.getValue());
    g.drawText(juce::String(actualValue, config.getDecimalPlaces()), getLocalBounds(), juce::Justification::centred);

	g.setColour(ColorManager::getInstance().get(outline.getBase()));
	g.drawRect(getLocalBounds(), 1);
}

void TextLabelDraggableComponent::resized()
{
    // This method is where you should set the bounds of any child
    // components that your component contains..

}
