/*
  ==============================================================================

    ReverbEditorComponent.h
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectEditorLayout.h"

#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Reverb/ReverbVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <array>
#include <memory>
#include <vector>

//==============================================================================
/** The reverb's window: Mode and Tonality menus, a 320 x 110 view, then Global, Early, Late and Ducking sections of knobs, each titled. Message thread. */
class ReverbEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    ReverbEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~ReverbEditorComponent() override;

    void resized() override;

    /** The smallest size at which nothing overlaps; the window opens at it and every control grows from it. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int shimmerRow = 19;

    /** Re-lists the tonalities for the current mode and shows Shimmer Amount only in Shimmer. */
    void refreshFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> modeMenu, tonalityMenu;
    std::unique_ptr<ReverbVisualizerComponent> view;
    /** In table order, null where a parameter did not resolve. */
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;

    // After the cells, so it is destroyed first: it holds them by pointer.
    std::unique_ptr<EffectEditorLayout> layout;
    /** The mode the tonality menu was last listed for, so a tonality change alone does not re-list it. */
    int listedMode = -1;
};
