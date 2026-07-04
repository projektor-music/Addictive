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
}

ButtonTextComponent::~ButtonTextComponent()
{
}

juce::Colour ButtonTextComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    const auto& stateColors = ConfigFactory::getInstance().getStateColorConfig(key);
    switch (currentState())
    {
        case State::Select: return ColorManager::getInstance().get(stateColors.getSelect());
        case State::Hover:  return ColorManager::getInstance().get(stateColors.getHover());
        default:            return ColorManager::getInstance().get(stateColors.getBase());
    }
}

void ButtonTextComponent::mouseDown(const juce::MouseEvent& event) { pressed = true; repaint(); }

void ButtonTextComponent::mouseUp(const juce::MouseEvent& event)
{
    pressed = false;
    if (onClick)
        onClick();
    repaint();
}

void ButtonTextComponent::mouseEnter(const juce::MouseEvent& event) { hovering = true; repaint(); }
void ButtonTextComponent::mouseExit(const juce::MouseEvent& event)  { hovering = false; repaint(); }

void ButtonTextComponent::paint (juce::Graphics& g)
{
    g.fillAll (resolveColor(config.getBackgroundKey()));   // clear the background

    g.setColour (resolveColor(config.getOutlineKey()));
    g.drawRoundedRectangle(getLocalBounds().toFloat(), config.getOutlineRounding(), config.getOutlineWidth());   // draw an outline around the component

    g.setColour (resolveColor(config.getTextKey()));
    g.setFont(FontManager::getInstance().get(config.getFont()).withHeight(14.0f));
    g.drawText (label, getLocalBounds(),
                juce::Justification::centred, true);
}

void ButtonTextComponent::resized()
{
}
