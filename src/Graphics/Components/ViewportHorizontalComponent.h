/*
  ==============================================================================

    ViewportHorizontalComponent.h
    Created: 8 Nov 2025 1:58:15pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/ViewportHorizontalConfig.h"

//==============================================================================
/*
*/

class ViewportHorizontalComponent  : public juce::Viewport
{
public:
    explicit ViewportHorizontalComponent(ConfigKeys::ViewportHorizontalType key);
    ~ViewportHorizontalComponent() override;

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    const ViewportHorizontalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportHorizontalComponent)
};
