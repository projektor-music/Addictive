/*
  ==============================================================================

    CompressorEditorComponent.h
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectEditorLayout.h"

#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Compressor/CompressorGraphComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <memory>
#include <vector>

//==============================================================================
/** The compressor's window: Mode and Detector menus, the editable graph (240 x 240), and the eleven knobs in a 4-column grid beside it. Message thread. */
class CompressorEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    CompressorEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~CompressorEditorComponent() override;

    void resized() override;

    /** The smallest size at which nothing overlaps; the window opens at it and every control grows from it. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:

    /** The menus show what the patch holds. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> modeMenu, detectorMenu;
    std::unique_ptr<CompressorGraphComponent> graph;
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;

    // After the cells, so it is destroyed first: it holds them by pointer.
    std::unique_ptr<EffectEditorLayout> layout;
};
