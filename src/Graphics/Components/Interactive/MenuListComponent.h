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

        Hovering a leaf closes the open chain, so the open folder always agrees with where the
        pointer is.

        **A leaf handler may call this, or hide(), from inside its own callback**, which is what
        "switch the view, then re-ask the view what options it has" amounts to. Doing so destroys the
        row that is still executing; see dispatchLeaf() for what makes that survivable.
    */
    void setNodes(const std::vector<MenuNode>& nodes, std::function<void(const juce::String&, bool)> onLeafChosen);

    /** Ticks or clears the checkbox on this list's leaf `id` in place, keeping the list open; submenus are not searched. */
    void setLeafChecked(const juce::String& id, bool isChecked);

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
        Names the leaf whose row counts as the current selection, for this list and every submenu
        it opens afterwards.

        The list holds the id rather than a row index on purpose: an index would be wrong the moment
        the tree is rebuilt in a different order, and it means nothing in a submenu, whose rows are a
        different vector entirely. Matching by id lets one value travel down the whole chain and be
        correct in whichever list happens to contain that leaf -- or in none of them, which is the
        normal case for the lists above the one holding the selection.

        **Does not scroll anything by itself.** Scrolling happens when a list opens, so setting this
        while a menu is on screen cannot yank a list out from under the cursor.

        An empty id means nothing is selected, which is what a list opens at the top for.
    */
    void setSelectedId(juce::String id);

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

    /** Caps how many rows show before the list scrolls, below whatever the window allows; 0 removes the cap. */
    void setMaxVisibleRows(int rows);

    /** The height the list needs to show `rowCount` rows, outline included. */
    [[nodiscard]] int getHeightForRows(int rowCount) const;

    /**
        Floats this list over `anchor`'s top-level component, covering `anchorLocalArea`.

        `anchorLocalArea` is in `anchor`'s own coordinates and gets converted, so a caller works in
        the space it already thinks in. `anchor` is also excluded from outside-click dismissal,
        since whatever opened the list normally has its own click handling for the same press.

        Returns false and does nothing when `anchor` has no parent: its top-level component is then
        itself, and attaching the list to it would put the list back inside the very clipping this
        exists to escape. **A parentless anchor therefore cannot open a menu at all** -- which is
        the state a component is in during construction, and also in a headless snapshot harness.

        `anchorLocalArea`'s width is a **floor** on the column width, never the width itself: the list
        sizes its columns from its own labels, and only widens past that to keep a dropdown's list
        lined up with the trigger it hangs from. Anchoring a menu on a small icon button is supported.
    */
    bool showFor(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea);

    /**
        showFor() hung from `anchorLocalArea`'s bottom edge, so the first row starts right below the anchor instead of over it.

        Opens above the anchor instead when the rows do not fit below and do fit above.

        @returns whether the list opened; false in the same cases as showFor().
    */
    bool showBelow(juce::Component& anchor, juce::Rectangle<int> anchorLocalArea);

    /**
        Opens the list as a context menu at `localPoint` in `within`'s coordinates.

        Unlike showFor(), a press anywhere outside the list dismisses it, on `within` included, except
        on `localPoint` itself, so the press that opened it does not close it again.

        @returns whether the list opened; false in the same cases as showFor().
    */
    bool showAt(juce::Component& within, juce::Point<int> localPoint);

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
        Moves the keyboard highlight `delta` rows, stopping at either end, and scrolls it into view.

        With nothing highlighted, a step up lands on the last row and a step down on the first. Leaf
        and folder rows both paint the highlight.
    */
    void moveHighlight(int delta);

    /** Chooses the highlighted leaf as a click would, returning false and doing nothing when no leaf is highlighted. */
    bool chooseHighlighted();

    /**
        Takes keyboard focus and highlights the selected row, else the first, so the keys keyPressed()
        handles drive this list until it hides; hiding hands focus back to whatever held it here.

        Call it only after showFor() succeeded, and only for a list a key opened.
    */
    void beginKeyboardNavigation();

    /**
        Up and Down move the highlight one visual row, Left and Right within a row; Page Down, Return or
        Space open a highlighted folder or choose a highlighted leaf; Page Up closes this list (the whole
        menu at the top); Escape closes the whole menu. Tab is consumed; every other key is declined.
    */
    bool keyPressed(const juce::KeyPress& key) override;

    /** The highlighted row's index, or -1 when nothing is highlighted; setNodes() and hide() clear it. */
    [[nodiscard]] int getHighlightedIndex() const { return highlightedRow; }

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
        Measures the width one column needs for this list's own nodes, clamped by the config's min/max.

        Measured from the labels rather than taken from the anchor. An anchor is whatever the caller
        happened to open against -- an 18px icon button, in the case this exists for -- and sizing a
        menu from it made every row render as an ellipsis.

        Measured against the config's AUTHORED text height, not resolveTextHeight(): rows have no
        bounds yet when this is called, so the resolved height would be zero. The two agree whenever
        the row is tall enough for its own text, which every current menu is.

        **Allocates**, so it is called once per setNodes() rather than on every open -- laying out
        glyphs is not free, and an open/close cycle is contractually allocation-free. Call it only
        with the rows already built; it asks one for its padding.
    */
    [[nodiscard]] int measureColumnWidth() const;

    /**
        The horizontal padding one row insets its label by, or 0 for an empty list.

        Asked of a row rather than resolved from the config here, because the row owns its padding key.
    */
    [[nodiscard]] int rowPaddingWidth() const;

    /**
        The root of this list's chain -- itself, for a root list.

        Leaf dispatch goes through the root rather than through whichever list holds the clicked row,
        because a handler is free to rebuild the menu, and rebuilding destroys every list below the
        root.
    */
    [[nodiscard]] MenuListComponent& rootList() noexcept;

    /**
        Invokes the leaf callback for `id`, safely against a handler that rebuilds or hides this menu.

        @param id       The chosen leaf's id, taken BY VALUE: the row that owned the original is
                        destroyed by any handler that rebuilds the menu.
        @param keepOpen The leaf's own keep-open flag, passed through untouched.
    */
    void dispatchLeaf(juce::String id, bool keepOpen);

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

    /** Pushes highlightedRow onto every leaf row, so exactly that one paints highlighted. */
    void applyHighlightToRows();

    /**
        The row index of the selected leaf in this list's own nodes, or -1 when it holds no such row.

        -1 is the ordinary answer, not an error: with nothing selected, and in every list of the open
        chain except the one actually containing the selection. Folders are never matched -- an id
        belongs to a leaf.
    */
    [[nodiscard]] int indexOfSelectedRow() const;

    /**
        Centres the selected row in the viewport, or scrolls to the top when this list has no such
        row.

        Called on every open and derived from nothing but the current selection, so it stores no
        offset. That is the whole reason it beats remembering where the user last scrolled to: when
        the selection changed by some other route while the menu was closed -- next/prev, a preset
        load, host automation -- this opens on the row that is selected *now*, where a remembered
        offset would open on a region unrelated to it.

        Centred rather than top- or bottom-aligned so the rows either side are visible too, which
        reads as a position in the list rather than as its edge. The viewport clamps at both ends, so
        a selection near the start or end simply lands off-centre instead of leaving a gap.
    */
    void scrollToSelectedRow();

    /** The inset the outline occupies, which rows must stay clear of or they paint over it. */
    [[nodiscard]] int outlineInset() const;

    /** Closes the open submenu and everything below it. No-op when none is open. */
    void closeSubmenu();

    /** Opens the highlighted folder's submenu under keyboard navigation; false when the highlight is not a folder. */
    bool openHighlightedFolder();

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
        Shrinks and shifts `area` so it fits inside `top` on **both** axes, moving before shrinking.

        A menu that has been moved is still whole; one that has been shrunk has lost rows to a
        scrollbar. So this slides the rectangle inward first and only trims what still overflows.

        The last line of defence, not the placement rule: placeAgainstAnchor() is what decides where a
        list belongs, and this only guarantees the result is on screen for the case where neither
        alignment fits. A list it has had to move no longer lines up with anything.
    */
    static void fitInside(juce::Rectangle<int>& area, const juce::Component& top);

    /**
        Places `area` horizontally against `anchorArea`, both in `top`'s coordinate space.

        Left-aligned with the anchor by default, which is what keeps a dropdown's list lined up with
        the trigger it hangs from. Right-aligned -- the list's right edge on the anchor's right edge,
        growing leftward -- when left-alignment would run past `top`'s right edge.

        An EDGE is chosen rather than a free position, so the list still reads as belonging to the
        thing that opened it. Either edge does that; a list slid to an arbitrary X does not.

        Returns true when it aligned rightward, which is the direction the whole chain below it then
        inherits. Does not clamp: fitInside() is what guarantees the result is on screen.

        @param area       Sized already -- its width is read, and only its X is written.
        @param anchorArea The anchor's rectangle in `top`'s space, not in the anchor's own.
        @param top        The component the list floats over, whose width is the room available.
    */
    static bool placeAgainstAnchor(juce::Rectangle<int>& area, juce::Rectangle<int> anchorArea,
                                   const juce::Component& top);

    const MenuDropdownConfig& dropdownConfig;
    const MenuItemConfig& itemConfig;

    // Rows live in a holder inside a viewport, not directly under this component: a folder can hold
    // more presets than any window can show, and without a scroll the overflow is simply
    // unreachable. The viewport is what caps the damage; fitInside() is what caps the height.
    juce::Viewport viewport;
    juce::Component rowHolder;

    // One column's width, as settled by showFor() or by the parent that opened this submenu. Held
    // because resized() has to lay rows into columns of that width, and by then it is gone.
    int columnWidth = 0;

    // What this list's own labels measure, from the last setNodes(). Cached rather than measured on
    // demand because measuring lays out glyphs, and an open/close cycle must allocate nothing.
    int measuredColumn = 0;

    // How many columns the grid settled on. Decided while sizing, where the window's width is known,
    // and reused when laying out -- deriving it twice risks the two disagreeing by a pixel.
    int columnCount = 1;

    // The owner's cap on visible rows, or 0 for none.
    int maxVisibleRows = 0;

    // Rows are held as plain Components because a list mixes two row types. Their node roles are
    // recovered from `nodes` by index rather than by asking the component what it is.
    std::vector<std::unique_ptr<juce::Component>> rows;
    std::vector<MenuNode> nodes;
    std::function<void(const juce::String&, bool)> onLeafChosen;

    // The selected leaf's id, pushed in from whatever owns the selection -- this list does not track
    // selection itself, and never changes this in response to a click. Copied into each submenu as
    // it opens, so the whole chain agrees without any of them consulting an owner.
    juce::String selectedId;

    // The submenu currently open below this list, if any. Recursive by construction: a submenu is
    // just another list, so depth is unbounded without any special case for it.
    std::unique_ptr<MenuListComponent> submenu;

    // Which row owns the open submenu, so clicking that row again can toggle it shut.
    int openFolderRow = -1;

    // The row the arrow keys have reached, or -1.
    int highlightedRow = -1;

    // Set on a submenu, null on a root list. Only a root watches for outside clicks -- a submenu
    // would otherwise dismiss the menu the moment the user moved onto its parent.
    MenuListComponent* parentList = nullptr;

    // Which way this list opened, and therefore which way every list below it opens. Inherited
    // rather than re-decided per level: a submenu that flipped left has the whole window to ITS
    // right, so deciding from room alone sends the next level back across the list that opened it.
    bool openedLeftward = false;

    // The component that opened this list, kept only so an outside click can exclude it. Cleared on
    // hide() so a stale pointer can never be dereferenced while the list is closed.
    juce::Component* anchorComponent = nullptr;

    // Set by showAt(): the one screen pixel a press may land on without dismissing, in place of the whole anchor.
    std::optional<juce::Rectangle<int>> contextPointOnScreen;

    bool showing = false;

    // What held focus when beginKeyboardNavigation() took it; null for a list the mouse opened.
    juce::Component::SafePointer<juce::Component> focusToRestore;

    OutsideClickWatcher outsideClickWatcher;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenuListComponent)
};
