/*
  ==============================================================================

    MenuListComponent.h
    Created: 8 Aug 2026 5:22:10pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Configs/ConfigKeys.h"
#include "Graphics/Components/Interactive/MenuItemComponent.h"
#include "Graphics/Components/Interactive/MenuFolderComponent.h"
#include "Graphics/Components/Interactive/MenuNode.h"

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
        Destroys every existing row, builds one per node, then lays them out.

        A leaf becomes a `MenuItemComponent`, a folder a `MenuFolderComponent` that opens a child
        list. `onLeafChosen` is invoked with a leaf's id and its keep-open flag -- **only ever a
        leaf's**, since folders navigate rather than select. It is copied into each row's own callback
        and into every child list, so it must stay valid for as long as the rows do.

        Calling this invalidates any pointer to a previous row, and closes any open submenu.
    */
    void setNodes(const std::vector<MenuNode>& nodes, std::function<void(const juce::String&, bool)> onLeafChosen);

    /**
        The height every row would need if nothing constrained it.

        An *ideal*, not a promise: a floating list caps itself to the window, so a menu with more
        rows than fit renders shorter than this and scrolls. Reflects the last setNodes() call
        rather than the current bounds.
    */
    [[nodiscard]] int getPreferredHeight() const;

    /**
        The row component at `index`, or nullptr when out of range.

        Rows live inside a scrolling viewport rather than directly under this component, so they
        cannot be reached with getChildComponent(). Exists for callers that must address a row --
        tests today, keyboard navigation when it arrives.
    */
    [[nodiscard]] juce::Component* rowAt(int index) const;

    /**
        Scrolls the row area so `offsetY` pixels of it sit above the visible top edge.

        Measured in the row area's own pixels, so it is independent of the outline inset. Clamped to
        the scrollable range by the viewport: an offset past the end lands at the end, and a negative
        one at the top, so no caller has to know the content height.

        Exists for callers that must drive the scroll rather than wait for the mouse -- tests today,
        scroll-to-selection and keyboard navigation when they arrive.
    */
    void setScrollOffset(int offsetY);

    /** How far the row area is currently scrolled, in pixels from the top. */
    [[nodiscard]] int getScrollOffset() const;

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

    /**
        Detaches from its parent and stops listening, closing any open submenu first.

        Idempotent, and cascades: hiding a list hides the whole chain below it.
    */
    void hide();

    /** Whether the list is currently floating. */
    [[nodiscard]] bool isShowing() const { return showing; }

    /** How many columns the rows are currently laid across. */
    [[nodiscard]] int getColumnCount() const { return columnCount; }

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

    /**
        Opens `node`'s children in a child list beside `folderRow`, replacing any submenu already open.

        Clicking the folder that is already open closes it instead, so a folder row toggles.
    */
    void openSubmenu(const MenuNode& node, const MenuFolderComponent& folderRow);

    /**
        Whether this list is the innermost one currently open, and therefore the one to highlight.

        A root list is never highlighted, even with nothing open below it: the cue means "you went
        deeper", so colouring a plain unnested menu would drain it of meaning.
    */
    [[nodiscard]] bool isDeepestOpenList() const { return parentList != nullptr && submenu == nullptr; }

    /** Pushes the current depth answer onto every row, so the highlight follows navigation. */
    void applyDepthToRows();

    /** The inset the outline occupies, which rows must stay clear of or they paint over it. */
    [[nodiscard]] int outlineInset() const;

    /** Closes the open submenu and everything below it. No-op when none is open. */
    void closeSubmenu();

    /**
        Whether `screenPos` falls inside this list or any submenu open below it.

        Walks the chain, because an outside-click watcher only runs on the root: a click on a child
        list is outside the root's own bounds but must not dismiss the menu.
    */
    [[nodiscard]] bool chainContains(juce::Point<int> screenPos) const;

    /**
        Sizes `area` to hold the rows, wrapping into columns before it ever gives up height.

        `area` arrives at the width of one column and the height the caller would like. The result is
        a grid filled **row by row**: as many columns as the width and the config allow, then rows
        flowing downward, so the menu spends width before it ever spends a scrollbar.

        The height is snapped to a whole number of rows, so a scrolling menu never shows a row sliced
        in half at its bottom edge.

        `availableWidth` is the room the result may occupy: the whole window for a root list, but only
        the space beside its parent for a submenu, so a wide submenu narrows instead of covering the
        list that opened it.
    */
    void layOutColumns(juce::Rectangle<int>& area, const juce::Component& top, int availableWidth);

    /**
        Shrinks and shifts `area` so it fits inside `top`, preferring to move rather than to shrink.

        A menu that has been moved is still whole; one that has been shrunk has lost rows to a
        scrollbar. So this slides the rectangle up first and only trims what still overflows.
    */
    static void fitInside(juce::Rectangle<int>& area, const juce::Component& top);

    const MenuDropdownConfig& dropdownConfig;
    const MenuItemConfig& itemConfig;

    // Rows live in a holder inside a viewport, not directly under this component: a folder can hold
    // more presets than any window can show, and without a scroll the overflow is simply
    // unreachable. The viewport is what caps the damage; fitInside() is what caps the height.
    juce::Viewport viewport;
    juce::Component rowHolder;

    // One column's width, taken from what the caller asked for. Held because resized() has to lay
    // rows into columns of that width, and by then the requested width is gone.
    int columnWidth = 0;

    // How many columns the grid settled on. Decided while sizing, where the window's width is known,
    // and reused when laying out -- deriving it twice risks the two disagreeing by a pixel.
    int columnCount = 1;

    // Rows are held as plain Components because a list mixes two row types. Their node roles are
    // recovered from `nodes` by index rather than by asking the component what it is.
    std::vector<std::unique_ptr<juce::Component>> rows;
    std::vector<MenuNode> nodes;
    std::function<void(const juce::String&, bool)> onLeafChosen;

    // The submenu currently open below this list, if any. Recursive by construction: a submenu is
    // just another list, so depth is unbounded without any special case for it.
    std::unique_ptr<MenuListComponent> submenu;

    // Which row owns the open submenu, so clicking that row again can toggle it shut.
    int openFolderRow = -1;

    // Set on a submenu, null on a root list. Only a root watches for outside clicks -- a submenu
    // would otherwise dismiss the menu the moment the user moved onto its parent.
    MenuListComponent* parentList = nullptr;

    // The component that opened this list, kept only so an outside click can exclude it. Cleared on
    // hide() so a stale pointer can never be dereferenced while the list is closed.
    juce::Component* anchorComponent = nullptr;

    bool showing = false;
    OutsideClickWatcher outsideClickWatcher;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuListComponent)
};
