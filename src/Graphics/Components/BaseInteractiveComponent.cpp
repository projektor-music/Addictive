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
    // The descendant's own hook before the owner's, so a descendant claiming the press for a gesture
    // of its own has seen it before anything an owner wired can act on it.
    pressBegan(e);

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

    performClick();
}

void BaseInteractiveComponent::performClick()
{
    // Guards everything the handler runs before. A click handler is allowed to destroy the
    // component it was invoked from -- a menu row whose handler rebuilds its own menu does exactly
    // that -- and the trailing repaint() would otherwise touch freed memory.
    const juce::Component::SafePointer<BaseInteractiveComponent> self(this);

    // Before onClick, so an owner's handler reads whatever state the click just produced rather
    // than the state it is about to leave.
    clicked();

    if (self == nullptr)
        return;

    if (onClick)
    {
        // Copied before the call rather than called through the member. Destroying a std::function
        // while its own body is executing is undefined behaviour, and a handler that destroys this
        // component destroys this member with it -- the copy on the stack outlives the object.
        auto callback = onClick;
        callback();
    }

    if (self != nullptr)
        repaint();
}

void BaseInteractiveComponent::pressBegan(const juce::MouseEvent&)
{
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
