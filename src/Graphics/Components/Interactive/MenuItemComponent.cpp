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

//==============================================================================

MenuItemComponent::MenuItemComponent(ConfigKeys::MenuItemType key, const juce::String& label, int index)
    : config(ConfigFactory::getInstance().getMenuItemConfig(key)), label(label), index(index)
{
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
    setInterceptsMouseClicks(true, false);
}

MenuItemComponent::~MenuItemComponent()
{
}

void MenuItemComponent::paint (juce::Graphics& g)
{
    g.fillAll (resolveColor(config.getBackgroundKey()));

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawLine(0.0f, (float) getHeight() - 0.5f, (float) getWidth(), (float) getHeight() - 0.5f, config.getOutlineWidth());

    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(resolveTextHeight(config.getTextHeight())));
    g.drawText (label, getLocalBounds().withTrimmedLeft(config.getTextOffset()),
                juce::Justification::centredLeft, true);
}

void MenuItemComponent::resized()
{
}
