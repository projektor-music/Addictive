/*
  ==============================================================================

    ModulatorAddCardComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Generate/Overtone/Units/InsertSlotConfig.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"

#include "Modulation/ModulatorRoster.h"

//==============================================================================
/**
    The rack's last card: a painted "+" square that opens the list of modulator types.

    It takes the insert slot's dummy and picker keys, because it is that same pattern on another surface.
*/
class ModulatorAddCardComponent  : public BaseComponent
{
public:
    /** @param roster answers what can be added and does the adding; must outlive this. */
    explicit ModulatorAddCardComponent(ModulatorRoster& roster);

    /** Fires with what add() returned, once a type is chosen. */
    std::function<void(ModulationSourceId)> onAdded;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;

    /** Only the square takes the pointer, so the click area and the hover colour match the drawn button. */
    bool hitTest(int x, int y) override;

    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    /** Opens the menu. */
    bool activate() override;

private:
    /** Opens the menu on the square, or hides it when it is open. */
    void openMenu();

    /** The square, centred in this card. */
    [[nodiscard]] juce::Rectangle<int> getSquareBounds() const;

    ModulatorRoster& roster;
    const InsertSlotConfig& config;
    std::unique_ptr<MenuListComponent> menu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulatorAddCardComponent)
};
