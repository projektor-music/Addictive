/*
  ==============================================================================

    ModMatrixComponent.h
    Created: 24 Oct 2026 6:27:04pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/TextLabelStaticComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Viewport/ViewportHorizontalComponent.h"
#include "Graphics/Configs/ConfigKeys.h"
#include "Modulation/Matrix/ModMatrixConfig.h"
#include "Modulation/Matrix/ModMatrixStripComponent.h"
#include "Modulation/ModulationRouter.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    The Assign tab: every modulated parameter as a card, in creation order, in one sideways-scrolling row ending in
    the add-parameter card.

    Rebuilt from ModulationRouter::orderedStrips() whenever that answer changes, which covers a card or an assignment
    appearing, disappearing or moving; a value edit changes no index, so it rebuilds nothing.

    Threading: message thread only.

    Ownership & lifetime: owned by the editor; holds the state by reference and must not outlive it. Unwatches in
    its destructor.
*/
class ModMatrixComponent final : public BaseComponent
{
public:
    /**
        Resolves `key`'s config and builds the cards for the current assignments; a navigation level titled "Mod Matrix".

        @param liveCables the patch's live cables, asked each time the menu opens and the cards are built; empty when unset.
    */
    ModMatrixComponent(ConfigKeys::ModMatrixType key, ModulationUiState& state,
                       std::function<std::vector<LiveCable>()> liveCables = {});

    /** Drops this tab's watches. */
    ~ModMatrixComponent() override;

    /** Whether effect slot `slot` holds an effect, so the add-parameter menu can offer its parameters; unset offers none. */
    std::function<bool(int slot)> isEffectSlotOccupied;

    /** Asked which generators the add-parameter menu lists. */
    std::function<bool(int generator)> isGeneratorHeld;

    /** Gives the viewport the whole tab and lays the card row out. */
    void resized() override;

private:
    class Content;

    /** Gives every assigned target a card, recomputes the order and rebuilds when it moved. What both watches fire. */
    void refreshFromState();

    /** Replaces every card from `model`. */
    void rebuildStrips();

    /** Places the cards and the add-parameter card and sizes the content to them. */
    void layoutContent();

    /** Hands a wheel event to the row's viewport, which scrolls sideways. */
    void scrollRow(const juce::MouseEvent& event, const juce::MouseWheelDetails& wheel);

    const ModMatrixConfig& config;
    ModulationUiState& state;

    std::vector<ModulationRouter::OrderedStrip> model;

    std::unique_ptr<ViewportHorizontalComponent> viewport;
    std::unique_ptr<Content> content;
    std::unique_ptr<TextLabelStaticComponent> emptyLabel;
    std::unique_ptr<MenuDropdownComponent> addParameterMenu;

    std::function<std::vector<LiveCable>()> liveCables;

    /** The live cables, or none when no source was given. */
    [[nodiscard]] std::vector<LiveCable> currentCables() const { return liveCables ? liveCables() : std::vector<LiveCable> {}; }

    std::vector<std::unique_ptr<ModMatrixStripComponent>> strips;

    // Set by the add-parameter menu, so the layout that follows shows the new card at the row's right end.
    bool scrollToEnd = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModMatrixComponent)
};
