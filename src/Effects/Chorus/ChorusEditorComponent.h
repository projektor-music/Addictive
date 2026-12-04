/*
  ==============================================================================

    ChorusEditorComponent.h
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectEditorLayout.h"

#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Chorus/ChorusVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <memory>
#include <vector>

//==============================================================================
/** The chorus's window: Mode and Voices menus, a 240 x 120 voice view, and the ten knobs in two rows. Message thread. */
class ChorusEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    ChorusEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~ChorusEditorComponent() override;

    void resized() override;

    /** The smallest size at which nothing overlaps; the window opens at it and every control grows from it. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:

    /** The menus show what the patch holds. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> modeMenu, voicesMenu;
    std::unique_ptr<ChorusVisualizerComponent> voiceView;
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;

    // After the cells, so it is destroyed first: it holds them by pointer.
    std::unique_ptr<EffectEditorLayout> layout;
};
