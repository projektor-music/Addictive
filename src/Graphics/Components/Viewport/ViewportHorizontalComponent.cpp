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

void ViewportHorizontalComponent::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (auto* content = getViewedComponent())
    {
        auto newX = getViewPositionX() - int(wheel.deltaY * config.getScrollAmount());
        setViewPosition(newX, getViewPositionY());
    }
}

void ViewportHorizontalComponent::visibleAreaChanged(const juce::Rectangle<int>&)
{
    if (onVisibleAreaChanged != nullptr)
        onVisibleAreaChanged();
}
