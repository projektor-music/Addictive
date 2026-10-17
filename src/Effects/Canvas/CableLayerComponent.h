/*
  ==============================================================================

    CableLayerComponent.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectsCanvasConfig.h"
#include "Effects/Patch/EffectsPatch.h"

#include <optional>
#include <utility>

class EffectsCanvasComponent;

//==============================================================================
/** Paints every cable, the cable being dragged, every node, the marquee and the toast, in the canvas's screen space. Never takes the mouse. */
class CableLayerComponent final : public juce::Component
{
public:
    /** Reads `canvas` and `patch` on every paint; both must outlive it. */
    CableLayerComponent(const EffectsCanvasConfig& config, const EffectsCanvasComponent& canvas, const EffectsPatch& patch);

    void paint(juce::Graphics& g) override;

    /** The rubber-band cable while dragging or arming one, from `from` to `to` in screen space; nullopt when not; `dashed` for an armed keyboard cable. */
    void setPendingCable(std::optional<std::pair<juce::Point<float>, juce::Point<float>>> pending, bool dashed = false);

    /** The cable whose drawn path passes nearest `screenPoint`, within cableHitTolerance px; nullopt when none does. */
    [[nodiscard]] std::optional<int> cableAt(juce::Point<float> screenPoint) const;

    /** Draws cable `index` in the delete-highlight colour, or none for nullopt; repaints only on a change. */
    void setDeleteHighlight(std::optional<int> index);

private:
    static constexpr float cableHitTolerance = 6.0f;

    /** Cable `index`'s two node centres in screen space, or nullopt when either face is missing. */
    [[nodiscard]] std::optional<std::pair<juce::Point<float>, juce::Point<float>>> cableEnds(int index) const;

    /** A horizontal-tangent Bezier: control points at +/- max(40 px, |dx| / 2) along x. */
    [[nodiscard]] static juce::Path cablePath(juce::Point<float> from, juce::Point<float> to);

    /** Every occupied face's nodes, then the keyboard's armed and highlighted rings, over the cables. */
    void paintNodes(juce::Graphics& g) const;

    /** Whether cable `index` is muted, or silenced by a solo on a cable sharing one of its nodes. */
    [[nodiscard]] bool isSilenced(int index) const;

    const EffectsCanvasConfig& config;
    const EffectsCanvasComponent& canvas;
    const EffectsPatch& patch;
    std::optional<std::pair<juce::Point<float>, juce::Point<float>>> pendingCable;
    bool pendingDashed = false;
    std::optional<int> deleteHighlight;
};
