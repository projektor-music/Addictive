/*
  ==============================================================================

    MenuDropdownComponent.h
    Created: 1 Jul 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/MenuDropdownConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/TextBearing.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"
#include "Graphics/Components/Interactive/MenuListComponent.h"

//==============================================================================
/**
    A dropdown: a trigger box showing the current selection, and a list that opens beneath it.

    The open list is deliberately NOT a child of this component. It is reparented onto the
    top-level component while open, because a list drawn as a child would be clipped by whatever
    panel the trigger sits in -- and a dropdown that cannot overflow its container is useless. The
    list object itself is owned here for this component's whole lifetime; only its parentage
    changes.

    Closing is driven from three directions: clicking the trigger toggles, clicking a row selects
    and closes, and clicking anywhere else closes via a global mouse listener. That listener is
    never left running while the dropdown is closed.

    A dropdown only opens once it is inside a real component hierarchy. open() is a no-op while
    this component is still its own top-level, which is the normal state during construction.
*/
class MenuDropdownComponent  : public BaseInteractiveComponent,
                               public TextBearing
{
public:
    /**
        Resolves `key`'s config, takes `items` as this instance's content, and builds the rows.

        `initialSelectedIndex` is what the trigger shows before the user opens anything. It
        defaults to 0 rather than -1 deliberately, so the trigger is not blank on first paint.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered. Does not open the list.
    */
    MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<MenuNode> nodes,
                          juce::String initialSelectedId = {});

    /**
        Flat convenience overload: builds a single-level menu, each label becoming its own id.

        Most menus have no nesting, so this keeps them a one-liner. `initialSelectedIndex` indexes
        `labels` and defaults to 0 rather than -1 deliberately, so the trigger is not blank on first
        paint. Delegates to the node constructor.
    */
    MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> labels,
                          int initialSelectedIndex = 0);

    ~MenuDropdownComponent() override;

    /**
        Fired with the chosen leaf's id after a row is clicked -- and after the list has already
        closed, so a handler may safely repopulate or destroy this dropdown.

        **Leaves only.** Opening a folder is navigation, not selection, and never fires this. Not
        fired by setNodes()/setItems() either, nor by any programmatic change: only by a user
        selection. The id's meaning is whatever the caller who built the nodes decided.
    */
    std::function<void(const juce::String& id)> onSelect;

    /**
        Replaces the menu content and rebuilds every row.

        Clears the selection if the previously selected id is no longer present. Does not fire
        onSelect even when the selection changes as a result. Safe to call while open -- the list is
        re-measured and repositioned.
    */
    void setNodes(std::vector<MenuNode> newNodes);

    /** Flat convenience overload of setNodes(), each label becoming its own id. */
    void setItems(std::vector<juce::String> labels);

    /**
        Sets the selection programmatically, without firing onSelect.

        The push half of the selection API: the constructor takes an initial id and a user click
        sets one, and this is how a component whose value lives elsewhere -- domain state polled
        through a watcher -- gets what it holds onto the trigger.

        **An id naming no leaf is IGNORED**, where setNodes() clears the selection in the same
        situation. The two differ because the situations do: setNodes() has genuinely thrown the old
        selection away, and showing something the user never chose would be worse than showing
        nothing, whereas a caller pushing state in has a real value and blanking the trigger would
        lose it. Folders are never matched -- an id belongs to a leaf.

        Does not fire onSelect, matching setNodes(): only a user selection does.

        @param id  The leaf id to select. Ignored if no leaf carries it.
    */
    void setSelectedId(const juce::String& id);

    /** The selected leaf's id, or an empty string when nothing is selected. */
    [[nodiscard]] juce::String getSelectedId() const { return selectedId; }

    /** The selected leaf's label, or an empty string when the id matches nothing in the tree. */
    [[nodiscard]] juce::String getSelectedText() const;

    /** Fired by open() before the list is shown, so an owner can repopulate it with setNodes(). */
    std::function<void()> onBeforeOpen;

    /** Overrides what the trigger draws and reports; std::nullopt goes back to the selected leaf's label. */
    void setTriggerText(std::optional<juce::String> text);

    /** The override when set, else getSelectedText(). */
    [[nodiscard]] juce::String getTriggerText() const;

    /** Whether the list is currently open. Delegated, so there is no flag to keep in sync. */
    [[nodiscard]] bool isOpened() const;

    /**
        Opens the list beneath the trigger.

        No-op if already open, or if this component is still its own top-level -- the list refuses
        to float in that case, since there would be nothing to reparent onto. The floating and the
        outside-click watching both belong to the list, not to this trigger.
    */
    void open();

    /** Opens the list under keyboard navigation, or closes it when open. */
    bool activate() override;

    /** A combo box whose value is the selected entry's text. */
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    /**
        Closes the list, detaching it from the top-level component and stopping the global watcher.

        No-op if already closed, so it is safe to call without checking -- which the destructor
        relies on.
    */
    void close();

    /** The text this widget draws. @see TextBearing */
    [[nodiscard]] juce::String getDrawnText() const override;
    /** The font it draws with, at its resolved height. @see TextBearing */
    [[nodiscard]] juce::Font getDrawnFont() const override;
    /** The box its text is laid into. @see TextBearing */
    [[nodiscard]] juce::Rectangle<int> getTextBox() const override;
    /** The box its outline is drawn on, or empty for none. @see TextBearing */
    [[nodiscard]] juce::Rectangle<int> getOutlineBox() const override;
    /** Its config's outline width, or 0 for none. @see TextBearing */
    [[nodiscard]] float getOutlineThickness() const override;
    /** How its text sits in the text box. @see TextBearing */
    [[nodiscard]] juce::Justification getTextJustification() const override;

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Repositions the open list. Needed because the list is not a child, so it does not follow. */
    void moved() override;

    /** Forwards the config's margin key, so the trigger paints inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

    /** Forwards the config's padding key, which is what insets the selected text from the border box. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    const MenuDropdownConfig& config;
    std::vector<MenuNode> nodes;
    juce::String selectedId;
    std::optional<juce::String> triggerText;

    std::unique_ptr<MenuListComponent> list;

    /** Opens if closed, closes if open. Wired to the base class's onClick. */
    void toggle();

    /**
        Records `id` as the selection, closes the list unless the leaf asked to stay open, then
        fires onSelect.

        Closing before the callback is deliberate: it leaves a handler free to repopulate or
        destroy this dropdown without the list still attached to the top-level component. A
        keep-open leaf fires onSelect just the same -- only the closing differs.
    */
    void selectId(const juce::String& id, bool keepOpen);

    /** The list's rectangle in this trigger's own coordinates, hung off the border box. */
    [[nodiscard]] juce::Rectangle<int> listAreaInLocalSpace() const;

    /**
        Re-positions the open list against the trigger's current bounds.

        Must run on any move or resize -- the list is not a child of this component, so nothing
        repositions it automatically. No-op while the list is closed; the conversion into top-level
        coordinates is the list's own job.
    */
    void updateListBounds();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuDropdownComponent)
};
