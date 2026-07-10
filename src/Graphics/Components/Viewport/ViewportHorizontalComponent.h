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

    // Duplicated derivation, not forwarded: ViewportHorizontalConfig no longer carries its own
    // isResizable() (the two per-axis optionals are the single source of truth), and this class
    // stands outside the BaseComponent hierarchy so it can't share BaseComponent's own derived
    // isResizable() -- see docs/conventions.md's "Component family / base-class structure".
    [[nodiscard]] bool isResizable() const override
    { return !config.getFixedWidth().has_value() && !config.getFixedHeight().has_value(); }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    const ViewportHorizontalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportHorizontalComponent)
};
