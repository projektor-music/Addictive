/*
  ==============================================================================

    CompressorEditorComponent.h
    Created: 17 Oct 2026 11:00:00am
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Effects/Canvas/EffectUiContext.h"
#include "Effects/Compressor/CompressorGraphComponent.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/InteractiveSlider/KnobComponent.h"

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

    /** The menu row over the graph and the knob grid, with 8 px padding and gap. */
    [[nodiscard]] juce::Rectangle<int> getPreferredBounds() const;

private:
    static constexpr int graphSize = 240, cellWidth = 72, cellHeight = 64, menuRowHeight = 24, padding = 8, gap = 8, labelHeight = 14,
                         gridColumns = 4;

    /** The menus show what the patch holds. */
    void refreshMenusFromState();

    const int slot;
    EffectUiContext& context;
    std::unique_ptr<MenuDropdownComponent> modeMenu, detectorMenu;
    std::unique_ptr<CompressorGraphComponent> graph;
    std::vector<std::unique_ptr<KnobComponent>> knobs;
    std::vector<std::unique_ptr<TextLabelStaticComponent>> labels;
};
