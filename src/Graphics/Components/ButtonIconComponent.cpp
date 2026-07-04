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
}

ButtonIconComponent::~ButtonIconComponent()
{
}

juce::Colour ButtonIconComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    const auto& stateColors = ConfigFactory::getInstance().getStateColorConfig(key);
    switch (currentState())
    {
        case State::Select: return ColorManager::getInstance().get(stateColors.getSelect());
        case State::Hover:  return ColorManager::getInstance().get(stateColors.getHover());
        default:            return ColorManager::getInstance().get(stateColors.getBase());
    }
}

void ButtonIconComponent::mouseDown(const juce::MouseEvent& event) { pressed = true; repaint(); }

void ButtonIconComponent::mouseUp(const juce::MouseEvent& event)
{
    pressed = false;
    if (onClick)
        onClick();
    repaint();
}

void ButtonIconComponent::mouseEnter(const juce::MouseEvent& event) { hovering = true; repaint(); }
void ButtonIconComponent::mouseExit(const juce::MouseEvent& event)  { hovering = false; repaint(); }

void ButtonIconComponent::paint (juce::Graphics& g)
{
    g.fillAll (resolveColor(config.getBackgroundKey()));   // clear the background

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());   // draw an outline around the component

    g.setColour (resolveColor(config.getIconKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText (icon, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonIconComponent::resized()
{
}
