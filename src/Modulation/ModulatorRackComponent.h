/*
  ==============================================================================

    ModulatorRackComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>
#include <vector>

#include "Core/Parameters/DomainStateRegistry.h"
#include "Core/Parameters/DomainStateWatcher.h"
#include "Core/Parameters/ParameterRegistry.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/General/FloatingLayerComponent.h"
#include "Graphics/Components/General/PanelComponent.h"
#include "Graphics/Components/Interactive/CopyPasteMenu.h"
#include "Graphics/Units/ConfirmPopupComponent.h"

#include "Modulation/ModulationUiState.h"
#include "Modulation/ModulatorAddCardComponent.h"
#include "Modulation/ModulatorRoster.h"

//==============================================================================
/**
    The row of modulator cards inside the rack's viewport, rebuilt from the roster.

    Cards are built and destroyed on the order entry's watch rather than where a change is made, so a card's
    own close button can remove it without destroying itself mid-click, and a preset load takes the same path.
*/
class ModulatorRackComponent  : public BaseComponent
{
public:
    /** All six references must outlive this; the `floatingLayer` is declared before this for that reason. */
    ModulatorRackComponent(ModulatorRoster& roster, ParameterRegistry& registry, DomainStateRegistry& domainState,
                           DomainStateWatcher& watcher, FloatingLayerComponent& floatingLayer,
                           ModulationUiState& modulation);

    /** Drops this component's watch, which the watcher holds as a bare pointer. */
    ~ModulatorRackComponent() override;

    /** Tiles the cards and the '+' card from the inset. */
    void resized() override;

    /** Paints the modulator cards' shadows. */
    void paint(juce::Graphics& g) override;

    /** The row's width, including the inset after the '+' card. */
    [[nodiscard]] int getRequiredWidth() const;

    /** The rack's inset, set by the editor because it depends on the rack panel's outline. */
    void setInset(int newInset);

    /** Makes the cards match the roster, firing onRosterChanged when anything moved. */
    void sync();

    /** The card showing `source`, or nullptr. */
    [[nodiscard]] PanelComponent* findCard(ModulationSourceId source) const;

    /** Fires after sync() changed the cards. */
    std::function<void()> onRosterChanged;

    /** Fires after a card the user just added exists, so the owner can scroll to it. */
    std::function<void(ModulationSourceId)> onCardAdded;

private:
    /** One built card and the modulator it shows. */
    struct Card
    {
        ModulationSourceId source = ModulationSourceId::None;
        std::unique_ptr<PanelComponent> panel;
    };

    /** Builds `source`'s card and routes its close button to requestRemove(). */
    [[nodiscard]] std::unique_ptr<PanelComponent> makeCard(ModulationSourceId source);

    /** Removes `source`, asking first when it has assignments. */
    void requestRemove(ModulationSourceId source);

    /** Opens `source`'s right-click menu under `header`: the clipboard rows for an LFO or an envelope, then the Randomization folder. */
    void openCardMenu(ModulationSourceId source, juce::Component& header);

    ModulatorRoster& roster;
    ParameterRegistry& registry;
    DomainStateRegistry& domainState;
    DomainStateWatcher& watcher;
    FloatingLayerComponent& floatingLayer;
    ModulationUiState& modulation;

    std::vector<Card> cards;
    std::unique_ptr<ModulatorAddCardComponent> addCard;
    std::unique_ptr<ConfirmPopupComponent> removeConfirm;

    // One menu for every card, pointed at the card whose header was right-clicked.
    CopyPasteMenu copyPasteMenu;

    // Draws every card roll.
    juce::Random random;

    ModulationSourceId pendingAdded = ModulationSourceId::None;
    int inset = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulatorRackComponent)
};
