/*
  ==============================================================================

    PresetBrowserComponent.h
    Created: 30 Jun 2026 7:41:37pm
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/Units/PresetBrowserConfig.h"

#include "Graphics/Configs/ConfigKeys.h"

#include "Graphics/Components/BaseComponent.h"
#include "Graphics/Components/Interactive/ButtonIconComponent.h"
#include "Graphics/Components/Interactive/MenuDropdownComponent.h"

//==============================================================================
/**
    The preset bar that sits in a header: back and forward arrows, the preset-name dropdown, and a
    menu button.

    It is presentation only. All four controls report outward through the callbacks below and
    nothing here loads, saves, or even knows what a preset is -- the dropdown's contents are
    placeholder strings. Wiring it to a real preset system means assigning those callbacks and
    replacing the dropdown's items.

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

    /** Fired when the menu button is clicked. Optional; nothing happens if unassigned. */
    std::function<void()> onMenu;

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
    const PresetBrowserConfig& config;

    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<MenuDropdownComponent> presetDropdown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
