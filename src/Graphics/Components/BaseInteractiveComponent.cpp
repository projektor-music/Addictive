/*
  ==============================================================================

    BaseInteractiveComponent.cpp

  ==============================================================================
*/

#include "BaseInteractiveComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

BaseInteractiveComponent::~BaseInteractiveComponent()
{
}

void BaseInteractiveComponent::mouseDown(const juce::MouseEvent&) { pressed = true; repaint(); }

void BaseInteractiveComponent::mouseUp(const juce::MouseEvent&)
{
    pressed = false;
    if (onClick)
        onClick();
    repaint();
}

void BaseInteractiveComponent::mouseEnter(const juce::MouseEvent&)
{
    hovering = true;
    repaint();

    // After the flag and the repaint, so a handler that opens something sees this component already
    // in its hovered state rather than one frame behind.
    if (onHoverEnter)
        onHoverEnter();
}
void BaseInteractiveComponent::mouseExit(const juce::MouseEvent&)  { hovering = false; repaint(); }

std::optional<StateColorConfig::State> BaseInteractiveComponent::currentState() const
{
    if (pressed)  return StateColorConfig::State::Select;
    if (hovering) return StateColorConfig::State::Hover;
    return std::nullopt;
}

juce::Colour BaseInteractiveComponent::resolveColor(ConfigKeys::StateColorType key) const
{
    return ConfigFactory::getInstance().getStateColorConfig(key).getColor(currentState());
}
