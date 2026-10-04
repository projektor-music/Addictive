/*
  ==============================================================================

    Navigable.cpp
    Created: 4 Oct 2026 5:15:25pm
    Author:  Projektor

  ==============================================================================
*/

#include "Navigable.h"

//==============================================================================

namespace
{
    // Whether a ScopedKeyboardActivation is alive; the message thread is the only one that reads it.
    bool keyboardActivation = false;
}

Navigable::~Navigable()
{
}

std::vector<Navigable*> Navigable::getNavigationChildren()
{
    return collectNavigables(asNavigableComponent());
}

juce::Rectangle<int> Navigable::getNavigationSubItemBounds(int) const
{
    return {};
}

bool Navigable::adjustNavigationSubItem(int, int, int, bool)
{
    return false;
}

bool Navigable::adjust(int, int, bool)
{
    return false;
}

bool Navigable::adjustModulation(int, bool)
{
    return false;
}

bool Navigable::activate()
{
    return false;
}

bool Navigable::activateAlternative()
{
    return false;
}

void Navigable::notifyAccessibilityValueChanged()
{
    if (auto* handler = asNavigableComponent().getAccessibilityHandler())
        handler->notifyAccessibilityEvent(juce::AccessibilityEvent::valueChanged);
}

std::vector<Navigable*> Navigable::collectNavigables(juce::Component& root)
{
    std::vector<Navigable*> out;

    for (auto* child : root.getChildren())
        if (child->isVisible())
            appendResolved(*child, out);

    return out;
}

void Navigable::appendResolved(juce::Component& component, std::vector<Navigable*>& out)
{
    if (auto* navigable = dynamic_cast<Navigable*>(&component);
        navigable != nullptr && navigable->getNavigationRole() != Role::Transparent)
    {
        out.push_back(navigable);
        return;
    }

    const auto descendants = collectNavigables(component);
    out.insert(out.end(), descendants.begin(), descendants.end());
}

bool Navigable::isKeyboardActivationInProgress() noexcept
{
    return keyboardActivation;
}

Navigable::ScopedKeyboardActivation::ScopedKeyboardActivation() noexcept
{
    keyboardActivation = true;
}

Navigable::ScopedKeyboardActivation::~ScopedKeyboardActivation() noexcept
{
    keyboardActivation = false;
}
