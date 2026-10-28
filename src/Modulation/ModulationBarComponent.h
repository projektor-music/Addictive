/*
  ==============================================================================

    ModulationBarComponent.h
    Created: 13 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include <memory>
#include <optional>
#include <vector>

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Configs/ConfigKeys.h"

#include "Modulation/ModulationBarConfig.h"
#include "Modulation/ModulationChipComponent.h"
#include "Modulation/ModulationUiState.h"

//==============================================================================
/**
    The assignment bar: one chip per modulator, tiled left to right across the strip the dock
    reserves for it.

    **It is always present, and that is what it is for.** Arming is the plugin's one way into the
    assign gesture, so the handle that arms cannot be behind a mode or a menu -- the 28px strip was
    reserved for it before it existed precisely so nothing below would shift when it arrived.

    **The chip list comes from ModulationUiState, not from the router.** The router holds sources by
    slot and has no name or colour for one; both are interface facts, and the state is where they are
    authored. Adding a modulator therefore adds a chip with no change here.

    Built once and never rebuilt: the source list is static for a build, so there is no point at
    which a chip appears or disappears.

    Threading: message thread only.

    Ownership & lifetime: holds the state by reference and must not outlive it; each chip registers
    its own listener on it and drops it in its own destructor.
*/
class ModulationBarComponent  : public BaseComponent
{
public:
    /**
        Resolves `key`'s config and builds one chip per listed modulator.

        @param key   which bar style to draw with.
        @param state the editor's modulation state. Held by reference; must outlive this component.
    */
    ModulationBarComponent(ConfigKeys::ModulationBarType key, ModulationUiState& state);

    ~ModulationBarComponent() override;

    /** Fills the padded row with the background bar and strokes its outline; the chips draw over it. */
    void paint(juce::Graphics& g) override;

    /** Tiles the chips left to right at the config's width and gap. */
    void resized() override;

    /** Forwards the config's padding key, which is what insets the row from the strip's edges. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

    /** How many chips the bar holds, for a test asserting the strip is wide enough for them. */
    [[nodiscard]] int getChipCount() const noexcept { return (int) chips.size(); }

    /**
        The total width the chips occupy, including a gap before the first and after the last.

        Derived from the config rather than measured off the laid-out children, so it answers before
        the first layout pass -- which is when an owner sizing the strip needs it.
    */
    [[nodiscard]] int getRequiredWidth() const;

private:
    // Held by reference so a later style edit is tracked rather than snapshotted, the same way every
    // other configured component holds its config.
    const ModulationBarConfig& config;

    std::vector<std::unique_ptr<ModulationChipComponent>> chips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulationBarComponent)
};
