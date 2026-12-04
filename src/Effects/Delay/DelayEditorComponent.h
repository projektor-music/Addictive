/*
  ==============================================================================

    DelayEditorComponent.h
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectEditorLayout.h"

#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Delay/DelayVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <memory>
#include <vector>

//==============================================================================
/** The delay's window: Mode and Time Mode menus, a 320 x 100 timeline, and the fourteen knobs in two rows of seven. Message thread. */
class DelayEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    DelayEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~DelayEditorComponent() override;

    void resized() override;

    /** The smallest size at which nothing overlaps; the window opens at it and every control grows from it. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:

    /** The menus show what the patch holds. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> modeMenu, timeModeMenu;
    std::unique_ptr<DelayVisualizerComponent> timeline;
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;

    // After the cells, so it is destroyed first: it holds them by pointer.
    std::unique_ptr<EffectEditorLayout> layout;
};
