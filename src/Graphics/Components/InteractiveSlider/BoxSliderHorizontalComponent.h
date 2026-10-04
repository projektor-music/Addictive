/*
  ==============================================================================

    BoxSliderHorizontalComponent.h
    Created: 28 Jun 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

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

    /** Moves the value one key step, as far as two drag pixels would or one whole interval, through onDragStart and onDragEnd. */
    bool adjust(int dx, int dy, bool fine) override;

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
