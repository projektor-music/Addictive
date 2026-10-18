/*
  ==============================================================================

    GenericEffectEditorComponent.h
    Created: 17 Oct 2026 2:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectKnobCellComponent.h"
#include "Effects/Canvas/EffectUiContext.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Units/MenuStepperComponent.h"

#include <memory>
#include <vector>

//==============================================================================
/**
    Every parameter of one effect as a knob grid, plus its mode and option menus: the window a type shows until it has its own.

    Knobs are six per row, each a 72 x 80 cell (knob, name, value); the menus sit in a 24 px row above them.
*/
class GenericEffectEditorComponent final : public BaseComponent
{
public:
    /** Builds every knob and menu for `slot`; `context` must outlive it. */
    GenericEffectEditorComponent(int slot, EffectUiContext& context);

    /** Unregisters every watch. */
    ~GenericEffectEditorComponent() override;

    void resized() override;

    /** The size that fits every knob: 6 x 72 wide, 24 + rows x 80 tall, plus 8 px padding each side. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int columns = 6, cellWidth = 72, cellHeight = EffectKnobCellComponent::cellHeight, menuRowHeight = 24, padding = 8;

    /** Watcher callback on fx_mode and fx_option: the menus show what the patch holds. */
    void refreshMenusFromState();

    /** Rebuilds the option menu's items for `mode`. */
    void setOptionItems(int mode);

    const int slot;
    EffectUiContext& context;
    EffectType type;
    /** Null where the type has none. */
    std::unique_ptr<MenuStepperComponent> modeMenu, optionMenu;
    std::vector<std::unique_ptr<EffectKnobCellComponent>> cells;
    int shownMode = -1;
};
