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
#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonTextComponent.h"

//==============================================================================
/** The '+' slot; a click swaps it for one row per type, and choosing or Escape swaps it back. */
class GeneratorAddSlotComponent final : public BaseComponent
{
public:
    /** Throws if `key` was never registered. */
    explicit GeneratorAddSlotComponent(ConfigKeys::GeneratorAddSlotType key);

    /** Called with the chosen type. */
    std::function<void(GeneratorRoster::Type)> onTypeChosen;

    void resized() override;
    bool keyPressed(const juce::KeyPress& key) override;

private:
    /** Shows the picker rows instead of the '+', or the reverse. */
    void setPicking(bool shouldPick);

    const GeneratorAddSlotConfig& config;
    std::unique_ptr<ButtonTextComponent> addButton;
    std::unique_ptr<ButtonTextComponent> overtoneRow;
    bool picking = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GeneratorAddSlotComponent)
};
