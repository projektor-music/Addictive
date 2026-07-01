/*
  ==============================================================================

    ButtonTextComponent.cpp
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonTextComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ButtonTextComponent::ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)
    : config(ConfigFactory::getInstance().getButtonTextConfig(key)), label(label)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    currentBackground = ColorManager::getInstance().get(config.getBackground());
    currentOutline = ColorManager::getInstance().get(config.getOutline());
    currentText = ColorManager::getInstance().get(config.getText());
    hovering = false;
}

ButtonTextComponent::~ButtonTextComponent()
{
}


void ButtonTextComponent::mouseDown(const juce::MouseEvent& event)
{
    currentBackground = ColorManager::getInstance().get(config.getBackgroundClicked());
    currentOutline = ColorManager::getInstance().get(config.getOutlineClicked());
    currentText = ColorManager::getInstance().get(config.getTextClicked());
    repaint();
}

void ButtonTextComponent::mouseUp(const juce::MouseEvent& event)
{
    if (hovering) {
        currentBackground = ColorManager::getInstance().get(config.getBackgroundHover());
        currentOutline = ColorManager::getInstance().get(config.getOutlineHover());
        currentText = ColorManager::getInstance().get(config.getTextHover());
    }
    else {
        currentBackground = ColorManager::getInstance().get(config.getBackground());
        currentOutline = ColorManager::getInstance().get(config.getOutline());
        currentText = ColorManager::getInstance().get(config.getText());
    }
    if (onClick)
        onClick();
    repaint();
}

void ButtonTextComponent::mouseEnter(const juce::MouseEvent& event)
{
    hovering = true;
    currentBackground = ColorManager::getInstance().get(config.getBackgroundHover());
    currentOutline = ColorManager::getInstance().get(config.getOutlineHover());
    currentText = ColorManager::getInstance().get(config.getTextHover());
    repaint();
}

void ButtonTextComponent::mouseExit(const juce::MouseEvent& event)
{
    hovering = false;
    currentBackground = ColorManager::getInstance().get(config.getBackground());
    currentOutline = ColorManager::getInstance().get(config.getOutline());
    currentText = ColorManager::getInstance().get(config.getText());
    repaint();
}

void ButtonTextComponent::paint (juce::Graphics& g)
{
    g.fillAll (currentBackground);   // clear the background

    g.setColour (currentOutline);
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());   // draw an outline around the component

    g.setColour (currentText);
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText (label, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonTextComponent::resized()
{
}
