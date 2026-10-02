/*
  ==============================================================================

    OsWindowComponent.cpp
    Created: 2 Oct 2026 9:18:09pm
    Author:  Projektor

  ==============================================================================
*/

#include "OsWindowComponent.h"

#include "Core/Managers/ColorManager.h"

//==============================================================================

OsWindowComponent::OsWindowComponent(const juce::String& title, std::unique_ptr<juce::Component> content,
                                     int width, int height)
    : juce::DocumentWindow(title, ColorManager::getInstance().get(ColorManager::Background_1),
                           juce::DocumentWindow::closeButton | juce::DocumentWindow::minimiseButton)
{
    setUsingNativeTitleBar(true);
    setContentOwned(content.release(), false);
    setResizable(true, false);
    centreWithSize(width, height);
    setVisible(true);
}

void OsWindowComponent::closeButtonPressed()
{
    // A copy, so a handler that destroys this window does not destroy the function it is running.
    const auto handler = onCloseRequested;

    if (handler)
        handler();
}
