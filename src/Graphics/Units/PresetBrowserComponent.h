/*
  ==============================================================================

    PresetBrowserComponent.h
    Created: 30 Jun 2026 7:41:37pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/Units/PresetBrowserConfig.h"

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"

//==============================================================================
/**
    The preset bar that sits in a header: back and forward arrows, the preset-name dropdown, and a
    menu button.

    It is presentation only. Every control reports outward through the callbacks below and nothing
    here loads, saves, or even knows what a preset is -- the dropdown's contents are placeholder
    strings. Wiring it to a real preset system means assigning those callbacks and replacing the
    dropdown's items.

    The one thing it owns rather than reports is the menu button's own list, because a menu is
    presentation: what its rows MEAN still leaves through a callback. It holds one entry today, and
    is sized for the Save / Save as / Reveal entries that will join it.

    Fixed on both axes: it forwards its config's sizes, which is what lets a header reserve exactly
    its width before laying it out.
*/
class PresetBrowserComponent  : public BaseComponent
{
public:
    /**
        Resolves `type`'s config and builds all four controls.

        Holds the config by reference for this object's lifetime. Throws if `type` was never
        registered. Adopts its fixed size before returning, so the component already claims its
        space before any layout pass. The dropdown is populated with placeholder names.
    */
    explicit PresetBrowserComponent(ConfigKeys::PresetType type);

    /** Fired when the back arrow is clicked. Optional; nothing happens if unassigned. */
    std::function<void()> onBack;

    /** Fired when the forward arrow is clicked. Optional; nothing happens if unassigned. */
    std::function<void()> onForward;

    /**
        Fired when the menu button is clicked.

        A notification, not a request: the button opens this component's own menu either way. Kept
        for an owner that wants to know the menu was opened, and optional like the rest.
    */
    std::function<void()> onMenu;

    /**
        Fired when the menu's Init preset entry is chosen.

        The component knows nothing about what resetting means -- it reports the choice and the
        owner decides. Optional; the row does nothing at all if unassigned, which is the state the
        screenshot harness builds it in.
    */
    std::function<void()> onInitPreset;

    /**
        Fired with the chosen row's index when a preset is picked from the dropdown.

        The id is whatever the dropdown's current content carries, which is placeholder today -- so
        it does not yet identify a preset. It will once a real preset source replaces the stub.
    */
    std::function<void(const juce::String& presetId)> onPresetSelected;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedWidth() const override { return config.getFixedWidth(); }

    /** Forwards the config's own per-axis optional verbatim. */
    [[nodiscard]] std::optional<int> getFixedHeight() const override { return config.getFixedHeight(); }

    /** Forwards the config's margin key, so the browser insets itself within the slot its host gives it. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

private:
    /** Opens the menu under the button, or closes it if it is already open. */
    void toggleMenu();

    const PresetBrowserConfig& config;

    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<MenuDropdownComponent> presetDropdown;

    // Built in the constructor and kept for the component's lifetime, the way the waveform display
    // holds its options list: showFor() reparents it onto the top-level component when it opens, so
    // it is not a child of this one and cannot be laid out here.
    std::unique_ptr<MenuListComponent> menu;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
