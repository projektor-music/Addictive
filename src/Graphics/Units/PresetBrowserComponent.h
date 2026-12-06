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
#include "Graphics/Components/TextEditor/TextEntryComponent.h"
#include "Graphics/Units/ConfirmPopupComponent.h"
#include "Manual/ManualLevel.h"

//==============================================================================
/**
    The preset bar that sits in a header: back and forward arrows, the preset-name dropdown, and a
    menu button.

    It is presentation only. Every control reports outward through the callbacks below and nothing
    here loads, saves, or even knows what a preset is: the owner pushes the list in with
    setPresetNodes(), the shown name with setCurrentPreset(), and asks for a typed name with
    beginNameEntry().

    The one thing it owns rather than reports is the menu button's own list, because a menu is
    presentation: what its rows MEAN still leaves through a callback. Its entries follow what the
    owner has WIRED -- a row whose callback is unassigned is not drawn at all -- so the same class
    serves the interface's own bar and a component's header without either offering the other's
    actions.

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
        space before any layout pass. The preset list starts empty and the trigger reads "Init".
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

    /** The manual button left of the menu button, or nullptr when the config names none. */
    [[nodiscard]] ButtonIconComponent* getManualButton() const noexcept { return manualButton.get(); }

    /** Fired with the chosen level when a "Manual Level" entry is chosen; the folder is offered only when this is set. */
    std::function<void(ManualLevel)> onManualLevelChosen;

    /** Ticks the "Manual Level" entry for `level` without firing onManualLevelChosen. */
    void setManualLevel(ManualLevel level);

    /** Adds `label` as the menu's last entry, firing `action` after the menu has hidden; an empty `action` removes it. */
    void setWindowAction(const juce::String& label, std::function<void()> action);

    /** Greys the window action's entry; it stays listed. */
    void setWindowActionEnabled(const bool enabled) noexcept { windowActionEnabled = enabled; }

    /** Fired with the chosen leaf's id when a preset is picked from the dropdown. */
    std::function<void(const juce::String& presetId)> onPresetSelected;

    /** Fired when Save is chosen. */
    std::function<void()> onSave;
    /** Fired when Save As is chosen. */
    std::function<void()> onSaveAs;
    /** Fired when Rename is chosen. */
    std::function<void()> onRename;
    /** Fired when Delete is confirmed in its popup. */
    std::function<void()> onDelete;
    /** Fired when Show in Folder is chosen. */
    std::function<void()> onShowInFolder;

    /** Adds the folder `builder` returns after Show in Folder each time the menu opens; `onChosen` receives its leaves' ids, and a keep-open leaf leaves the menu open. */
    void setExtraFolder(std::function<MenuNode()> builder, std::function<void(const juce::String& id)> onChosen);

    /** Fired as the preset list opens, so the owner can rescan before it shows. */
    std::function<void()> onListOpening;

    /** Replaces the preset list; a leaf's id is what onPresetSelected reports. */
    void setPresetNodes(std::vector<MenuNode> nodes);

    /** Selects `id` when listed and draws `displayName`, followed by "*" when `modified`. */
    void setCurrentPreset(const juce::String& id, const juce::String& displayName, bool modified);

    /**
        Replaces the preset name with a text field holding `initialText`, all selected and focused.

        Enter with non-blank text hides the field and calls `onCommit` with the trimmed text; Escape,
        blank text or focus loss hides it without calling anything.
    */
    void beginNameEntry(const juce::String& initialText, std::function<void(const juce::String&)> onCommit);

    /** Whether the name field is showing. */
    [[nodiscard]] bool isEditingName() const noexcept;

    /** The open delete confirmation, or nullptr when none is showing. */
    [[nodiscard]] ConfirmPopupComponent* getDeleteConfirm() const noexcept;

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

    /** Hides the name field and shows the dropdown again; a no-op when the field is already hidden. */
    void endNameEntry();

    /** Raises the delete confirmation over this browser's window; does nothing when there is no window to cover. */
    void beginDeleteConfirm();

    /** Returns keyboard focus to the menu button when keyboard navigation is on; the popup has already removed itself. */
    void endDeleteConfirm();

    const PresetBrowserConfig& config;

    std::unique_ptr<ButtonIconComponent> backButton;
    std::unique_ptr<ButtonIconComponent> forwardButton;
    bool windowActionEnabled = true;

    std::unique_ptr<ButtonIconComponent> menuButton;
    std::unique_ptr<ButtonIconComponent> manualButton;
    std::unique_ptr<MenuDropdownComponent> presetDropdown;

    // Hidden rather than destroyed when an entry ends, because its own onReturnKey is on the stack when Enter commits.
    std::unique_ptr<TextEntryComponent> nameEntry;
    std::function<void(const juce::String&)> nameCommit;

    // Built in the constructor and kept for the component's lifetime, the way the waveform display
    // holds its options list: showFor() reparents it onto the top-level component when it opens, so
    // it is not a child of this one and cannot be laid out here.
    std::unique_ptr<MenuListComponent> menu;

    // Kept until the next raise or this browser's destruction, because its own button's click is on the stack when it is answered.
    std::unique_ptr<ConfirmPopupComponent> deleteConfirm;
    juce::String currentDisplayName { "Init" };

    bool keyboardNavigationChecked = false;
    ManualLevel manualLevel = ManualLevel::Beginner;
    juce::String windowActionLabel;
    std::function<void()> windowAction;

    // Unset on every browser but an effect window's; the folder is rebuilt on each open and kept to route its leaves.
    std::function<MenuNode()> extraFolderBuilder;
    std::function<void(const juce::String&)> onExtraChosen;
    MenuNode extraFolder;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetBrowserComponent)
};
