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
#include "Graphics/Configs/Shared/StateColorConfig.h"

//==============================================================================

ButtonTextComponent::ButtonTextComponent(ConfigKeys::ButtonTextType key, const std::string& label)
    : config(ConfigFactory::getInstance().getButtonTextConfig(key)), label(label)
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

ButtonTextComponent::~ButtonTextComponent()
{
}


void ButtonTextComponent::mouseDown(const juce::MouseEvent& event)
{
    currentBackground = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getBackgroundKey()).getSelect());
    currentOutline = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getOutlineKey()).getSelect());
    currentText = ColorManager::getInstance().get(
        ConfigFactory::getInstance().getStateColorConfig(config.getTextKey()).getSelect());
    repaint();
}

void ButtonTextComponent::mouseUp(const juce::MouseEvent& event)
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

void ButtonTextComponent::mouseEnter(const juce::MouseEvent& event)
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

void ButtonTextComponent::mouseExit(const juce::MouseEvent& event)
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
