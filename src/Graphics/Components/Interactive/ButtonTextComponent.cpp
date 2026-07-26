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
}

ButtonTextComponent::~ButtonTextComponent()
{
}

void ButtonTextComponent::paint (juce::Graphics& g)
{
    g.fillAll (resolveColor(config.getBackgroundKey()));

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    // The 14.0f is hardcoded because this config carries no text-height field, unlike the menu
    // row's. Every button in the plugin therefore renders at one size regardless of its bounds.
    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText (label, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonTextComponent::resized()
{
}
