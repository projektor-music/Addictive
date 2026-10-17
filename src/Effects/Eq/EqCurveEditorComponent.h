/*
  ==============================================================================

    EqCurveEditorComponent.h
    Created: 17 Oct 2026 9:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectFaceConfig.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"

#include <memory>

//==============================================================================
/**
    The EQ window's curve: drag a dot for frequency and gain, wheel over it for Q, double-click empty space to
    enable the disabled band whose default frequency is nearest, right-click a dot for its type, slope, placement or Disable.

    Its enabled bands are navigation sub-items that arrows move in frequency (x) and gain (y) while adjusting.
    Repaints at 15 Hz from the watcher's tick. Message thread.
*/
class EqCurveEditorComponent final : public BaseComponent
{
public:
    /** Builds the curve for `slot`; `context` must outlive it. */
    EqCurveEditorComponent(const EffectFaceConfig& config, int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~EqCurveEditorComponent() override;

    /** The face's background and border, then EqVisualizerComponent::paintCurve() with the last touched band highlighted. */
    void paint(juce::Graphics& g) override;

    /** Grabs a dot, or opens its menu on a right-click. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Moves the grabbed dot's frequency and, for a type with a gain, its gain. */
    void mouseDrag(const juce::MouseEvent& e) override;

    /** Ends the drag's host gestures. */
    void mouseUp(const juce::MouseEvent& e) override;

    /** Enables the disabled band whose default frequency is nearest the click, when no dot is under it. */
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    /** Changes the Q of the dot under the pointer; elsewhere passes the wheel on. */
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /** One sub-item per enabled band, in band order. */
    [[nodiscard]] int getNavigationSubItemCount() const override;

    /** Sub-item `index`'s dot, in this component's coordinates. */
    [[nodiscard]] juce::Rectangle<int> getNavigationSubItemBounds(int index) const override;

    /** 1/24 octave and 0.5 dB per step, a quarter of that when `fine`; false when nothing moved. */
    bool adjustNavigationSubItem(int index, int dx, int dy, bool fine) override;

    /** The sub-item of the band the last press grabbed, or -1. */
    [[nodiscard]] int getLastInteractedSubItem() const override;

private:
    /** -1 when no enabled band's dot is within 8 px of `point`. */
    [[nodiscard]] int bandAt(juce::Point<float> point) const;

    /** The band behind sub-item `index`, or -1. */
    [[nodiscard]] int bandForSubItem(int index) const;

    /** Where the curve is drawn: the bounds inside the one-pixel border. */
    [[nodiscard]] juce::Rectangle<float> plotArea() const;

    /** `hz`'s x on the plot's log axis, clamped to 20 Hz .. 20 kHz. */
    [[nodiscard]] float xForHz(double hz) const;

    /** The frequency at `x`, clamped to the plot. */
    [[nodiscard]] double hzForX(float x) const;

    /** `db`'s y on the plot, clamped to +-24 dB. */
    [[nodiscard]] float yForDb(double db) const;

    /** The gain at `y`, clamped to +-24 dB. */
    [[nodiscard]] double dbForY(float y) const;

    /** Type, Slope (cut types only), Placement and Disable for `band`, at `where` in local coordinates. */
    void showBandMenu(int band, juce::Point<int> where);

    /** Sets a parameter in plain units, wrapped in its own host gesture unless a drag already holds one. */
    void setParameter(const juce::String& id, float plainValue);

    /** Band `band`'s base value of row `row` (0 frequency, 1 gain, 2 Q). */
    [[nodiscard]] float bandValue(int band, int row) const;

    /** Opens or closes the host gestures of the dragged band's frequency and gain. */
    void setDragGestures(bool begin);

    const EffectFaceConfig& config;
    const int slot;
    EffectUiContext& context;
    int draggedBand = -1;
    int lastBand = -1;
    std::unique_ptr<MenuListComponent> bandMenu;
};
