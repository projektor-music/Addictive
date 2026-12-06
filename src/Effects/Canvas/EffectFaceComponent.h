/*
  ==============================================================================

    EffectFaceComponent.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectFaceConfig.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Canvas/EffectVisualizerComponent.h"
#include "Effects/Patch/EffectsPatch.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/CopyPasteMenu.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

#include <functional>
#include <memory>
#include <optional>
#include <vector>

class EffectsCanvasComponent;

//==============================================================================
/**
    One effect instance on the canvas: header, Visualizer, face knobs, and the geometry of the nodes beside its edges.

    Laid out once at getFaceSize(); the canvas scales and places it with a transform.
    The header's close removes the effect rather than closing the panel, as the insert slot's does.
*/
class EffectFaceComponent final : public PanelComponent
{
public:
    /** Builds `slot`'s face from `config`; `config`, `context` and `canvas` must outlive it, and `canvas` may be null. */
    EffectFaceComponent(const EffectFaceConfig& config, int slot, EffectUiContext& context, EffectsCanvasComponent* canvas);

    /** Unregisters every watch. */
    ~EffectFaceComponent() override;

    void resized() override;

    /** The selection outline when selected; the cable layer paints the nodes, which sit outside the face. */
    void paintOverChildren(juce::Graphics& g) override;

    /** Routes header presses and drags to the canvas, and a Visualizer double-click to the window. */
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    /** Forwards every key to the canvas's keyboard controller first. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** Reveals the face when the keyboard brought focus here, and tells the canvas. */
    void focusGained(FocusChangeType cause) override;

    [[nodiscard]] int getSlot() const noexcept { return slot; }

    /** This face's size at 100 % zoom: the config's face size, or the header's title block for Audio In and Audio Out. */
    [[nodiscard]] juce::Point<int> getFaceSize() const;

    /** A node's centre in face-local coordinates, outside the face's edges, `nodeGap` clear of them: inputs left, outputs right, an endpoint's at its vertical centre and every other face's evenly spaced over the body. */
    [[nodiscard]] juce::Point<float> getNodeCentre(bool isOutput, int node) const;

    /** One node and its side. */
    struct NodeHit
    {
        EffectsPatch::NodeRef node;
        bool isOutput = false;
    };

    /** The node under `localPoint` within nodeRadius + 3 px, if any. */
    [[nodiscard]] std::optional<NodeHit> nodeAt(juce::Point<float> localPoint) const;

    /** Shows or hides the selection outline. */
    void setSelected(bool shouldBeSelected);

    [[nodiscard]] bool isSelected() const noexcept { return selected; }

    /** Header pressed, dragged and released: the canvas moves the selection. */
    std::function<void(const juce::MouseEvent&)> onHeaderMouseDown, onHeaderMouseDrag, onHeaderMouseUp;

    /** Remove pressed. */
    std::function<void()> onRemoveRequested;

    /** Pop-out pressed, or the Visualizer double-clicked. */
    std::function<void()> onOpenWindowRequested;

private:
    /** Title, bypass toggle, node connection colours. */
    void refreshFromState();

    /** Whether this slot is Audio In or Audio Out, which have no controls. */
    [[nodiscard]] bool isEndpoint() const noexcept;

    /** Whether `e` began on the header strip itself rather than on one of its buttons. */
    [[nodiscard]] bool isHeaderEvent(const juce::MouseEvent& e) const;

    /** The header's close button, found by its anchor; null when the header has none. */
    [[nodiscard]] juce::Component* findHeaderCloseButton() const;

    const EffectFaceConfig& config;
    const int slot;
    EffectUiContext& context;

    // The header's right-click menu: copies this effect's settings onto another effect of its type.
    CopyPasteMenu copyPasteMenu;

    /** Draws for the face menu's randomization; seeded from the clock. */
    juce::Random random;

    /** Fills copyPasteMenu's three actions for this effect's slot and type. */
    void wireCopyPaste();
    EffectsCanvasComponent* canvas;
    bool selected = false;
    /** Null for Audio In / Audio Out. */
    std::unique_ptr<ButtonTextComponent> bypassToggle;
    /** Null for Audio In / Audio Out. */
    std::unique_ptr<EffectVisualizerComponent> visualizer;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> knobLabels;
};
