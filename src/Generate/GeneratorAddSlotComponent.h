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
/** The '+' slot under the generators: the modulator rack's painted square, opening a dropdown of generator types. */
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

    /** Only the square takes the pointer, so the click area and the hover colour match the drawn button. */
    bool hitTest(int x, int y) override;

    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;

    /** Opens the menu. */
    bool activate() override;

private:
    /** Opens the menu on the square, or hides it when it is open. */
    void openMenu();

    /** The square, centred in this slot. */
    [[nodiscard]] juce::Rectangle<int> getSquareBounds() const;

    const InsertSlotConfig& config;
    std::unique_ptr<MenuListComponent> menu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GeneratorAddSlotComponent)
};
