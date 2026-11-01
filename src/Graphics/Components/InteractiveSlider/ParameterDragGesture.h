/*
  ==============================================================================

    ParameterDragGesture.h
    Created: 1 Nov 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <optional>

#include "Core/Parameters/EditableParameter.h"

//==============================================================================
/**
    The value gestures a knob and a fader share: a vertical drag, a reset and a key step.

    Threading: message thread only.

    Ownership & lifetime: `parameter` is held by reference and must outlive this.
*/
class ParameterDragGesture
{
public:
    /** `parameter` must outlive this. */
    explicit ParameterDragGesture(EditableParameter& parameter);

    /**
        Applies a vertical drag in normalised space, clamped to 0..1.

        The first call opens the host gesture and unbinds the mouse, so a click that never moves opens neither.
        Displacement is measured from the mouse-down point, so returning the pointer returns the value.

        @param e                  The drag event; Ctrl on it, or held live, slows the drag.
        @param pixelsForFullRange Pixels of drag for the whole range.
    */
    void drag(const juce::MouseEvent& e, int pixelsForFullRange);

    /** Closes the gesture a drag opened and re-binds the mouse; does nothing after a plain click. */
    void release();

    /** Writes the parameter's default as one complete host gesture. */
    void resetToDefault();

    /**
        Moves the value `steps` key presses, each as far as two drag pixels would or one whole interval.

        @param steps              Presses, signed.
        @param fine               Whether the fine step applies.
        @param pixelsForFullRange Pixels of drag for the whole range.
        @returns whether the value moved.
    */
    bool step(int steps, bool fine, int pixelsForFullRange);

private:
    EditableParameter& parameter;

    // The normalised value when the current drag began; only meaningful while `dragging`.
    float dragStartValue = 0.0f;

    bool dragging = false;

    // The input source driving the current drag, kept so the mouse can be re-bound when it ends.
    std::optional<juce::MouseInputSource> dragSource;
};
