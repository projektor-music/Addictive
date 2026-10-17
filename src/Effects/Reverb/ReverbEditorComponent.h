/*
  ==============================================================================

    ReverbEditorComponent.h
    Created: 17 Oct 2026 7:00:00pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Reverb/ReverbVisualizerComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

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

    /** Eight cells wide; the menu row, the view and four titled knob rows tall, with 8 px padding. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int cellWidth = 72, cellHeight = 64, menuRowHeight = 24, viewWidth = 320, viewHeight = 110, titleHeight = 16,
                         padding = 8, labelHeight = 14, columns = 8, shimmerRow = 19;

    /** Re-lists the tonalities for the current mode and shows Shimmer Amount only in Shimmer. */
    void refreshFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuDropdownComponent> modeMenu, tonalityMenu;
    std::unique_ptr<ReverbVisualizerComponent> view;
    /** Global, Early, Late, Ducking. */
    std::array<std::unique_ptr<TextLabelStaticComponent>, 4> sectionTitles;
    /** In table order, null where a parameter did not resolve. */
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
    /** The mode the tonality menu was last listed for, so a tonality change alone does not re-list it. */
    int listedMode = -1;
};
