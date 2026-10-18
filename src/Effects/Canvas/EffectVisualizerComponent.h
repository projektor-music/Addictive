/*
  ==============================================================================

    EffectVisualizerComponent.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectFaceConfig.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    An effect face's parameter-driven picture: a standard frame with each type's own drawing inside it.

    Repaints at 15 Hz from the watcher's tick, since parameters have no version counter. Message thread.
*/
class EffectVisualizerComponent : public BaseComponent
{
public:
    /** Registers the 15 Hz repaint; `context` must outlive it. */
    EffectVisualizerComponent(const EffectFaceConfig& config, int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~EffectVisualizerComponent() override;

    /** Background, one-pixel grid border, then paintVisualization(). */
    void paint(juce::Graphics& g) final;

protected:
    /** Draws the type's own picture into `area`, already inset by one pixel. */
    virtual void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) = 0;

    /** Table parameter `index`'s unmodulated plain value. */
    [[nodiscard]] float baseValue(int index) const;

    /** The trace colour. */
    [[nodiscard]] juce::Colour traceColour() const;

    /** The grid and border colour. */
    [[nodiscard]] juce::Colour gridColour() const;

    /** The text colour. */
    [[nodiscard]] juce::Colour textColour() const;

    /** The reverb tail's colour, a darker grey than the text. */
    [[nodiscard]] juce::Colour tailColour() const;

    const EffectFaceConfig& config;
    const int slot;
    EffectUiContext& context;
};

//==============================================================================
/** The picture a type shows until it has its own: its name, centred and dim. */
class PlaceholderVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

protected:
    /** The type's name, centred in `area`. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};
