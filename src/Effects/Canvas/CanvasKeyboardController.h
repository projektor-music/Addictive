/*
  ==============================================================================

    CanvasKeyboardController.h
    Created: 17 Oct 2026 3:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectFaceComponent.h"
#include "Effects/Patch/EffectsPatch.h"

#include <functional>
#include <optional>
#include <vector>

class EffectsCanvasComponent;

//==============================================================================
/**
    The canvas's keyboard modes: effect select (the navigation grammar), node select, and an armed cable.

    Faces forward every key here first; a key it returns false for goes on to the navigation controller. Message thread.
*/
class CanvasKeyboardController
{
public:
    /** Both references must outlive it. */
    CanvasKeyboardController(EffectsCanvasComponent& canvas, EffectsPatch& patch);

    /** Which keyboard mode the canvas is in. */
    enum class State
    {
        EffectSelect,     // arrows move between faces; nothing armed
        NodeSelect,       // arrows cycle the focused face's nodes
        Armed,            // a source output is armed; arrows move between faces
        TargetNodeSelect  // choosing among the target's valid inputs
    };

    /** Handles `key` with `focusedSlot`'s face focused, or -1 for the empty canvas; true when consumed. */
    bool keyPressed(const juce::KeyPress& key, int focusedSlot);

    /** Leaves any mode for EffectSelect and drops an armed source. */
    void cancel();

    [[nodiscard]] State getState() const noexcept { return state; }

    /** The node node select currently highlights, on the face that holds it. */
    [[nodiscard]] std::optional<EffectFaceComponent::NodeHit> getHighlightedNode() const noexcept { return highlighted; }

    /** The armed cable's source output, while Armed or TargetNodeSelect. */
    [[nodiscard]] std::optional<EffectsPatch::NodeRef> getArmedSource() const noexcept { return armedSource; }

    /** Called after every state or highlight change, so the canvas repaints and the faces redraw their nodes. */
    std::function<void()> onChanged;

private:
    /** Every node of `slot` in cycle order: inputs top to bottom, then outputs. */
    [[nodiscard]] std::vector<EffectFaceComponent::NodeHit> nodesOf(int slot) const;

    /** `slot`'s inputs the armed source could connect to. */
    [[nodiscard]] std::vector<EffectFaceComponent::NodeHit> validInputsOf(int slot) const;

    /** Connects the armed source to `input`, toasts any refusal, and returns to EffectSelect. */
    void attach(EffectsPatch::NodeRef input);

    /** Moves to `newState` and reports the change. */
    void setState(State newState);

    /** Steps the cycle by `step`, wrapping, and highlights the node it lands on. */
    void stepCycle(int step);

    /** Ctrl+L or Enter while armed, on `focusedSlot`'s face. */
    void chooseTarget(int focusedSlot);

    /** Delete in effect select: the selection if it holds `focusedSlot`, else that face alone. */
    void removeFocused(int focusedSlot);

    EffectsCanvasComponent& canvas;
    EffectsPatch& patch;
    State state = State::EffectSelect;
    std::optional<EffectFaceComponent::NodeHit> highlighted;
    std::optional<EffectsPatch::NodeRef> armedSource;
    /** The nodes Up and Down step through. */
    std::vector<EffectFaceComponent::NodeHit> cycle;
    int cycleIndex = 0;
};
