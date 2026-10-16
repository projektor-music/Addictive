/*
  ==============================================================================

    EffectsCanvasComponent.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/CableLayerComponent.h"
#include "Effects/Canvas/EffectFaceComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Canvas/EffectsCanvasConfig.h"
#include "Effects/Canvas/NodePopupComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include <map>
#include <memory>
#include <optional>
#include <set>

//==============================================================================
/**
    The Effects tab's free-routing canvas: every occupied slot's face, the cables between them, pan, zoom and selection.

    Canvas units are face pixels at 100 %; screen = (canvas - pan) * zoom + the component's centre.
    Message thread. Every face is rebuilt from the patch whenever fx_occupied changes.
*/
class EffectsCanvasComponent final : public BaseComponent, private juce::Timer
{
public:
    /** Builds a face for every occupied slot; `context` must outlive it. */
    EffectsCanvasComponent(ConfigKeys::EffectsCanvasType key, EffectUiContext& context);

    /** Unregisters every watch and closes every window this canvas opened. */
    ~EffectsCanvasComponent() override;

    /** Background only; cables are the cable layer's. */
    void paint(juce::Graphics& g) override;

    /** Re-applies every face transform. */
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;

    /** Delete or Backspace removes the selection. */
    bool keyPressed(const juce::KeyPress& key) override;

    /** `canvasPoint` in this component's coordinates. */
    [[nodiscard]] juce::Point<float> canvasToScreen(juce::Point<float> canvasPoint) const;

    /** `screenPoint`, in this component's coordinates, in canvas units. */
    [[nodiscard]] juce::Point<float> screenToCanvas(juce::Point<float> screenPoint) const;

    /** Zooms and pans so every face fits with fitMargin around it, never above 100 %. */
    void zoomToFit();

    /** Returns to 100 % about the current centre. */
    void resetZoom();

    /** Opens `slot`'s pop-out window, or focuses it if open. */
    void openWindow(int slot);

    [[nodiscard]] const std::set<int>& getSelection() const noexcept { return selection; }

    /** Selects exactly `slots`. */
    void setSelection(std::set<int> slots);

    /** The face showing `slot`, or nullptr. */
    [[nodiscard]] EffectFaceComponent* faceFor(int slot) const;

    [[nodiscard]] float getZoom() const noexcept { return zoom; }

    /** The marquee being dragged, in screen space; empty when none. */
    [[nodiscard]] juce::Rectangle<float> getMarquee() const noexcept { return marquee; }

    [[nodiscard]] const juce::String& getToastText() const noexcept { return toastText; }
    [[nodiscard]] juce::Point<float> getToastPoint() const noexcept { return toastPoint; }

    /** The toast's opacity, fading linearly over its last 500 ms; 0 when none shows. */
    [[nodiscard]] float getToastAlpha() const noexcept;

private:
    enum class Drag { None, Pan, Marquee, MoveSelection, Cable };

    /** Node-popup hover delay, popup closing, and toast fade. */
    void timerCallback() override;

    /** Watcher callback on fx_occupied: one face per occupied slot. */
    void syncFacesWithPatch();

    /** Places every face after a pan, zoom, move or resize. */
    void applyTransforms();

    /** The right-click menu of every type that can still be added, adding at `screenPoint`. */
    void showAddMenu(juce::Point<float> screenPoint);

    /** Shows `text` beside `screenPoint` for toastMs, fading out. */
    void showToast(const juce::String& text, juce::Point<float> screenPoint);

    /** Opens `node`'s popup beside it, replacing any open one. */
    void openNodePopup(EffectsPatch::NodeRef node, bool isOutput);

    /** Closes the node popup, if open. */
    void closeNodePopup();

    /** patch.setView(pan, zoom). */
    void writeView();

    /** Reads pan and zoom from the patch. */
    void readView();

    /** A face's header press, drag and release, routed here by the face. */
    void headerMouseDown(int slot, const juce::MouseEvent& e);

    /** Moves the selection by the drag's delta in canvas units. */
    void headerMouseDrag(const juce::MouseEvent& e);

    /** Ends a selection move. */
    void headerMouseUp(const juce::MouseEvent& e);

    /** The face and node under `screenPoint`, if any. */
    [[nodiscard]] std::optional<EffectFaceComponent::NodeHit> nodeAtScreen(juce::Point<float> screenPoint) const;

    /** `hit`'s centre in screen space. */
    [[nodiscard]] juce::Point<float> nodeCentreOnScreen(const EffectFaceComponent::NodeHit& hit) const;

    /** Whether the pointer is over `hit`'s node or the open popup. */
    [[nodiscard]] bool pointerKeepsPopup(juce::Point<float> screenPoint) const;

    const EffectsCanvasConfig& config;
    const EffectFaceConfig& faceConfig;
    EffectUiContext& context;
    /** Behind every face. */
    std::unique_ptr<CableLayerComponent> cableLayer;
    std::map<int, std::unique_ptr<EffectFaceComponent>> faces;
    std::map<int, FloatingLayerComponent::WindowId> windows;
    /** Top-right corner, "Fit" and "100%". */
    std::unique_ptr<ButtonTextComponent> fitButton, resetButton;
    std::unique_ptr<NodePopupComponent> nodePopup;
    std::unique_ptr<MenuListComponent> addMenu;
    std::set<int> selection;
    juce::Point<float> pan;
    float zoom = 1.0f;
    Drag drag = Drag::None;
    bool dragMoved = false;
    juce::Point<float> dragStart, lastDragPoint;
    std::optional<EffectFaceComponent::NodeHit> cableFrom;
    /** Screen space, while dragging one. */
    juce::Rectangle<float> marquee;
    juce::String toastText;
    juce::Point<float> toastPoint;
    int toastRemainingMs = 0;
    std::optional<EffectFaceComponent::NodeHit> hoveredNode;
    int hoverElapsedMs = 0;
};
