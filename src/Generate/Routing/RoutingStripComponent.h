/*
  ==============================================================================

    RoutingStripComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <optional>
#include <utility>

#include "Core/Parameters/DomainStateWatcher.h"
#include "Generate/Routing/GeneratorCables.h"
#include "Generate/Routing/RoutingStripConfig.h"
#include "Graphics/Components/BaseComponent.h"

//==============================================================================
/**
    The slots M1 to M8 and every cable, in the fixed area right of the scrolling generators.

    Cables are clipped to this component and the bridge; a cable from a scrolled-off generator runs out of the top or bottom edge.
    Message thread.
*/
class RoutingStripComponent final : public BaseComponent
{
public:
    /** Every reference must outlive this. */
    RoutingStripComponent(ConfigKeys::RoutingStripType key, GeneratorCables& cables, DomainStateWatcher& watcher);

    /** Removes the cable watch. */
    ~RoutingStripComponent() override;

    /** Asks for `generator`'s output node in this component's space; nullopt when not held. */
    std::function<std::optional<juce::Point<float>>(int generator)> nodePosition;

    /** Called with a clicked slot. */
    std::function<void(int slot)> onSlotClicked;

    /** Called with a wheel gesture over the strip, which belongs to the generators it sits beside. */
    std::function<void(const juce::MouseEvent&, const juce::MouseWheelDetails&)> onWheel;

    /** Redraws after a scroll, a size or a roster change. */
    void refreshCables();

    /** Starts choosing a slot for `generator` from the keyboard. */
    void armFromKeyboard(int generator);

    /** The cable under the point, as (generator, slot). */
    [[nodiscard]] std::optional<std::pair<int, int>> cableAt(juce::Point<float> point) const;

    /** Which slot a drag ends on, when the point is on one. */
    [[nodiscard]] std::optional<int> slotAt(juce::Point<float> point) const;

    /** Slot `slot`'s box, for the rule a test or a neighbour needs. */
    [[nodiscard]] juce::Rectangle<int> slotBounds(int slot) const;

    /** True on a node, a slot or a cable, so a click anywhere else reaches the generator beneath. */
    bool hitTest(int x, int y) override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseExit(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /** Follows Alt, which marks the cable under the mouse for deleting. */
    void modifierKeysChanged(const juce::ModifierKeys& modifiers) override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    /** The cable being drawn or moved. */
    struct PendingCable
    {
        int generator = 0;

        // The slot a moved cable left, or -1 for a new cable.
        int fromSlot = -1;

        juce::Point<float> point;
    };

    /** The generator whose output node is under `point`. */
    [[nodiscard]] std::optional<int> nodeAt(juce::Point<float> point) const;

    /** Where `generator`'s cable lands on `slot`: its own dot, centred with the slot's others. */
    [[nodiscard]] juce::Point<float> dotCentre(int slot, int generator) const;

    /** The cable a click on a dot picks up, as (generator, slot). */
    [[nodiscard]] std::optional<std::pair<int, int>> dotAt(juce::Point<float> point) const;

    /** Marks the cable Alt-clicking would delete, or none. */
    void updateDeleteHighlight(juce::Point<float> point, bool altDown);

    const RoutingStripConfig& config;
    GeneratorCables& cables;
    DomainStateWatcher& watcher;

    std::optional<PendingCable> pending;
    std::optional<std::pair<int, int>> deleteHighlight;
    int pressedSlot = -1;

    // The generator the keyboard is routing, or -1, and the slot it is on.
    int armedGenerator = -1;
    int focusedSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RoutingStripComponent)
};
