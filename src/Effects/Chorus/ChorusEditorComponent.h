/*
  ==============================================================================

    ChorusEditorComponent.h
    Created: 17 Oct 2026 3:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Chorus/ChorusVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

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

    /** Five cells wide; the menu row, the view and two knob rows tall, with 8 px padding. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int cellWidth = 72, cellHeight = 64, menuRowHeight = 24, viewWidth = 240, viewHeight = 120, padding = 8,
                         labelHeight = 14, columns = 5;

    /** The menus show what the patch holds. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuDropdownComponent> modeMenu, voicesMenu;
    std::unique_ptr<ChorusVisualizerComponent> voiceView;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
};
