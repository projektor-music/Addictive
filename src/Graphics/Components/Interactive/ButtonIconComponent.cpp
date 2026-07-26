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
}

ButtonIconComponent::~ButtonIconComponent()
{
}

void ButtonIconComponent::paint (juce::Graphics& g)
{
    g.fillAll (resolveColor(config.getBackgroundKey()));

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());

    // The 14.0f is hardcoded because this config carries no text-height field, unlike the menu
    // row's. Every button in the plugin therefore renders at one size regardless of its bounds.
    g.setColour (resolveColor(config.getIconKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText (icon, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonIconComponent::resized()
{
}
