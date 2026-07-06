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

//==============================================================================

TextLabelDraggableComponent::TextLabelDraggableComponent(ConfigKeys::TextLabelDraggableType key, juce::RangedAudioParameter& parameter)
    : config(ConfigFactory::getInstance().getTextLabelDraggableConfig(key)), parameter(parameter)
{
    onClick = [this]
    {
        this->parameter.endChangeGesture();
        dragging = false;

        if (dragSource)
        {
            dragSource->enableUnboundedMouseMovement(false);
            dragSource.reset();
        }
    };
}

TextLabelDraggableComponent::~TextLabelDraggableComponent()
{
}

void TextLabelDraggableComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging)
    {
        dragging = true;
        dragStartValue = parameter.getValue(); // normalised 0..1
        parameter.beginChangeGesture();
        dragSource = e.source;
        dragSource->enableUnboundedMouseMovement(true);
    }

    const bool ctrlDown = juce::ModifierKeys::getCurrentModifiersRealtime().isCtrlDown();
    const float sensitivity = ctrlDown ? config.getSensitivity() / 4.0f   // Ctrl -> 1/4 responsiveness
                                        : config.getSensitivity();

    float dy = (float) (e.getMouseDownPosition().y - e.getPosition().y); // up = positive
    float newValue = juce::jlimit(0.0f, 1.0f, dragStartValue + dy * sensitivity);
    parameter.setValueNotifyingHost(newValue);
    repaint();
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
    g.fillAll(resolveColor(config.getBackgroundKey()));   // set the background

    auto font = FontManager::getInstance().get(config.getFont());
    g.setFont(font.withHeight(18.0f));
    g.setColour(resolveColor(config.getValueDisplayKey()));
    float actualValue = parameter.convertFrom0to1(parameter.getValue());
    g.drawText(juce::String(actualValue, config.getDecimalPlaces()), getLocalBounds(), juce::Justification::centred);

    g.setColour(resolveColor(config.getOutlineKey()));
    g.drawRect(getLocalBounds(), 1);
}

void TextLabelDraggableComponent::resized()
{
    // This method is where you should set the bounds of any child
    // components that your component contains..

}
