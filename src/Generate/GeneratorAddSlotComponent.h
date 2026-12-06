/*
  ==============================================================================

    GeneratorAddSlotComponent.h
    Created: 31 Oct 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <functional>
#include <memory>

#include "Generate/GeneratorListConfig.h"
#include "Generate/GeneratorRoster.h"
#include "Generate/Overtone/Units/InsertSlotConfig.h"
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"

//==============================================================================
/**
    The '+' slot under the generators: the modulator rack's painted square, opening a dropdown of generator types.

    Sized to its square by its owner, so its outline, its click area and its menu's anchor are the square.
*/
class GeneratorAddSlotComponent final : public BaseComponent
{
public:
    /** Throws if `key` was never registered. */
    explicit GeneratorAddSlotComponent(ConfigKeys::GeneratorAddSlotType key);

    /** Called with the chosen type. */
    std::function<void(GeneratorRoster::Type)> onTypeChosen;

    /** Whether the clipboard holds a generator, which adds Paste and Paste with modulation to the menu. */
    std::function<bool()> canPaste;

    /** Called when one of the two pastes is chosen. */
    std::function<void(bool withModulation)> onPasteChosen;

    void paint(juce::Graphics& g) override;
    void mouseUp(const juce::MouseEvent& event) override;

    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    /** Opens the menu. */
    bool activate() override;

    /** The painted square's side, which is this component's whole size. */
    [[nodiscard]] int getSquareSize() const noexcept;

private:
    /** Opens the menu on the square, or hides it when it is open. */
    void openMenu();

    const InsertSlotConfig& config;
    std::unique_ptr<MenuListComponent> menu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GeneratorAddSlotComponent)
};
