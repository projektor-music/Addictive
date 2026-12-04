/*
  ==============================================================================

    DistortionEditorComponent.h
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectEditorLayout.h"

#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Distortion/DistortionVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <memory>
#include <vector>

//==============================================================================
/** The distortion's window: the mode menu (five family folders) with the DC Filter toggle at its right, a 240 x 160 curve with the Pre and Post Filter toggles at its top corners, and the eleven knobs in two rows (pre and drive, post and output). Message thread. */
class DistortionEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    DistortionEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~DistortionEditorComponent() override;

    void resized() override;

    /** The smallest size at which nothing overlaps; the window opens at it and every control grows from it. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int toggleWidth = 72;

    /** The menu and the three filter toggles show what the patch holds. */
    void refreshMenuFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> modeMenu;
    std::unique_ptr<ButtonTextComponent> dcFilterToggle, preFilterToggle, postFilterToggle;
    std::unique_ptr<DistortionVisualizerComponent> curve;
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;

    // After the cells, so it is destroyed first: it holds them by pointer.
    std::unique_ptr<EffectEditorLayout> layout;
};
