/*
  ==============================================================================

    NavigationController.h
    Created: 4 Oct 2026 5:15:25pm
    Author:  Projektor

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>

#include "Graphics/Navigation/Navigable.h"

//==============================================================================
/** One navigation stop: a navigable, or one of a host's sub-items when `subItem` is not -1. */
struct NavigationTarget
{
    Navigable* navigable = nullptr;
    int subItem = -1;

    bool operator==(const NavigationTarget&) const = default;
};

/**
    The editor's keyboard-navigation state: what is selected, whether arrows move or adjust, and
    where each level was left.

    Keys reach it from the editor's keyPressed() only after the focused component declined them, and
    only while it is enabled.
    Selection follows keyboard focus: a key move grabs focus, and focus moved by anything else
    re-seeds the selection.

    Threading: message thread only.
    Ownership & lifetime: owned by the editor; holds only SafePointers to components.
*/
class NavigationController  : private juce::FocusChangeListener
{
public:
    /** Whether arrows move the selection or adjust what is selected. */
    enum class Mode { Navigating, Adjusting };

    /** An arrow key's direction on screen. */
    enum class Direction { Left, Right, Up, Down };

    /** `root` must outlive this. */
    explicit NavigationController(Navigable& root);
    ~NavigationController() override;

    /** Handles a navigation key; returns whether it was consumed. */
    bool keyPressed(const juce::KeyPress& key);

    /** A mouse press on `originalComponent`: selects there without taking focus, straight into adjust mode on an adjustable stop while enabled and no manualInterceptor is set. */
    void mousePressed(juce::Component* originalComponent);

    /** Selects `target` in navigating mode, taking keyboard focus when `takeFocus` and the target is showing. */
    void select(NavigationTarget target, bool takeFocus);

    /** The selection as stored, whose navigable is null until something is selected. */
    [[nodiscard]] NavigationTarget getSelection() const;
    [[nodiscard]] Mode getMode() const noexcept { return mode; }
    /** Whether the ring is drawn: always while enabled, never while disabled. */
    [[nodiscard]] bool isRingVisible() const noexcept { return enabled; }

    /** Turns keyboard navigation mode on or off; off ends adjusting and makes every key pass through. */
    void setEnabled(bool shouldBeEnabled);

    /** Whether keyboard navigation mode is on; true until setEnabled() says otherwise. */
    [[nodiscard]] bool isEnabled() const noexcept { return enabled; }

    /** Whether `target` is one of the root's own children, whose ring is drawn inside it since those reach the window's edge. */
    [[nodiscard]] bool isRootChild(NavigationTarget target) const;

    /** Fired after the selection, the mode or the ring's visibility changes, and after every adjust step. */
    std::function<void()> onChanged;

    /**
        While set, Return, Space and Alt+Return on the selection call this instead of activating it, and
        Page Down never begins adjusting; returning false lets that press activate as usual.

        @param target      the selected stop's component.
        @param alternative true for Alt+Return.
    */
    std::function<bool(juce::Component& target, bool alternative)> manualInterceptor;

    /** Leaves adjust mode now, as Page Up would; does nothing while navigating. */
    void cancelAdjust();

    /** The candidate nearest `candidates[fromIndex]` in `direction`, or -1; see the .cpp for the ranking. */
    [[nodiscard]] static int pickSpatial(const std::vector<juce::Rectangle<int>>& candidates, int fromIndex,
                                         Direction direction);

    /** `target`'s bounds in its own component's local coordinates. */
    [[nodiscard]] static juce::Rectangle<int> localBoundsOf(NavigationTarget target);

    /** Scrolls every juce::Viewport above `component` to centre `localArea`, clamped to the viewed content. */
    static void revealInViewports(juce::Component& component, juce::Rectangle<int> localArea);

private:
    /** Where one level was left, so Page Down returns there. */
    struct Memory
    {
        juce::Component::SafePointer<juce::Component> level;
        juce::Component::SafePointer<juce::Component> child;
        int subItem = -1;
    };

    /** Re-seeds the selection at focus that moved inside the root's tree by anything but this controller. */
    void globalFocusChanged(juce::Component* focusedComponent) override;

    /** `level`'s stops: its sub-items first, then its children, each visible through its parents. */
    [[nodiscard]] static std::vector<NavigationTarget> targetsOf(Navigable& level);

    /** The levels from `rootToSearch` down to `target`'s parent level, or an empty vector when it is not below it. */
    [[nodiscard]] static std::vector<Navigable*> pathTo(Navigable& rootToSearch, NavigationTarget target);

    /** The root `target` lives under: this controller's root, or its outermost Level ancestor. */
    [[nodiscard]] Navigable& rootFor(NavigationTarget target) const;

    /** `target`'s parent level, or nullptr for a root. */
    [[nodiscard]] Navigable* parentLevelOf(NavigationTarget target) const;

    /** The nearest non-Transparent navigable at or above `component`, or nullptr. */
    [[nodiscard]] static Navigable* nearestNavigable(juce::Component* component);

    /** The current selection made valid: still visible, else its nearest visible navigable ancestor, else the root. */
    [[nodiscard]] NavigationTarget resolvedSelection();

    /** Selects the spatial neighbour in `direction` within the current level; returns whether it moved. */
    bool moveSpatially(Direction direction);

    /** Selects the stop `delta` places along the current level's declared order; returns whether it moved. */
    bool moveLinearly(int delta);

    /** Page Down: enters a level or host, or begins adjusting an adjustable stop; returns whether anything changed. */
    bool stepInward();

    /** Page Up: selects the parent level unless it is a root; returns whether anything changed. */
    bool stepOutward();

    /** Leaves adjust mode, telling the adjusted stop once; does nothing while navigating. */
    void endAdjust();

    /** Records `child` as where `level` was left. */
    void remember(Navigable& level, NavigationTarget child);

    /** Fires onChanged when it is wired. */
    void notifyChanged();

    Navigable& root;
    juce::Component::SafePointer<juce::Component> selected;
    int selectedSubItem = -1;
    Mode mode = Mode::Navigating;
    bool enabled = true;
    std::vector<Memory> memory;

    JUCE_DECLARE_NON_COPYABLE(NavigationController)
};
