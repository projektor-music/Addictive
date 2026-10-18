/*
  ==============================================================================

    FilterEditorComponent.h
    Created: 17 Oct 2026 4:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Filter/FilterVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <memory>
#include <vector>

//==============================================================================
/** The Filter's window: Type and Slope menus, a 320 x 140 response view, and all eight knobs in one row. */
class FilterEditorComponent final : public BaseComponent
{
public:
    /** Builds the window for `slot`; `context` must outlive it. */
    FilterEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~FilterEditorComponent() override;

    void resized() override;

    /** 8 x 72 wide, 24 + 140 + 64 tall, 8 px padding. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int cellWidth = 72, cellHeight = 64, menuRowHeight = 24, responseHeight = 140, padding = 8, labelHeight = 14;

    /** The menus show what the patch holds, the slope menu listing only what the type offers. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuStepperComponent> typeMenu, slopeMenu;
    std::unique_ptr<FilterVisualizerComponent> response;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
};
