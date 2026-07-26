/*
  ==============================================================================

    BoxSliderHorizontalComponent.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/BoxSliderHorizontalConfig.h"

#include "Graphics/Components/BaseInteractiveSliderComponent.h"

//==============================================================================
/**
    A horizontal box slider: a filled bar that grows rightwards, with no text box and no thumb.

    Style and drag behaviour are both established in the constructor, so a caller supplies only a
    config key. Colours come from the config's roles and follow hover/press state automatically.

    The drag is driven by this class rather than by juce::Slider, so that the fine-adjust modifier
    is read live on every mouse event -- see mouseDrag().
*/
class BoxSliderHorizontalComponent  : public BaseInteractiveSliderComponent
{
public:
    /**
        Resolves `key`'s config and configures the slider's style and drag mode.

        Holds the resolved config by reference for its whole lifetime, so it tracks a later style
        edit rather than snapshotting one. Throws if `key` was never registered.

        The value range is deliberately NOT set here, unlike the vertical slider's fixed 0..1 --
        horizontal sliders carry unrelated quantities (a zoom in pixels, a slope fraction), so the
        caller sets its own range afterwards.
    */
    explicit BoxSliderHorizontalComponent(ConfigKeys::BoxSliderHorizontalType key);
    ~BoxSliderHorizontalComponent() override;

    /**
        True only when both axes flex.

        The expression is duplicated from BaseComponent rather than forwarded, because this class
        derives juce::Slider and so cannot inherit it. Keep the two identical: the config's two
        per-axis optionals are the single source of truth, and the config deliberately carries no
        isResizable() field of its own for them to disagree with.
    */
    [[nodiscard]] bool isResizable() const override
    { return !config.getFixedWidth().has_value() && !config.getFixedHeight().has_value(); }

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    void paint (juce::Graphics&) override;

private:
    const BoxSliderHorizontalConfig& config;

    // Previous mouse position, so each drag event contributes only its own delta.
    juce::Point<float> lastDragPos;

    // The drag's accumulated position, 0..1, kept UNSNAPPED. Accumulating the snapped value
    // instead would stall a fine drag completely: every small delta would be rounded away before
    // it could add up to one step.
    double dragProportion = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoxSliderHorizontalComponent)
};
