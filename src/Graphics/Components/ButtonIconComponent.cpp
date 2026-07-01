/*
  ==============================================================================

    ButtonIconComponent.cpp
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ButtonIconComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ButtonIconComponent::ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon)
    : config(ConfigFactory::getInstance().getButtonIconConfig(key)), icon(icon)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    currentBackground = ColorManager::getInstance().get(config.getBackground());
    currentOutline = ColorManager::getInstance().get(config.getOutline());
    currentIcon = ColorManager::getInstance().get(config.getIcon());
    hovering = false;
}

ButtonIconComponent::~ButtonIconComponent()
{
}


void ButtonIconComponent::mouseDown(const juce::MouseEvent& event)
{
    currentBackground = ColorManager::getInstance().get(config.getBackgroundClicked());
    currentOutline = ColorManager::getInstance().get(config.getOutlineClicked());
    currentIcon = ColorManager::getInstance().get(config.getIconClicked());
    repaint();
}

void ButtonIconComponent::mouseUp(const juce::MouseEvent& event)
{
    if (hovering) {
        currentBackground = ColorManager::getInstance().get(config.getBackgroundHover());
        currentOutline = ColorManager::getInstance().get(config.getOutlineHover());
        currentIcon = ColorManager::getInstance().get(config.getIconHover());
    }
    else {
        currentBackground = ColorManager::getInstance().get(config.getBackground());
        currentOutline = ColorManager::getInstance().get(config.getOutline());
        currentIcon = ColorManager::getInstance().get(config.getIcon());
    }
    if (onClick)
        onClick();
    repaint();
}

void ButtonIconComponent::mouseEnter(const juce::MouseEvent& event)
{
    hovering = true;
    currentBackground = ColorManager::getInstance().get(config.getBackgroundHover());
    currentOutline = ColorManager::getInstance().get(config.getOutlineHover());
    currentIcon = ColorManager::getInstance().get(config.getIconHover());
    repaint();
}

void ButtonIconComponent::mouseExit(const juce::MouseEvent& event)
{
    hovering = false;
    currentBackground = ColorManager::getInstance().get(config.getBackground());
    currentOutline = ColorManager::getInstance().get(config.getOutline());
    currentIcon = ColorManager::getInstance().get(config.getIcon());
    repaint();
}

void ButtonIconComponent::paint (juce::Graphics& g)
{
    g.fillAll (currentBackground);   // clear the background

    g.setColour (currentOutline);
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());   // draw an outline around the component

    g.setColour (currentIcon);
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText (icon, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonIconComponent::resized()
{
}
