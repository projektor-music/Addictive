/*
  ==============================================================================

    ViewportHorizontalComponent.cpp
    Created: 8 Nov 2025 1:58:15pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "ViewportHorizontalComponent.h"

#include "Graphics/Configs/ConfigFactory.h"

//==============================================================================

ViewportHorizontalComponent::ViewportHorizontalComponent(ConfigKeys::ViewportHorizontalType key)
    : config(ConfigFactory::getInstance().getViewportHorizontalConfig(key))
{
}

ViewportHorizontalComponent::~ViewportHorizontalComponent()
{
}

void ViewportHorizontalComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (auto* content = getViewedComponent())
    {
        // Pixels travelled per unit of wheel movement. A hardcoded constant rather than a config
        // field -- this config carries no styling values at all yet.
        const float scrollAmount = 150.0f;
        auto newX = getViewPositionX() - int(wheel.deltaY * scrollAmount);
        setViewPosition(newX, getViewPositionY());
    }
}
