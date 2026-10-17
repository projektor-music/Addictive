/*
  ==============================================================================

    EqVisualizerComponent.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"
#include "Effects/Eq/EqBand.h"

//==============================================================================
/** The summed response of every enabled band, 20 Hz .. 20 kHz on a log axis and +-24 dB; display only. */
class EqVisualizerComponent final : public EffectVisualizerComponent
{
public:
    using EffectVisualizerComponent::EffectVisualizerComponent;

    static constexpr double minHz = 20.0, maxHz = 20000.0, rangeDb = 24.0;

    /** The curve drawn into `area`, plus a numbered dot per enabled band when `showDots`; shared with the curve editor so the two cannot disagree; `highlightedBand` -1 for none. */
    static void paintCurve(juce::Graphics& g, juce::Rectangle<float> area, int slot, EffectUiContext& context,
                           juce::Colour trace, juce::Colour grid, juce::Colour text, int highlightedBand, bool showDots);

    /** Band `band`'s base settings, its gain multiplied by Gain Scale as the processor does. */
    [[nodiscard]] static EqBand::Settings bandSettings(int slot, EffectUiContext& context, int band);

    /** Whether band `band` is enabled. */
    [[nodiscard]] static bool isBandEnabled(int slot, EffectUiContext& context, int band);

    /** Band `band`'s dot in `area`: its frequency across, its unscaled gain up, or 0 dB for a type without a gain. */
    [[nodiscard]] static juce::Point<float> dotCentre(juce::Rectangle<float> area, int slot, EffectUiContext& context, int band);

    /** Whether `type` has a gain, which the dot's height edits. */
    [[nodiscard]] static bool hasGain(EqBandType type) noexcept;

protected:
    /** paintCurve() with no highlighted band and no dots. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;
};
