/*
  ==============================================================================

    BaseInteractiveSliderComponent.cpp

  ==============================================================================
*/

#include "BaseInteractiveSliderComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

BaseInteractiveSliderComponent::BaseInteractiveSliderComponent()
{
    setWantsKeyboardFocus(true);
}

BaseInteractiveSliderComponent::~BaseInteractiveSliderComponent()
{
}

void BaseInteractiveSliderComponent::mouseDown(const juce::MouseEvent& e)
{
    juce::Slider::mouseDown(e);
    pressed = true;
    repaint();
}

void BaseInteractiveSliderComponent::mouseUp(const juce::MouseEvent& e)
{
    juce::Slider::mouseUp(e);
    pressed = false;
    repaint();
}

void BaseInteractiveSliderComponent::mouseEnter(const juce::MouseEvent& e)
{
    juce::Slider::mouseEnter(e);
    hovering = true;
    repaint();
}

void BaseInteractiveSliderComponent::mouseExit(const juce::MouseEvent& e)
{
    juce::Slider::mouseExit(e);
    hovering = false;
    repaint();
}

std::optional<StateColorConfig::State> BaseInteractiveSliderComponent::currentState() const
{
    if (pressed)  return StateColorConfig::State::Select;
    if (hovering) return StateColorConfig::State::Hover;
    return std::nullopt;
}

juce::Colour BaseInteractiveSliderComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    return ConfigFactory::getInstance().getStateColorConfig(key).getColor(currentState());
}
