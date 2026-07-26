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
    // stands outside the BaseComponent hierarchy (it derives juce::Viewport, which can't be
    // multiple-inherited alongside a Component-rooted base) so it can't share BaseComponent's own
    // derived isResizable(). Keep this expression identical to BaseComponent's.
    [[nodiscard]] bool isResizable() const override
    { return !config.getFixedWidth().has_value() && !config.getFixedHeight().has_value(); }

    void mouseWheelMove(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel) override;

private:
    const ViewportHorizontalConfig& config;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ViewportHorizontalComponent)
};
