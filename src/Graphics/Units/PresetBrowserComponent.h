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
#include "Manual/ManualLevel.h"

//==============================================================================
/**
    The preset bar that sits in a header: back and forward arrows, the preset-name dropdown, and a
    menu button.

    It is presentation only. Every control reports outward through the callbacks below and nothing
    here loads, saves, or even knows what a preset is -- the dropdown's contents are placeholder
    strings. Wiring it to a real preset system means assigning those callbacks and replacing the
    dropdown's items.

    The one thing it owns rather than reports is the menu button's own list, because a menu is
    presentation: what its rows MEAN still leaves through a callback. Its entries follow what the
    owner has WIRED -- a row whose callback is unassigned is not drawn at all -- so the same class
    serves the interface's own bar and a component's header without either offering the other's
    actions. It is sized for the Save / Save as / Reveal entries that will join it.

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
        Fired when the menu's Reset Interface Size entry is chosen.

        The entry appears only when this is wired, which is what keeps it off the generator's and the
        modulation dock's own menus -- an interface-wide action does not belong on a component-scoped
        one. That is why the menu is rebuilt on open rather than built once in the constructor.
    */
    std::function<void()> onResetInterfaceSize;

    /**
        Fired when the menu's Console entry is chosen.

        The entry appears only when this is wired, the same rule as onResetInterfaceSize.
    */
    std::function<void()> onOpenConsole;

    /** Fired with the new state when the "Keyboard Navigation" checkbox is toggled; the entry is offered only when this is set. */
    std::function<void(bool)> onKeyboardNavigationToggled;

    /** Sets the "Keyboard Navigation" checkbox without firing onKeyboardNavigationToggled. */
    void setKeyboardNavigationChecked(bool checked);

    /** Fired when the "Manual" entry is chosen; the entry is offered only when this is set. */
    std::function<void()> onOpenManual;

    /** Fired when the manual button is clicked; never fired when the config names no manual button. */
    std::function<void()> onManualButtonClicked;

    /** The manual button right of the menu button, or nullptr when the config names none. */
    [[nodiscard]] ButtonIconComponent* getManualButton() const noexcept { return manualButton.get(); }

    /** Fired with the chosen level when a "Manual Level" entry is chosen; the folder is offered only when this is set. */
    std::function<void(ManualLevel)> onManualLevelChosen;

    /** Ticks the "Manual Level" entry for `level` without firing onManualLevelChosen. */
    void setManualLevel(ManualLevel level);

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

    /**
        Fills the menu with the entries this instance's wired callbacks earn it.

        Called on every open rather than once in the constructor, because an owner wires its
        callbacks AFTER construction -- a menu built in the constructor would always be the menu of a
        browser nothing had been wired to yet.
    */
    void rebuildMenu();

    const PresetBrowserConfig& config;

    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<ButtonIconComponent> manualButton;
    std::unique_ptr<MenuDropdownComponent> presetDropdown;

    // Built in the constructor and kept for the component's lifetime, the way the waveform display
    // holds its options list: showFor() reparents it onto the top-level component when it opens, so
    // it is not a child of this one and cannot be laid out here.
    std::unique_ptr<MenuListComponent> menu;

    bool keyboardNavigationChecked = false;
    ManualLevel manualLevel = ManualLevel::Beginner;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
