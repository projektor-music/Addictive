/*
  ==============================================================================

    MenuDropdownComponent.h
    Created: 1 Jul 2026
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "Core/Managers/FontManager.h"
#include "Core/Managers/ColorManager.h"

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Configs/Components/MenuDropdownConfig.h"

#include "Graphics/Components/BaseInteractiveComponent.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"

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
class MenuDropdownComponent  : public BaseInteractiveComponent
{
public:
    /**
        Resolves `key`'s config, takes `items` as this instance's content, and builds the rows.

        `initialSelectedIndex` is what the trigger shows before the user opens anything. It
        defaults to 0 rather than -1 deliberately, so the trigger is not blank on first paint.

        Holds the config by reference for this object's lifetime. Throws if `key` was never
        registered. Does not open the list.
    */
    MenuDropdownComponent(ConfigKeys::MenuDropdownType key, std::vector<juce::String> items,
                          int initialSelectedIndex = 0);

    ~MenuDropdownComponent() override;

    /**
        Fired with the chosen index after a row is clicked -- and after the list has already
        closed, so a handler may safely repopulate or destroy this dropdown.

        The index refers to the current item list. Not fired by setItems(), nor by any
        programmatic change: only by a user selection.
    */
    std::function<void(int index)> onSelect;

    /**
        Replaces the item list and rebuilds every row.

        Clamps the selection: an index past the new end becomes 0, or -1 when the list is empty.
        Does not fire onSelect even when the selection changes as a result. Safe to call while
        open -- the list is re-measured and repositioned.
    */
    void setItems(std::vector<juce::String> newItems);

    /** The selected index, or -1 when the item list is empty. */
    [[nodiscard]] int getSelectedIndex() const { return selectedIndex; }

    /** The selected item's text, or an empty string when the index is out of range or unset. */
    [[nodiscard]] juce::String getSelectedText() const;

    /** Whether the list is currently open. */
    [[nodiscard]] bool isOpened() const { return opened; }

    /**
        Opens the list beneath the trigger, reparenting it onto the top-level component.

        No-op if already open, or if this component is still its own top-level -- there would be
        nothing to reparent onto. Starts the global click watcher.
    */
    void open();

    /**
        Closes the list, detaching it from the top-level component and stopping the global watcher.

        No-op if already closed, so it is safe to call without checking -- which the destructor
        relies on.
    */
    void close();

    void paint (juce::Graphics&) override;
    void resized() override;

    /** Repositions the open list. Needed because the list is not a child, so it does not follow. */
    void moved() override;

    /** Forwards the config's margin key, so the trigger paints inside it rather than edge-to-edge. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getMarginKey() const override { return config.getMarginKey(); }

    /** Forwards the config's padding key, which is what insets the selected text from the border box. */
    [[nodiscard]] std::optional<ConfigKeys::EdgeType> getPaddingKey() const override { return config.getPaddingKey(); }

private:
    /**
        The container the rows live in -- a plain component, so it can be reparented onto the
        top-level component while open and escape the owning panel's clipping.

        Owned by the dropdown for its whole lifetime; only its parentage changes. It knows nothing
        about the dropdown: rows report clicks through a callback rather than back up an owner
        pointer.
    */
    class ListHolder  : public juce::Component
    {
    public:
        /**
            Resolves the row style once from the dropdown's own config, so every row shares it.

            Holds both configs by reference, so `dropdownConfig` must outlive this object.
        */
        explicit ListHolder(const MenuDropdownConfig& dropdownConfig);

        ~ListHolder() override;

        /**
            Destroys every existing row, builds one per entry of `items`, then lays them out.

            `rowClicked` is invoked with a row's index when that row is clicked. It is copied into
            each row's own callback, so it must stay valid for as long as the rows do. Calling this
            invalidates any pointer to a previous row.
        */
        void rebuildRows(const std::vector<juce::String>& items, const std::function<void(int)>& rowClicked);

        /**
            The height needed to show every row at its configured height.

            Reflects the rows built by the last rebuildRows() call rather than the current bounds --
            the dropdown uses it to decide what bounds to give this holder.
        */
        [[nodiscard]] int getPreferredHeight() const;

        void paint (juce::Graphics&) override;
        void resized() override;

    private:
        const MenuDropdownConfig& dropdownConfig;
        const MenuItemConfig& itemConfig;
        std::vector<std::unique_ptr<MenuItemComponent>> rows;

        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ListHolder)
    };

    /**
        Closes the dropdown when a click lands outside both the trigger and the open list.

        A separate object rather than the dropdown itself, and that is not a style choice:
        juce::Component already IS-A MouseListener, so registering the dropdown globally would make
        its own mouseDown fire for every click anywhere on screen, colliding with the trigger's own
        local click handling.
    */
    class OutsideClickWatcher  : private juce::MouseListener
    {
    public:
        /** Stores `owner` by reference. The watcher is a member of it, so it cannot outlive it. */
        explicit OutsideClickWatcher(MenuDropdownComponent& owner);

        /** Stops listening if still active, so no global listener can outlive this object. */
        ~OutsideClickWatcher() override;

        /** Begins listening to every click on the desktop. Idempotent. */
        void start();

        /** Stops listening. Idempotent, so it is safe to call without knowing the current state. */
        void stop();

    private:
        void mouseDown(const juce::MouseEvent& event) override;

        MenuDropdownComponent& owner;
        bool listening = false;

        JUCE_DECLARE_NON_COPYABLE (OutsideClickWatcher)
    };

    const MenuDropdownConfig& config;
    std::vector<juce::String> items;
    int selectedIndex;
    bool opened = false;

    std::unique_ptr<ListHolder> list;
    OutsideClickWatcher outsideClickWatcher;

    /** Opens if closed, closes if open. Wired to the base class's onClick. */
    void toggle();

    /**
        Records `index` as the selection, closes the list, then fires onSelect.

        Closing before the callback is deliberate: it leaves a handler free to repopulate or
        destroy this dropdown without the list still attached to the top-level component.
    */
    void selectItem(int index);

    /**
        Positions the list directly below the trigger, converting this component's coordinates into
        the top-level component's.

        Must run before the list is first shown, and again on any move or resize -- the list is not
        a child of this component, so nothing repositions it automatically. No-op while this
        component is still its own top-level.
    */
    void updateListBounds();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuDropdownComponent)
};
