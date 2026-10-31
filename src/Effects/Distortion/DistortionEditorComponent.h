/*
  ==============================================================================

    DistortionEditorComponent.h
    Created: 17 Oct 2026 1:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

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

    /** Six cells wide; the menu row, the curve and two knob rows tall, with 8 px padding. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int cellWidth = 72, cellHeight = EffectKnobCellComponent::cellHeight, menuRowHeight = 24, curveWidth = 240,
                         curveHeight = 160, padding = 8, firstRowCount = 5, columns = 6, dcToggleWidth = 72, filterToggleWidth = 72;

    /** The menu and the three filter toggles show what the patch holds. */
    void refreshMenuFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> modeMenu;
    std::unique_ptr<ButtonTextComponent> dcFilterToggle, preFilterToggle, postFilterToggle;
    std::unique_ptr<DistortionVisualizerComponent> curve;
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;
};
