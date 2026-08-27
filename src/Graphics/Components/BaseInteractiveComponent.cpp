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

void BaseInteractiveComponent::mouseDown(const juce::MouseEvent& e)
{
    // Before the press bookkeeping, so a descendant that raises something on right-click sees the
    // event first. It cannot cancel what follows -- see the callback's own documentation.
    if (onMouseDown)
        onMouseDown(e);

    pressed = true;
    repaint();
}

void BaseInteractiveComponent::mouseUp(const juce::MouseEvent&)
{
    pressed = false;

    // Before onClick, so an owner's handler reads whatever state the click just produced rather
    // than the state it is about to leave.
    clicked();

    if (onClick)
        onClick();

    repaint();
}

void BaseInteractiveComponent::clicked()
{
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
