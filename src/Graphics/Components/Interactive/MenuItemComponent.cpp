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
}

MenuItemComponent::~MenuItemComponent()
{
}

juce::Colour MenuItemComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    const auto& stateColors = ConfigFactory::getInstance().getStateColorConfig(key);
    switch (currentState())
    {
        case State::Select: return ColorManager::getInstance().get(stateColors.getSelect());
        case State::Hover:  return ColorManager::getInstance().get(stateColors.getHover());
        default:            return ColorManager::getInstance().get(stateColors.getBase());
    }
}

void MenuItemComponent::mouseDown(const juce::MouseEvent& event) { pressed = true; repaint(); }

void MenuItemComponent::mouseUp(const juce::MouseEvent& event)
{
    pressed = false;
    if (onClick)
        onClick();
    repaint();
}

void MenuItemComponent::mouseEnter(const juce::MouseEvent& event) { hovering = true; repaint(); }
void MenuItemComponent::mouseExit(const juce::MouseEvent& event)  { hovering = false; repaint(); }

void MenuItemComponent::paint (juce::Graphics& g)
{
    g.fillAll (resolveColor(config.getBackgroundKey()));

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawLine(0.0f, (float) getHeight() - 0.5f, (float) getWidth(), (float) getHeight() - 0.5f, config.getOutlineWidth());

    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight((float) config.getTextHeight()));
    g.drawText (label, getLocalBounds().withTrimmedLeft(config.getTextOffset()),
                juce::Justification::centredLeft, true);
}

void MenuItemComponent::resized()
{
}
