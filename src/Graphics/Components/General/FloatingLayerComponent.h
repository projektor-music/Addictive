/*
  ==============================================================================

    FloatingLayerComponent.h
    Created: 5 Sep 2026
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

#include "Graphics/Components/General/FloatingWindowComponent.h"
#include "Graphics/Components/Window/OsWindowComponent.h"

#include <functional>
#include <memory>
#include <vector>

//==============================================================================
/**
    The overlay every floating window lives in: a transparent child covering the whole editor.

    **One owner, not many.** A window could parent itself to whatever component opened it; it does
    not, and that is the point. Z-order, cascade placement and bounds clamping are each answerable in
    exactly one place only if one object holds them all -- and a window parented to its opener would
    die whenever that opener was rebuilt, which is a live hazard here: an insert slot rebuilds its
    whole face every time its occupant changes.

    **Mouse transparency is the first thing to get right.** The layer covers the entire editor, so
    where there is no window it must let clicks through -- `setInterceptsMouseClicks(false, true)`,
    false for itself and true for its children. Getting this wrong makes the whole plugin
    unclickable, which is also the easiest thing about it to test.

    **A window is opened on behalf of an OWNER, and dies with it.** Any window whose owner has been
    destroyed, or is no longer showing, is closed by closeWindowsWithHiddenOwner(). That is how a
    floating editor disappears when its tab does: the four tabs are panels toggled with setVisible(),
    so a slot inside a hidden one stops showing. **Nothing here names a tab** -- the same rule covers
    an owner that went away for any other reason, which a tab tag would not.

    A hidden owner's window is CLOSED rather than hidden, because the developer settled that it does
    not come back on returning to the tab. An invisible window that can never be shown again is a
    leaked component and somewhere for keyboard focus to disappear into.

    **Geometry is session state.** Nothing here is written to a preset: a preset that rearranged the
    user's windows would be a surprise, and the patcher's pan/zoom already draws the same line.

    Message thread only, like every component.
*/
class FloatingLayerComponent  : public juce::Component,
                                private juce::AsyncUpdater
{
public:
    /**
        Identifies one open window for as long as it is open.

        A plain counter rather than a pointer, so a caller may hold one after the window is gone and
        every method here answers benignly instead of dereferencing it. Ids are never reused.
    */
    using WindowId = int;

    /** The id no window ever has, returned when an open is refused. */
    static constexpr WindowId invalidWindowId = 0;

    /** Covers its parent and lets clicks through wherever it has no window. */
    FloatingLayerComponent();

    ~FloatingLayerComponent() override;

    void resized() override;

    /** Re-clamps a window that has just been dragged, so its title bar stays reachable. */
    void childBoundsChanged(juce::Component* child) override;

    /**
        Asks for a window to be closed once the current callback has finished.

        **Deferred on purpose.** The request comes from the window's own close button, so closing
        synchronously would destroy the button while its click is still on the stack -- along with
        the trailing repaint the base class runs after the handler. That is the exact shape of the
        plugin's only crash bug, found in the 2026-09-03 menu round.

        A test may force the pending closes through with handleUpdateNowIfNeeded().

        @param id the window to close.
    */
    void requestClose(WindowId id);

    /**
        Runs any close requestClose() has queued, without waiting for the message loop.

        Exposed because the deferral is part of the contract rather than an internal detail: a caller
        that has just asked for a close and needs the window gone -- a test, or anything tearing an
        editor down deterministically -- would otherwise have to pump the message loop to observe it.
    */
    using juce::AsyncUpdater::handleUpdateNowIfNeeded;

    /**
        Opens `content` in a new window titled `title`, on behalf of `owner`.

        The layer takes ownership of `content`, which is what lets a caller open an editor and then
        stop caring about it. The first window is centred and each one after it is offset by the
        cascade step, wrapping back toward the centre rather than marching off the edge. A content
        that already has a size opens at that size; one without opens at the config's default.

        @param content the component the window hosts. Must not be null.
        @param title   what the window's header draws.
        @param owner    the component this window belongs to. When it is destroyed or stops showing,
                        the window is closed. May be null for a window that outlives everything.
        @param onClosed called once when this window is closed by close(), a queued requestClose() or
                        closeWindowsWithHiddenOwner(); never by closeAll() or the layer's destruction.
        @returns        the new window's id, or invalidWindowId if `content` was null.
    */
    WindowId open(std::unique_ptr<juce::Component> content, const juce::String& title,
                  juce::Component* owner, std::function<void()> onClosed = {});

    /**
        Closes one window and destroys its content.

        Safe for an id that is already gone, which is the normal case rather than an error: a caller
        holding an id has no way to know the user did not close the window first.

        @param id the window to close.
    */
    void close(WindowId id);

    /** Closes every open window. */
    void closeAll();

    /** Queues detaching `id` until the current callback has finished, for requestClose()'s reason. */
    void requestDetach(WindowId id);

    /** Queues attaching `id` until the current callback has finished. */
    void requestAttach(WindowId id);

    /** Moves `id`'s content into its own OS window at the content's current size, keeping the id; does nothing for an id that is gone or detached. */
    void detach(WindowId id);

    /** Moves detached `id`'s content back into a floating window at the next cascade position; does nothing unless `id` is detached. */
    void attach(WindowId id);

    /** Whether `id` is open, floating or detached. */
    [[nodiscard]] bool isOpen(WindowId id) const;

    /** Whether `id` is in its own OS window. */
    [[nodiscard]] bool isDetached(WindowId id) const;

    /** The content `id` hosts, floating or detached, or nullptr. */
    [[nodiscard]] juce::Component* getContent(WindowId id) const;

    /** Calls `callback` with the new state after `id` is detached or attached; replaces any earlier one. */
    void setDetachedChangedCallback(WindowId id, std::function<void(bool detached)> callback);

    /** Re-lays out every detached window's tree, which the editor's own relayout cannot reach. */
    void relayoutDetachedWindows();

    /**
        Closes every window whose owner has been destroyed or is no longer visible; a detached window only when its owner is destroyed.

        Called by the editor after anything that could hide an owner -- a tab switch, today. Not a
        timer: polling for this would be work done constantly to catch an event the editor already
        knows about.
    */
    void closeWindowsWithHiddenOwner();

    /**
        Whether `component` and every parent above it are visible.

        **Not `juce::Component::isShowing()`**, which is the obvious call and is wrong here: it walks
        to the top of the hierarchy and then requires a window PEER, so it answers false for every
        component in a headless render -- which would close every open window during a screenshot
        pass or a unit test. What this needs to know is whether the owner is on a tab that is
        currently shown, and that is a visibility question about the chain, not about a peer.

        @param component the component to test. Null is not visible.
    */
    [[nodiscard]] static bool isVisibleThroughParents(const juce::Component* component) noexcept;

    /**
        Brings one window to the front of the layer's own child order.

        @param id the window to raise. An id that is already gone does nothing.
    */
    void bringToFront(WindowId id);

    /**
        Gives one window keyboard focus, so keyboard navigation selects it.

        @param id the window to focus. An id that is already gone does nothing.
        @returns  whether the window exists.
    */
    bool focusWindow(WindowId id);

    /**
        Moves keyboard focus into the frontmost window, or out of one if a window already has it.

        One shortcut both ways rather than two, so there is one thing to learn and no state to get
        wrong: pressing it with focus outside goes in, pressing it again comes back out.

        @returns true if focus moved, false if there was nothing to move it to.
    */
    bool toggleWindowFocus();

    /** Whether any open window currently holds keyboard focus. */
    [[nodiscard]] bool aWindowHasFocus() const;

    /** How many windows are open. */
    [[nodiscard]] int getWindowCount() const noexcept { return (int) windows.size(); }

    /**
        The floating window with `id`, or nullptr when it is gone or detached.

        @param id the window to find.
    */
    [[nodiscard]] FloatingWindowComponent* getWindow(WindowId id) const;

    /**
        The first open window opened on behalf of `owner`, or invalidWindowId.

        What lets a pop-out button raise the editor it already opened instead of spawning a second
        one.

        @param owner the component to look for. Null matches nothing.
    */
    [[nodiscard]] WindowId findWindowForOwner(const juce::Component* owner) const;

    /**
        Where the `index`th window in a cascade is placed, given the layer and window sizes.

        Pure and static so the placement rule can be checked as arithmetic at every index and every
        editor size, rather than sampled at whatever size a component happened to be given -- the
        same split the strip's slot arithmetic already makes.

        The first window is centred; each one after it is offset down and right by `step`, wrapping
        back to the centre once the offset would push its title bar past the layer's bottom-right.
        Wrapping rather than clamping, so a long series of opens keeps producing distinguishable
        positions instead of stacking every window after the fourth in one corner.

        @param layerSize  the layer's own size.
        @param windowSize the window's size.
        @param index      how many windows were already open when this one was opened.
        @param step       the cascade offset, in pixels, applied on both axes.
    */
    [[nodiscard]] static juce::Point<int> cascadePosition(juce::Rectangle<int> layerSize,
                                                          juce::Rectangle<int> windowSize,
                                                          int index, int step) noexcept;

    /**
        `bounds` moved the least distance that keeps `titleBarHeight` of its top inside `layerSize`.

        Pure and static for the same reason cascadePosition() is, and clamping the TITLE BAR rather
        than the whole frame: a window larger than the editor would be unmovable if the whole frame
        had to fit, and clamping nothing would let a user lose a window off-screen with no way back.
        The title bar is the part that has to stay reachable, because it is the part you drag.

        @param bounds         the window's current bounds.
        @param layerSize      the layer's own size.
        @param titleBarHeight how much of the window's top must remain visible.
    */
    [[nodiscard]] static juce::Rectangle<int> clampToLayer(juce::Rectangle<int> bounds,
                                                           juce::Rectangle<int> layerSize,
                                                           int titleBarHeight) noexcept;

private:
    /** One open window: the component, its id, and who it belongs to. */
    struct Entry
    {
        WindowId id = invalidWindowId;
        std::unique_ptr<FloatingWindowComponent> window;

        // What the window was opened with, for re-hosting it.
        juce::String title;

        // Set while detached, when `window` is null.
        std::unique_ptr<OsWindowComponent> osWindow;

        std::function<void(bool detached)> onDetachedChanged;

        // A SafePointer rather than a raw one: an owner may be destroyed while its window is open,
        // and that is exactly the case the layer has to notice rather than crash on.
        juce::Component::SafePointer<juce::Component> owner;

        // Whether an owner was given at all. A SafePointer cannot tell "never set" from "set and
        // since deleted", and the two mean opposite things here: the first is a window that belongs
        // to nothing and outlives everything, the second is an orphan to close.
        bool hasOwner = false;

        // Called after the entry is erased by close() or closeWindowsWithHiddenOwner().
        std::function<void()> onClosed;
    };

    /** Runs the queued closes, then the queued detaches, then the queued attaches. */
    void handleAsyncUpdate() override;

    /** Sets the window's close, raise and detach callbacks to act on `id`. */
    void wireWindow(FloatingWindowComponent& window, WindowId id);

    /** The index into `windows` of the entry with `id`, or -1. */
    [[nodiscard]] int indexOf(WindowId id) const;

    std::vector<Entry> windows;

    // Ids waiting for handleAsyncUpdate(). Ids rather than pointers, so an entry closed by some
    // other path before the flush is simply not found rather than dangling.
    std::vector<WindowId> pendingCloses;

    std::vector<WindowId> pendingDetaches, pendingAttaches;

    // Guards the re-clamp in childBoundsChanged() against its own setBounds(). The clamp is
    // idempotent, so this only saves a wasted second pass -- but the recursion is real.
    bool clamping = false;

    // Never reused, so an id held past its window's life can only ever miss.
    WindowId nextId = invalidWindowId + 1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FloatingLayerComponent)
};
