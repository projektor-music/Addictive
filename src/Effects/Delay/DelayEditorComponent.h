/*
  ==============================================================================

    DelayEditorComponent.h
    Created: 17 Oct 2026 5:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Delay/DelayVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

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

    /** Seven cells wide; the menu row, the timeline and two knob rows tall, with 8 px padding. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int cellWidth = 72, cellHeight = 64, menuRowHeight = 24, timelineWidth = 320, timelineHeight = 100, padding = 8,
                         labelHeight = 14, columns = 7;

    /** The menus show what the patch holds. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuDropdownComponent> modeMenu, timeModeMenu;
    std::unique_ptr<DelayVisualizerComponent> timeline;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
};
