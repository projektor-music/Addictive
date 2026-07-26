/*
  ==============================================================================

    GlobalScaleManager.h

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/*
    Singleton owning the plugin-wide downscale step applied to every fixed-axis component,
    derived from how far the editor's *overall* current size has shrunk relative to its
    1300x700 reference (Constants::width/height), snapped down to a rung of the authored
    Constants::componentScaleSteps ladder (settled 2026-07-12).

    updateFromEditorSize() is called once per AddictiveAudioProcessorEditor::resized(), before
    any child layout happens -- every fixed component's own step computation
    (BaseComponent::effectiveScaleStep()) reads getScale() afterwards, so this must be current
    before the cascade of child resized() calls that follows.

    Distinct from BaseComponent::selectScaleStep() (a pure, local, allotted-space check): this
    is a single, editor-wide value, not per-component. The two combine via
    BaseComponent::effectiveScaleStep() -- whichever is smaller wins, since either constraint
    should be able to force a smaller rendering.
*/
class GlobalScaleManager
{
public:
    static GlobalScaleManager& getInstance();

    GlobalScaleManager(const GlobalScaleManager&) = delete;
    GlobalScaleManager& operator=(const GlobalScaleManager&) = delete;

    // Recomputes the current step from the editor's actual current size: the smaller of
    // editorWidth/Constants::width and editorHeight/Constants::height, snapped down to the
    // nearest rung in Constants::componentScaleSteps (or the ladder floor if even that doesn't
    // fit -- mirrors selectScaleStep()'s own "never below the floor" clamp).
    void updateFromEditorSize(int editorWidth, int editorHeight);

    [[nodiscard]] float getScale() const;

private:
    GlobalScaleManager() = default;

    float scale = 1.0f;
};
