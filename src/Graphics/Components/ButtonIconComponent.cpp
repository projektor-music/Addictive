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
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

ButtonIconComponent::ButtonIconComponent(ConfigKeys::ButtonIconType key, const juce::String& icon)
    : config(ConfigFactory::getInstance().getButtonIconConfig(key)), icon(icon)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    const auto& outline    = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    const auto& iconColor   = ConfigFactory::getInstance().getStateColorConfig(config.getIconKey());
    currentBackground = ColorManager::getInstance().get(background.getBase());
    currentOutline    = ColorManager::getInstance().get(outline.getBase());
    currentIcon       = ColorManager::getInstance().get(iconColor.getBase());
    hovering = false;
}

ButtonIconComponent::~ButtonIconComponent()
{
}


void ButtonIconComponent::mouseDown(const juce::MouseEvent& event)
{
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getSelect());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getSelect());
    currentIcon = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getIconKey()).getSelect());
    repaint();
}

void ButtonIconComponent::mouseUp(const juce::MouseEvent& event)
{
    if (hovering) {
        currentBackground = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getHover());
        currentOutline = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getHover());
        currentIcon = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getIconKey()).getHover());
    }
    else {
        currentBackground = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getBase());
        currentOutline = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase());
        currentIcon = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getIconKey()).getBase());
    }
    if (onClick)
        onClick();
    repaint();
}

void ButtonIconComponent::mouseEnter(const juce::MouseEvent& event)
{
    hovering = true;
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getHover());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getHover());
    currentIcon = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getIconKey()).getHover());
    repaint();
}

void ButtonIconComponent::mouseExit(const juce::MouseEvent& event)
{
    hovering = false;
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getBase());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase());
    currentIcon = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getIconKey()).getBase());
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
