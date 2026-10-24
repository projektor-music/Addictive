/*
  ==============================================================================

    ManualModeOverlayComponent.h
    Created: 4 Oct 2026 11:02:55pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <vector>

//==============================================================================

class ManualModeController;

/**
    Covers the editor while manual mode is armed: outlines documented elements, and turns clicks into tooltips.

    Message thread only.
*/
class ManualModeOverlayComponent  : public juce::Component, private juce::Timer
{
public:
    /** `controller` and `editor` must outlive this. */
    ManualModeOverlayComponent(ManualModeController& controller, juce::Component& editor);

    /** Starts or stops the outline refresh timer at the config's overlayRefreshHz. */
    void setRefreshing(bool shouldRefresh);

    /** Recomputes every outline and repaints when any changed. */
    void refreshOutlines();

    /** False over chrome so its clicks pass through; true everywhere else, the tooltip included. */
    bool hitTest(int x, int y) override;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;

    /** A left press shows the entry for the component beneath it; a right press only closes the tooltip. */
    void mouseDown(const juce::MouseEvent& e) override;

    /** Hands the wheel to the component beneath, so scrolling and zooming views still work. */
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /**
        The deepest component under `point` (in `root`'s coordinates) that a click would reach,
        honouring each child's visibility and hitTest() -- which applies getInterceptsMouseClicks() as JUCE's
        own routing does -- and never `excluded`.
    */
    [[nodiscard]] static juce::Component* componentBeneath(juce::Component& root, juce::Point<int> point,
                                                           const juce::Component* excluded);

private:
    void timerCallback() override { refreshOutlines(); }

    /** One outline: the union of every visible component carrying `anchor` under one parent. */
    struct Outline
    {
        juce::String anchor;
        juce::Rectangle<int> area;
        /** Floating windows in front of this outline, in editor coordinates; painting excludes them. */
        std::vector<juce::Rectangle<int>> occluders;
        bool operator==(const Outline&) const = default;
    };

    /** The editor component beneath `position` in this overlay's coordinates, skipping the overlay itself. */
    [[nodiscard]] juce::Component* editorComponentAt(juce::Point<int> position) const;

    /** Repaints the outlines carrying `anchor`, grown by the hover stroke, and nothing else. */
    void repaintOutlinesFor(const juce::String& anchor);

    ManualModeController& controller;
    juce::Component& editor;
    std::vector<Outline> outlines;
    juce::String hoveredAnchor;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ManualModeOverlayComponent)
};
