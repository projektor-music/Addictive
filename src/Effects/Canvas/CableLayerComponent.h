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
/** Paints every cable, the cable being dragged, the marquee and the toast, in the canvas's screen space. Never takes the mouse. */
class CableLayerComponent final : public juce::Component
{
public:
    /** Reads `canvas` and `patch` on every paint; both must outlive it. */
    CableLayerComponent(const EffectsCanvasConfig& config, const EffectsCanvasComponent& canvas, const EffectsPatch& patch);

    void paint(juce::Graphics& g) override;

    /** The rubber-band cable while dragging or arming one, from `from` to `to` in screen space; nullopt when not; `dashed` for an armed keyboard cable. */
    void setPendingCable(std::optional<std::pair<juce::Point<float>, juce::Point<float>>> pending, bool dashed = false);

private:
    /** A horizontal-tangent Bezier: control points at +/- max(40 px, |dx| / 2) along x. */
    [[nodiscard]] static juce::Path cablePath(juce::Point<float> from, juce::Point<float> to);

    /** Whether cable `index` is muted, or silenced by a solo on a cable sharing one of its nodes. */
    [[nodiscard]] bool isSilenced(int index) const;

    const EffectsCanvasConfig& config;
    const EffectsCanvasComponent& canvas;
    const EffectsPatch& patch;
    std::optional<std::pair<juce::Point<float>, juce::Point<float>>> pendingCable;
    bool pendingDashed = false;
};
