/*
  ==============================================================================

    MenuItemComponent.cpp
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#include <JuceHeader.h>
#include "MenuItemComponent.h"

#include "Graphics/Configs/ConfigFactory.h"
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

MenuItemComponent::MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index)
    : config(ConfigFactory::getInstance().getMenuItemConfig(key)), label(label), index(index)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
    const auto& background = ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey());
    const auto& outline    = ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey());
    const auto& text       = ConfigFactory::getInstance().getStateColorConfig(config.getTextKey());
    currentBackground = ColorManager::getInstance().get(background.getBase());
    currentOutline    = ColorManager::getInstance().get(outline.getBase());
    currentText       = ColorManager::getInstance().get(text.getBase());
    hovering = false;
}

MenuItemComponent::~MenuItemComponent()
{
}

void MenuItemComponent::mouseDown(const juce::MouseEvent& event)
{
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getSelect());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getSelect());
    currentText = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getTextKey()).getSelect());
    repaint();
}

void MenuItemComponent::mouseUp(const juce::MouseEvent& event)
{
    if (hovering) {
        currentBackground = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getHover());
        currentOutline = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getHover());
        currentText = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getTextKey()).getHover());
    }
    else {
        currentBackground = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getBase());
        currentOutline = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase());
        currentText = ColorManager::getInstance().get(
            ConfigFactory::getInstance().getStateColorConfig(config.getTextKey()).getBase());
    }
    if (onClick)
        onClick();
    repaint();
}

void MenuItemComponent::mouseEnter(const juce::MouseEvent& event)
{
    hovering = true;
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getHover());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getHover());
    currentText = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getTextKey()).getHover());
    repaint();
}

void MenuItemComponent::mouseExit(const juce::MouseEvent& event)
{
    hovering = false;
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getBase());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getBase());
    currentText = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getTextKey()).getBase());
    repaint();
}

void MenuItemComponent::paint (juce::Graphics& g)
{
    g.fillAll (currentBackground);

    g.setColour (currentOutline);
    g.drawLine(0.0f, (float) getHeight() - 0.5f, (float) getWidth(), (float) getHeight() - 0.5f, config.getOutlineWidth());

    g.setColour (currentText);
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight((float) config.getTextHeight()));
    g.drawText (label, getLocalBounds().withTrimmedLeft(config.getTextOffset()),
                juce::Justification::centredLeft, true);
}

void MenuItemComponent::resized()
{
}
