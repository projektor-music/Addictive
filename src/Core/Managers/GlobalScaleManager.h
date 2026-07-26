/*
  ==============================================================================

    GlobalScaleManager.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    The one plugin-wide downscale step that every fixed-axis component renders at.

    There is deliberately a single value and a single application point (settled 2026-07-12).
    A uniform AffineTransform::scale() cascades to a component's children for free, so if
    more than one level of the tree computed and applied its own step, the factors would
    multiply -- one editor-wide number makes that impossible by construction.

    Range: the step is one of the rungs of Constants::componentScaleSteps and is never above
    1.0. This mechanism only ever shrinks; a user-facing zoom above 1.0 would need its own
    separate set of values applied on top, not an extension of this ladder.

    Call order -- this is the class's main hazard, and nothing enforces it. Every consumer
    reads getScale() during its own layout pass, so updateFromEditorSize() has to run in
    AddictiveAudioProcessorEditor::resized() before the cascade of child resized() calls that
    follows it. A read that happens first sees the previous size's step for that frame.

    Ownership: singleton held in a function-local static, so the reference getInstance()
    returns outlives every caller.

    Not synchronized: updateFromEditorSize() writes the value with no lock while every
    consumer reads it, which is safe only because both live on the message thread's resize
    path.
*/
class GlobalScaleManager
{
public:
    static GlobalScaleManager& getInstance();

    GlobalScaleManager(const GlobalScaleManager&) = delete;
    GlobalScaleManager& operator=(const GlobalScaleManager&) = delete;

    /**
        Recomputes the step from the editor's current size and stores it.

        Both arguments are in editor pixels, and both matter: the binding ratio is the
        smaller of editorWidth/Constants::width and editorHeight/Constants::height, so an
        editor that is wide and short scales by its height. That ratio is snapped *down* to a
        rung of the ladder, never rounded. It is also never taken below the ladder's floor:
        a ratio smaller than every rung yields the floor rung itself.

        Recomputed from scratch on every call, with no hysteresis, so calling it repeatedly
        with the same size is free of side effects.
    */
    void updateFromEditorSize(int editorWidth, int editorHeight);

    /** The current step. 1.0 until the first updateFromEditorSize() call. */
    [[nodiscard]] float getScale() const;

private:
    GlobalScaleManager() = default;

    float scale = 1.0f;
};
