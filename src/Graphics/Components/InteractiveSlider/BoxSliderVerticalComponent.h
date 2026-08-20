/*
  ==============================================================================

    BoxSliderVerticalComponent.h
    Created: 1 Nov 2025 9:05:14pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/BoxSliderVerticalConfig.h"

#include "Graphics/Components/BaseInteractiveSliderComponent.h"

//==============================================================================
/**
    A vertical box slider: a filled bar that grows upwards, with no text box and no thumb.

    Style and drag behaviour are both established in the constructor, so a caller supplies only a
    config key. Colours come from the config's roles and follow hover/press state automatically.

    The drag is driven by this class rather than by juce::Slider, so that the fine-adjust modifier
    is read live on every mouse event -- see mouseDrag().
*/
class BoxSliderVerticalComponent  : public BaseInteractiveSliderComponent
{
public:
    /**
        Resolves `key`'s config and configures the slider's style and drag mode.

        Holds the resolved config by reference for its whole lifetime, so it tracks a later style
        edit rather than snapshotting one. Throws if `key` was never registered.

        The 0..1 range is fixed here rather than left to the caller: every vertical box slider in
        the plugin is a normalised amount.
    */
    explicit BoxSliderVerticalComponent(ConfigKeys::BoxSliderVerticalType key);
    /**
        This widget's fixed size per axis, forwarded straight from its config.

        The config's two per-axis optionals are the single source of truth; there is deliberately
        no isResizable() field of its own for them to disagree with. LayoutParticipant derives
        isResizable() from these two, so nothing can answer it inconsistently.
    */
    [[nodiscard]] std::optional<int> getFixedWidth()  const override { return config.getFixedWidth();  }
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /**
        This slider's margin and padding keys, forwarded straight from its config.

        Same pure-forwarding shape as the fixed-size getters above. LayoutParticipant resolves them
        into the box model; this class only says which EdgeConfig entries to use.
    */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey()  const override { return config.getMarginKey();  }
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    void paint (juce::Graphics&) override;

private:
    const BoxSliderVerticalConfig& config;

    // Previous mouse position, so each drag event contributes only its own delta.
    juce::Point<float> lastDragPos;

    // The drag's accumulated position, 0..1, kept UNSNAPPED. Accumulating the snapped value
    // instead would stall a fine drag completely: every small delta would be rounded away before
    // it could add up to one step.
    double dragProportion = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BoxSliderVerticalComponent)
};
