/*
  ==============================================================================

    HorizontalViewport.cpp
    Created: 8 Nov 2025 1:58:15pm
    Author:  Projektor

  ==============================================================================
*/

#include <JuceHeader.h>
#include "HorizontalViewport.h"

//==============================================================================

HorizontalViewport::HorizontalViewport()
{
    // In your constructor, you should add any child components, and
    // initialise any special settings that your component needs.

}

HorizontalViewport::~HorizontalViewport()
{
}

void HorizontalViewport::mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel)
{
    if (auto* content = getViewedComponent())
    {
        const float scrollAmount = 150.0f;
        auto newX = getViewPositionX() - int(wheel.deltaY * scrollAmount);
        setViewPosition(newX, getViewPositionY());
    }
}
