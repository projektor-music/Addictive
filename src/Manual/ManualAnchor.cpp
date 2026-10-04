/*
  ==============================================================================

    ManualAnchor.cpp
    Created: 4 Oct 2026 10:46:28pm
    Author:  Projektor

  ==============================================================================
*/

#include "ManualAnchor.h"

#include "Core/Parameters/EditableParameter.h"
#include "Graphics/Components/ParameterEditable.h"

//==============================================================================

namespace
{
    const juce::Identifier chromeProperty { "manualChrome" };
}

void ManualAnchor::set(juce::Component& component, const juce::String& anchor)
{
    component.setComponentID(anchor);
}

juce::String ManualAnchor::of(juce::Component& component)
{
    if (component.getComponentID().isNotEmpty())
        return component.getComponentID();

    if (auto* editable = dynamic_cast<ParameterEditable*>(&component))
        if (const auto* parameter = editable->getEditableParameter())
            return parameter->getStorageId();

    return {};
}

void ManualAnchor::markChrome(juce::Component& component)
{
    component.getProperties().set(chromeProperty, true);
}

bool ManualAnchor::isWithinChrome(const juce::Component* component)
{
    for (auto* c = component; c != nullptr; c = c->getParentComponent())
        if (static_cast<bool>(c->getProperties()[chromeProperty]) || dynamic_cast<const juce::ScrollBar*>(c) != nullptr)
            return true;
    return false;
}
