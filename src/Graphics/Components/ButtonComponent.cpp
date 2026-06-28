/*
  ==============================================================================

    ButtonComponent.cpp
    Created: 26 Oct 2025 5:55:09pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonComponent.h"

//==============================================================================

ButtonComponent::ButtonComponent(const ButtonConfig& config, const std::string& label)
    : config(config), label(label)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    currentBackground = ColorManager::getInstance().get(config.getBackground());
    currentOutline = ColorManager::getInstance().get(config.getOutline());
    hovering = false;
}

ButtonComponent::~ButtonComponent()
{
}


void ButtonComponent::mouseDown(const juce::MouseEvent& event)
{
    currentBackground = ColorManager::getInstance().get(config.getBackgroundClicked());
    currentOutline = ColorManager::getInstance().get(config.getOutlineClicked());
    repaint();
}

void ButtonComponent::mouseUp(const juce::MouseEvent& event)
{
    if (hovering) {
        currentBackground = ColorManager::getInstance().get(config.getBackgroundHover());
        currentOutline = ColorManager::getInstance().get(config.getOutlineHover());
    }
    else {
        currentBackground = ColorManager::getInstance().get(config.getBackground());
        currentOutline = ColorManager::getInstance().get(config.getOutline());
    }
    if (onClick)
        onClick();
    repaint();
}

void ButtonComponent::mouseEnter(const juce::MouseEvent& event)
{
    hovering = true;
    currentBackground = ColorManager::getInstance().get(config.getBackgroundHover());
    currentOutline = ColorManager::getInstance().get(config.getOutlineHover());
    repaint();
}

void ButtonComponent::mouseExit(const juce::MouseEvent& event)
{
    hovering = false;
    currentBackground = ColorManager::getInstance().get(config.getBackground());
    currentOutline = ColorManager::getInstance().get(config.getOutline());
    repaint();
}

void ButtonComponent::paint (juce::Graphics& g)
{
    g.fillAll (currentBackground);   // clear the background

    g.setColour (currentOutline);
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());   // draw an outline around the component

    g.setColour (ColorManager::getInstance().get(config.getText()));
    g.setFont(FontManager::getInstance().get(FontManager::Small).withHeight(14.0f));
    g.drawText (label, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonComponent::resized()
{
}
