/*
  ==============================================================================

    HorizontalViewport.h
    Created: 8 Nov 2025 1:58:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
*/

class HorizontalViewport  : public juce::Viewport
{
public:
    HorizontalViewport();
    ~HorizontalViewport() override;

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HorizontalViewport)
};
