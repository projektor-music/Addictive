/*
  ==============================================================================

    CompressorGraphComponent.h
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectVisualizerComponent.h"
#include "Effects/Compressor/CompressorCurve.h"

//==============================================================================
/**
    The compressor's transfer curve, input -60..0 dB against output -60..0 dB, for the current mode with both segments.

    Editable when `editable`: four handles -- threshold (on the curve at x = T), ratio (on the downward segment at x = 0,
    vertical drag), upward threshold (at x = Tu) and upward ratio (at x = -60, vertical drag) -- which are also its
    navigation sub-items. Message thread.
*/
class CompressorGraphComponent final : public EffectVisualizerComponent
{
public:
    /** Builds the graph for `slot`; `context` must outlive it, and only an `editable` graph takes the mouse and the keyboard. */
    CompressorGraphComponent(const EffectFaceConfig& config, int slot, EffectUiContext& context, bool editable);

    /** Grabs the handle under the pointer, opening its parameter's host gesture. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Moves the grabbed handle's parameter. */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Closes the drag's host gesture. */
    void mouseUp(const juce::MouseEvent& e) override;

    /** The four handles when editable, none otherwise. */
    [[nodiscard]] int getNavigationSubItemCount() const override { return editable ? 4 : 0; }

    /** Handle `index`'s grab square, in this component's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getNavigationSubItemBounds(int index) const override;

    /** 0.5 dB for a threshold or 0.1 for a ratio per step, a quarter of that when `fine`; false when nothing moved. */
    bool adjustNavigationSubItem(int index, int dx, int dy, bool fine) override;

protected:
    /** The unity diagonal in the grid colour, the curve in the trace colour, then the handles when editable. */
    void paintVisualization(juce::Graphics& g, juce::Rectangle<float> area) override;

private:
    /** The four editable handles, in sub-item order after None. */
    enum class Handle { None, Threshold, Ratio, UpThreshold, UpRatio };

    /** Table rows, in fx-3's frozen order. */
    enum Parameter { ThresholdRow = 0, RatioRow = 1, UpThresholdRow = 2, UpRatioRow = 3, KneeRow = 6 };

    /** The handle within 8 px of `point`, or None. */
    [[nodiscard]] Handle handleAt(juce::Point<float> point) const;

    /** Sets table row `index` in plain units, wrapped in its own host gesture unless a drag already holds one. */
    void setParameter(int index, float plainValue);

    /** The curve's settings from the base values and the mode. */
    [[nodiscard]] CompressorCurve::Settings currentSettings() const;

    /** Where the curve is drawn: the bounds inside the one-pixel border. */
    [[nodiscard]] juce::Rectangle<float> plotArea() const;

    /** `handle`'s centre in local coordinates. */
    [[nodiscard]] juce::Point<float> handleCentre(Handle handle) const;

    /** The table row `handle` edits. */
    [[nodiscard]] static int rowOf(Handle handle) noexcept;

    const bool editable;
    Handle dragged = Handle::None;
};
