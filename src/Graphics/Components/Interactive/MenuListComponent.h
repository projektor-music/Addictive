/*
  ==============================================================================

    MenuListComponent.h
    Created: 8 Aug 2026 5:22:10pm
    Author:  projektor-music

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"

class MenuDropdownConfig;
class MenuItemConfig;

//==============================================================================
/**
    The floating row list a menu opens: owns the rows, floats clear of clipping, and dismisses
    itself on an outside click.

    Extracted from `MenuDropdownComponent`, where it lived as a private nested class. It is separate
    because a dropdown trigger is only one of the things that opens a menu -- a menu button and a
    right-click point are the others -- and none of them could reach it while it was private.

    It is a plain `juce::Component`, not a `BaseComponent`: it is never laid out by a parent, never
    carries a margin, and positions itself in the top-level component's coordinate space.

    It knows nothing about who opened it. Rows report clicks through a callback, and dismissal is
    reported through `onDismiss` rather than by calling back into an owner.
*/
class MenuListComponent  : public juce::Component
{
public:
    /**
        Resolves the row style once from `dropdownConfig`, so every row shares it.

        Holds the config by reference, so it must outlive this object. Throws if the config's item
        key was never registered.
    */
    explicit MenuListComponent(const MenuDropdownConfig& dropdownConfig);

    /** Hides first, so no global mouse listener and no parent pointer outlives this object. */
    ~MenuListComponent() override;

    /**
        Destroys every existing row, builds one per entry of `items`, then lays them out.

        `rowClicked` is invoked with a row's index when that row is clicked. It is copied into each
        row's own callback, so it must stay valid for as long as the rows do. Calling this
        invalidates any pointer to a previous row.
    */
    void rebuildRows(const std::vector<juce::String>& items, const std::function<void(int)>& rowClicked);

    /**
        The height needed to show every row at its configured height.

        Reflects the rows built by the last rebuildRows() call rather than the current bounds --
        a caller uses it to decide what bounds to ask for.
    */
    [[nodiscard]] int getPreferredHeight() const;

    /**
        Floats this list over `anchor`'s top-level component, covering `anchorLocalArea`.

        `anchorLocalArea` is in `anchor`'s own coordinates and gets converted, so a caller works in
        the space it already thinks in. `anchor` is also excluded from outside-click dismissal,
        since whatever opened the list normally has its own click handling for the same press.

        Returns false and does nothing when `anchor` has no parent: its top-level component is then
        itself, and attaching the list to it would put the list back inside the very clipping this
        exists to escape. **A parentless anchor therefore cannot open a menu at all** -- which is
        the state a component is in during construction, and also in a headless snapshot harness.
    */
    bool showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea);

    /** Detaches from its parent and stops listening. Idempotent. */
    void hide();

    /** Whether the list is currently floating. */
    [[nodiscard]] bool isShowing() const { return showing; }

    /**
        Re-runs showFor()'s positioning without re-showing, for when the anchor has moved or resized.

        Does nothing if the list is not currently showing.
    */
    void updateBoundsFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea);

    /**
        Fired when a click lands outside both this list and its anchor.

        The list does **not** hide itself in response -- the owner decides, because it usually has
        its own state to update in the same breath.
    */
    std::function<void()> onDismiss;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    /**
        Closes the menu when a click lands outside both the list and its anchor.

        A separate object rather than the list itself, and that is not a style choice:
        juce::Component already IS-A MouseListener, so registering the list globally would make its
        own mouseDown fire for every click anywhere on screen.
    */
    class OutsideClickWatcher  : private juce::MouseListener
    {
    public:
        /** Stores `owner` by reference. The watcher is a member of it, so it cannot outlive it. */
        explicit OutsideClickWatcher(MenuListComponent& owner);

        /** Stops listening if still active, so no global listener can outlive this object. */
        ~OutsideClickWatcher() override;

        /** Begins listening to every click on the desktop. Idempotent. */
        void start();

        /** Stops listening. Idempotent, so it is safe to call without knowing the current state. */
        void stop();

    private:
        void mouseDown(const juce::MouseEvent& event) override;

        MenuListComponent& owner;
        bool listening = false;

        JUCE_DECLARE_NON_COPYABLE (OutsideClickWatcher)
    };

    const MenuDropdownConfig& dropdownConfig;
    const MenuItemConfig& itemConfig;
    std::vector<std::unique_ptr<MenuItemComponent>> rows;

    // The component that opened this list, kept only so an outside click can exclude it. Cleared on
    // hide() so a stale pointer can never be dereferenced while the list is closed.
    juce::Component* anchorComponent = nullptr;

    bool showing = false;
    OutsideClickWatcher outsideClickWatcher;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuListComponent)
};
