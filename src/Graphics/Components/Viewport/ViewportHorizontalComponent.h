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

#include "Graphics/Components/BaseViewportComponent.h"

//==============================================================================
/*
*/

class ViewportHorizontalComponent  : public BaseViewportComponent
{
public:
    explicit ViewportHorizontalComponent(ConfigKeys::ViewportHorizontalType key);
    ~ViewportHorizontalComponent() override;

    [[nodiscard]] bool isResizable() const override { return config.isResizable(); }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    const ViewportHorizontalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportHorizontalComponent)
};
