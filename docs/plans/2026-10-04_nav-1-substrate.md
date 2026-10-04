# Keyboard navigation 1 — The substrate

The first of six sequenced plans building the §10 keyboard-navigation grammar across the whole editor: the `Navigable` contract, the controller, the two-state ring, and the editor's four root regions, proven end-to-end on buttons.

## Status

- FINISHED 2026-10-04; all seven chapters committed.
- Order: **nav-1-substrate** → nav-2-parameters → nav-3-menus → nav-4-surfaces → nav-5-graphs → nav-6-accessibility-and-help.
- Next: nav-2-parameters.
- Drift: the suite is named `Navigation`, so its filter is `--filter Navigation`; the editor's constructor re-runs resized() so the regions and overlay get bounds.

## Decisions

Settled in the 2026-10-04 grilling session; the developer's choices are marked (D), the rest were decided as one-sided.

- (D) Scope is the whole editor: tab row, preset browser, generator, dock, keyboard strip, menus, popups, floating windows.
- (D) Arrows pick the nearest element on screen in the pressed direction, from bounds.
- (D) An arrow with nothing in its direction does nothing; arrows never leave the current level.
- (D) Page Down into a level selects the child last selected there, else the first in declared order.
- (D) The root level is four regions: plugin header, tab content, modulation dock, keyboard strip.
- (D) A button is a leaf that Enter or Space presses; it is never stepped into.
- (D) The ring is drawn by one overlay: `Color_1` while navigating, a new dark-blue `Color_2` (thicker) while adjusting.
- (D) A mouse press seeds the selection silently; the ring shows on the next navigation key and hides on the next mouse press.
- (D) The unit-test cap rises from 51 to 52 for `NavigationTests`.
- Selection is real JUCE keyboard focus, so "whoever has focus handles keys" holds and a text field keeps its arrows.
- Unconsumed navigation keys bubble to the editor's `keyPressed`, which hands them to the controller; nothing routes keys to anyone else.
- Tab and Shift+Tab walk the current level in declared order and stop at its ends.
- Alt+Enter performs a component's right-click action; Escape leaves adjust mode only.
- A level is a bordered panel or card; the groups inside one are flattened into it.
- Declared order defaults to child order; a component overrides `getNavigationChildren()` only where that is wrong.
- A target outside the editor's tree (a floating window, a popup) takes its outermost `Level` ancestor as its root.

## Files to be touched

| File | Change |
|---|---|
| `src/Graphics/Navigation/Navigable.h` / `.cpp` | New: the contract every navigable component implements |
| `src/Graphics/Navigation/NavigationController.h` / `.cpp` | New: selection, mode, memory, key handling, spatial pick |
| `src/Graphics/Navigation/NavigationOverlayComponent.h` / `.cpp` | New: the two-state ring |
| `src/Graphics/Navigation/NavigationRegionComponent.h` / `.cpp` | New: a transparent level grouping components that share no parent |
| `src/Tests/UnitTests/NavigationTests.cpp` | New: the controller's state machine and spatial pick |
| `src/Graphics/Components/BaseComponent.h` / `.cpp` | Derives `Navigable`; `setNavigationRole()` |
| `src/Graphics/Components/BaseInteractiveComponent.h` / `.cpp` | `performClick()` |
| `src/Graphics/Components/Interactive/ButtonTextComponent.h` / `.cpp` | Leaf; `activate()` |
| `src/Graphics/Components/Interactive/ButtonIconComponent.h` / `.cpp` | Leaf; `activate()` |
| `src/Graphics/Components/General/PanelComponent.h` / `.cpp` | `setNavigationLevel()` |
| `src/Core/Managers/ColorManager.h` / `.cpp` | `Color_2` |
| `res/Skins/Default.json` | `Color_2` |
| `src/Core/Util/Constants.h` | Ring constants |
| `src/PluginEditor.h` / `.cpp` | Root `Navigable`, two regions, controller, overlay, key and mouse wiring |
| `docs/conventions.md` | Test cap; the stale "no keyboard route" bullet |
| `docs/glossary.md` | Navigation level, adjust mode |
| `docs/structure.md` | `Graphics/Navigation/`, `NavigationTests` |
| `docs/human-documentation/src/` | New docs for the four new files; `BaseComponent.md`, `BaseInteractiveComponent.md`, `ButtonTextComponent.md`, `ButtonIconComponent.md`, `PanelComponent.md`, `PluginEditor.md` |

## 1. Tests first

Not testable beyond this chapter's own suite; the suite is written before the code it verifies (testing rule 5).

- [x] Raise the cap in `docs/conventions.md` → "Testing" rule 5: append `It was raised to 52 on 2026-10-04 for the keyboard-navigation controller's \`NavigationTests\`.`
- [x] Create `src/Tests/UnitTests/NavigationTests.cpp`, category `"Graphics"`, `static NavigationTests navigationTests;`, category rule 1 "state-machine transitions".
- [x] Its fixture is a `TestNode : juce::Component, Navigable` with a settable `Role`, `canAdjust`, a sub-item rectangle list, and counters for `adjust`, `adjustNavigationSubItem`, `activate`, `activateAlternative` and `navigationAdjustEnded`; every node is `setVisible(true)` and bounds are set explicitly.
- [x] Cases, each one `beginTest`:
  - `pickSpatial` picks the right-hand neighbour in a row of three.
  - `pickSpatial` prefers a candidate overlapping the cross axis over a nearer diagonal one.
  - `pickSpatial` returns -1 with nothing in the pressed direction.
  - `pickSpatial` breaks an exact tie by the lower index.
  - Right moves among a level's children; Right at the last child consumes the key and keeps the selection.
  - Page Down on a level selects its first child; Page Up selects the level; Page Down again selects the child last selected.
  - Page Up at a child of the root consumes the key and keeps the selection.
  - Page Down on an adjustable leaf enters adjust mode; Up calls `adjust(0, 1, false)`; Ctrl+Up calls `adjust(0, 1, true)`; Page Up returns to navigating and calls `navigationAdjustEnded()` once.
  - Escape leaves adjust mode and is not consumed while navigating.
  - Page Down on a non-adjustable leaf consumes the key and stays navigating.
  - Tab walks declared order and stops at the last child; Shift+Tab walks back.
  - A hidden child is skipped by arrows and Tab.
  - A `Transparent` navigable's children are collected into its parent's level.
  - Page Down on a host with sub-items selects sub-item 0; Right moves to the spatial neighbour sub-item; Page Down then Right calls `adjustNavigationSubItem(index, 1, 0, false)`.
  - Enter calls `activate()`; Alt+Enter calls `activateAlternative()`; `Navigable::isKeyboardActivationInProgress()` is true inside both and false after.
  - A key with nothing selected seeds the selection to the root.
- [x] Do not run the suite yet; it cannot compile until chapter 2.

## 2. The `Navigable` contract

The mixin every navigable component implements, shaped like `ParameterEditable` because the slider family cannot share `BaseComponent`'s branch.

- [x] `python scripts/new_file.py --name Navigable --type cpp --dest src/Graphics/Navigation`, then replace the header body with:

```cpp
#pragma once

#include <JuceHeader.h>
#include <vector>

/**
    The contract a component implements to take part in keyboard navigation.

    Not a juce::Component: the slider family derives juce::Slider and cannot share BaseComponent's
    branch, the same constraint LayoutParticipant and ParameterEditable are shaped around.

    Threading: message thread only.
*/
class Navigable
{
public:
    /** What a component is to navigation. */
    enum class Role
    {
        Transparent,    // Not a stop; its navigable descendants belong to the enclosing level
        Level,          // A container stepped into with Page Down and out of with Page Up
        Leaf            // A stop with no children: a button, a parameter, a menu opener
    };

    virtual ~Navigable();

    /** This navigable as a component; every implementer returns `*this`. */
    [[nodiscard]] virtual juce::Component& asNavigableComponent() = 0;

    [[nodiscard]] virtual Role getNavigationRole() const = 0;

    /** A level's children in declared order; the default collects the nearest navigable descendants in child order. */
    [[nodiscard]] virtual std::vector<Navigable*> getNavigationChildren();

    /** How many painted, non-component stops a level holds before its children; graphs answer their handles. */
    [[nodiscard]] virtual int getNavigationSubItemCount() const { return 0; }

    /** Sub-item `index`'s bounds in this component's local coordinates. */
    [[nodiscard]] virtual juce::Rectangle<int> getNavigationSubItemBounds(int index) const;

    /** Moves sub-item `index` by one step on each axis (`dy` positive is up); returns whether anything moved. */
    virtual bool adjustNavigationSubItem(int index, int dx, int dy, bool fine);

    /** The sub-item the last mouse press grabbed, or -1. */
    [[nodiscard]] virtual int getLastInteractedSubItem() const { return -1; }

    /** Whether Page Down on this leaf enters adjust mode. */
    [[nodiscard]] virtual bool canAdjust() const { return false; }

    /** One adjust step on each axis (`dy` positive is up); returns whether the value moved. */
    virtual bool adjust(int dx, int dy, bool fine);

    /** One modulation-depth step, the Shift+arrow counterpart of adjust(); returns whether the key was consumed. */
    virtual bool adjustModulation(int steps, bool fine);

    /** Called once when adjust mode on this leaf ends, however it ends. */
    virtual void navigationAdjustEnded() {}

    /** Enter or Space: what a left click does; returns whether anything happened. */
    virtual bool activate();

    /** Alt+Enter: what a right click does; returns whether anything happened. */
    virtual bool activateAlternative();

    /** Every navigable stop under `root` that is not Transparent, in child order, skipping hidden children. */
    [[nodiscard]] static std::vector<Navigable*> collectNavigables(juce::Component& root);

    /** `component` resolved to stops: itself when it is a Level or Leaf, else its collected descendants. */
    static void appendResolved(juce::Component& component, std::vector<Navigable*>& out);

    /** True only while the controller is inside activate() or activateAlternative(), so an opener can tell a key from a click. */
    [[nodiscard]] static bool isKeyboardActivationInProgress() noexcept;

    /** Marks a keyboard activation for its lifetime; used by NavigationController only. */
    class ScopedKeyboardActivation
    {
    public:
        ScopedKeyboardActivation() noexcept;
        ~ScopedKeyboardActivation() noexcept;

        JUCE_DECLARE_NON_COPYABLE(ScopedKeyboardActivation)
    };
};
```

- [x] In `Navigable.cpp`: an anonymous-namespace `bool keyboardActivation = false;`; the constructor of `ScopedKeyboardActivation` sets it true and the destructor false; defaults return `{}`/`false`; `getNavigationChildren()` returns `collectNavigables(asNavigableComponent())`.
- [x] `appendResolved`: if `dynamic_cast<Navigable*>(&component)` is non-null and its role is not `Transparent`, push it; otherwise recurse with `collectNavigables(component)` appended.
- [x] `collectNavigables`: for each child of `root` in `getChildren()` order, skip it unless `isVisible()`, else `appendResolved(*child, out)`.

## 3. The controller

Selection, mode, per-level memory and every key the grammar defines, with the pure spatial pick public so it can be asserted.

- [x] `python scripts/new_file.py --name NavigationController --type cpp --dest src/Graphics/Navigation`, header:

```cpp
#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>

#include "Graphics/Navigation/Navigable.h"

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

    Keys reach it from the editor's keyPressed() only after the focused component declined them.
    Selection follows keyboard focus: a key move grabs focus, and focus moved by anything else
    re-seeds the selection.

    Threading: message thread only.
    Ownership & lifetime: owned by the editor; holds only SafePointers to components.
*/
class NavigationController  : private juce::FocusChangeListener
{
public:
    enum class Mode { Navigating, Adjusting };
    enum class Direction { Left, Right, Up, Down };

    /** `root` must outlive this. */
    explicit NavigationController(Navigable& root);
    ~NavigationController() override;

    /** Handles a navigation key; returns whether it was consumed. */
    bool keyPressed(const juce::KeyPress& key);

    /** A mouse press on `originalComponent`: hides the ring and re-seeds the selection there without taking focus. */
    void mousePressed(juce::Component* originalComponent);

    /** Selects `target` in navigating mode, taking keyboard focus when `takeFocus` and the target is showing. */
    void select(NavigationTarget target, bool takeFocus);

    [[nodiscard]] NavigationTarget getSelection() const;
    [[nodiscard]] Mode getMode() const noexcept { return mode; }
    [[nodiscard]] bool isRingVisible() const noexcept { return ringVisible; }

    /** Fired after the selection, the mode or the ring's visibility changes. */
    std::function<void()> onChanged;

    /** The candidate nearest `candidates[fromIndex]` in `direction`, or -1; see the .cpp for the ranking. */
    [[nodiscard]] static int pickSpatial(const std::vector<juce::Rectangle<int>>& candidates, int fromIndex,
                                         Direction direction);

    /** `target`'s bounds in its own component's local coordinates. */
    [[nodiscard]] static juce::Rectangle<int> localBoundsOf(NavigationTarget target);

    /** Scrolls every juce::Viewport above `component` just enough to show `localArea`. */
    static void revealInViewports(juce::Component& component, juce::Rectangle<int> localArea);

private:
    struct Memory
    {
        juce::Component::SafePointer<juce::Component> level;
        juce::Component::SafePointer<juce::Component> child;
        int subItem = -1;
    };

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

    bool moveSpatially(Direction direction);
    bool moveLinearly(int delta);
    bool stepInward();
    bool stepOutward();
    void endAdjust();
    void remember(Navigable& level, NavigationTarget child);
    void notifyChanged();

    Navigable& root;
    juce::Component::SafePointer<juce::Component> selected;
    int selectedSubItem = -1;
    Mode mode = Mode::Navigating;
    bool ringVisible = false;
    std::vector<Memory> memory;

    JUCE_DECLARE_NON_COPYABLE(NavigationController)
};
```

- [x] Constructor: `juce::Desktop::getInstance().addFocusChangeListener(this)`; destructor removes it.
- [x] `pickSpatial` ranks each other candidate eligible when its centre lies strictly beyond the origin's centre in `direction`, by, lowest first: (1) 0 if it overlaps the origin on the cross axis by at least one pixel else 1; (2) leading-edge gap clamped at 0, plus twice the cross-axis gap; (3) the absolute cross-axis centre difference; (4) its index.
- [x] `localBoundsOf`: the host's `getNavigationSubItemBounds(subItem)` for a sub-item, else the component's `getLocalBounds()`.
- [x] `targetsOf`: sub-items `0..count-1` of `level`, then `level.getNavigationChildren()`, keeping a child only if it and every parent up to (not including) `level`'s component, or up to the top when `level`'s component is not an ancestor, are `isVisible()`.
- [x] `pathTo`: depth-first over `targetsOf`, recursing only into children whose role is `Level`; returns the chain of levels whose last element directly lists `target`.
- [x] `rootFor`: `root` when `pathTo(root, target)` is non-empty or `target` is the root; otherwise walk `getParentComponent()` up from the target's component and return the outermost `Level` navigable met that is not `root`, or `root` when none.
- [x] `resolvedSelection`: `{ root, -1 }` when `selected` is null; when the selected component is no longer visible through its parents, walk up to the nearest visible non-`Transparent` navigable and select it without taking focus; clamp `selectedSubItem` below the host's current count.
- [x] `select`: when the new target differs, call `endAdjust()` first; store it; `remember(*parentLevelOf(target), target)` when a parent exists; when `takeFocus` and the component `isShowing()`, call `grabKeyboardFocus()` and `revealInViewports(component, localBoundsOf(target))`; `notifyChanged()`.
- [x] `keyPressed` returns false unless the key is one of: the four arrows, Page Up, Page Down, Tab, Return, Space, Escape; Escape is consumed only in adjust mode; Alt held with an arrow returns false.
- [x] Every other consumed key first sets `ringVisible = true` and calls `notifyChanged()` if it changed, then:
  - Adjust mode, arrow: `dx`/`dy` from the arrow (`dy` +1 for Up); Shift held calls `adjustModulation(dx + dy, ctrl)`; a sub-item calls the host's `adjustNavigationSubItem`; otherwise `adjust(dx, dy, ctrl)`; consumed either way.
  - Adjust mode, Page Up or Escape: `endAdjust()`.
  - Adjust mode, Tab: `endAdjust()` then the Tab move below.
  - Navigating, arrow: `moveSpatially` among `targetsOf(*parentLevelOf(sel))` using bounds converted into the parent level's component by `getLocalArea`; at the root or with -1 nothing moves; consumed.
  - Tab / Shift+Tab: `moveLinearly(±1)` in the same list, stopping at the ends.
  - Page Down: a `Level` (or a host with sub-items) selects its remembered target if still in `targetsOf`, else the first, else nothing; a sub-item or a leaf with `canAdjust()` sets `mode = Adjusting`; anything else does nothing.
  - Page Up: selects the parent level unless the parent is the root of `rootFor(sel)`.
  - Return or Space: inside a `ScopedKeyboardActivation`, `activateAlternative()` when Alt is held with Return, else `activate()`.
- [x] `endAdjust`: if adjusting, set navigating and call the leaf's `navigationAdjustEnded()` once.
- [x] `mousePressed`: set `ringVisible = false`; resolve `nearestNavigable(originalComponent)`; when found, `select({ it, it->getLastInteractedSubItem() }, false)`, which also ends adjust mode; `notifyChanged()`.
- [x] `globalFocusChanged`: ignore null and the already-selected component; otherwise when `nearestNavigable(focused)` exists and is a different component, `select({ it, it->getLastInteractedSubItem() }, false)`.
- [x] `revealInViewports`: for each `juce::Viewport` ancestor with a viewed component, convert `localArea` into the viewed component, and move `setViewPosition` by the least amount that brings it inside `getViewArea()`.
- [x] Run `python scripts/run_unit_tests.py --filter Navigation` and make every case pass.
- [x] Commit `feat(navigation): the Navigable contract and the navigation controller`; tick; update Status.

## 4. Roles on the shared bases

Gives every widget a role by inheritance, which is the cheap addition `BaseComponent`'s own header promised.

- [x] `BaseComponent` derives `public Navigable` after `LayoutParticipant`, and gains:

```cpp
    /** This component as a navigable. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }

    /** Transparent until a subclass says otherwise. */
    [[nodiscard]] Role getNavigationRole() const override { return navigationRole; }

protected:
    /** Sets this component's role; any role but Transparent also makes it want keyboard focus. */
    void setNavigationRole(Role role);

private:
    Role navigationRole = Role::Transparent;
```

- [x] `setNavigationRole` stores the role and calls `setWantsKeyboardFocus(role != Role::Transparent)`.
- [x] Replace `BaseComponent`'s "Keyboard-focus and accessibility identification are designed but deliberately absent" paragraph with: `Every widget is a Navigable, Transparent by default; a subclass that is a stop calls setNavigationRole(), which also makes it want keyboard focus.`
- [x] `BaseInteractiveComponent` gains public `void performClick();`, documented `Runs exactly what a completed mouse click runs: clicked(), then onClick, surviving a handler that destroys this.`; `mouseUp` keeps `pressed = false;` and then calls `performClick()`, which holds the existing SafePointer, `clicked()`, copied-`onClick` and `repaint()` body unchanged.
- [x] `ButtonTextComponent` and `ButtonIconComponent`: constructor calls `setNavigationRole(Role::Leaf)`; add `bool activate() override { performClick(); return true; }` with the doc `Presses the button exactly as a click does.`
- [x] `PanelComponent` gains public `void setNavigationLevel(bool isLevel) { setNavigationRole(isLevel ? Role::Level : Role::Transparent); }`, documented `Makes this panel a navigation level; a panel is Transparent until told.`
- [x] Commit `feat(navigation): roles on the component bases, and buttons press on Enter`; tick; update Status.

## 5. The ring

One overlay draws the selection, so no widget carries focus paint code.

- [x] Add `Color_2` after `Color_1` in `ColorManager::Type`, `{ Color_2, juce::Colour(0xFF1E50A0) }` after `Color_1` in the constructor's palette, and `"Color_2": "1E50A0"` after `Color_1` in `res/Skins/Default.json`.
- [x] Add to `Constants`, after `buttonHoverDim`:

```cpp
    /** Stroke width of the navigation ring while arrows move the selection. */
    static constexpr float navigationRingWidth = 1.5f;

    /** Stroke width of the navigation ring while arrows adjust a value, thicker so the two modes differ by shape as well as colour. */
    static constexpr float navigationRingAdjustWidth = 2.5f;

    /** Pixels between a selected element's bounds and its ring. */
    static constexpr int navigationRingGap = 2;

    /** Corner radius of the navigation ring. */
    static constexpr float navigationRingCornerRadius = 3.0f;
```

- [x] `python scripts/new_file.py --name NavigationOverlayComponent --type cpp --dest src/Graphics/Navigation`, header:

```cpp
#pragma once

#include <JuceHeader.h>
#include <memory>

#include "Graphics/Navigation/NavigationController.h"

/**
    Draws the navigation ring over the whole editor: Color_1 while navigating, Color_2 and thicker
    while adjusting, nothing while the ring is hidden or the target is not showing.

    Mouse-transparent everywhere. Must be the editor's frontmost child.
    Threading: message thread only.
*/
class NavigationOverlayComponent  : public juce::Component
{
public:
    /** `controller` must outlive this; this takes over its onChanged. */
    explicit NavigationOverlayComponent(NavigationController& controller);
    ~NavigationOverlayComponent() override;

    void paint(juce::Graphics& g) override;

private:
    /** Re-reads the selection, re-targets the movement watcher, and repaints. */
    void refresh();

    /** Repaints whenever the target or any ancestor moves, so a scrolled viewport carries the ring. */
    class TargetWatcher  : public juce::ComponentMovementWatcher
    {
    public:
        TargetWatcher(juce::Component& target, NavigationOverlayComponent& owner);
        void componentMovedOrResized(bool wasMoved, bool wasResized) override;
        void componentPeerChanged() override {}
        void componentVisibilityChanged() override;
    private:
        NavigationOverlayComponent& owner;
    };

    NavigationController& controller;
    std::unique_ptr<TargetWatcher> watcher;
    juce::Component::SafePointer<juce::Component> watched;
};
```

- [x] Constructor: `setInterceptsMouseClicks(false, false)`, `controller.onChanged = [this] { refresh(); }`; destructor clears `controller.onChanged`.
- [x] `refresh`: when the selected component differs from `watched`, rebuild `watcher` on it (or reset it when there is none); `repaint()`; both watcher callbacks call `owner.repaint()`.
- [x] `paint`: return unless `controller.isRingVisible()` and the selected component `isShowing()` and is not the editor itself; area = `getLocalArea(component, NavigationController::localBoundsOf(selection)).toFloat().expanded(Constants::navigationRingGap)`; adjusting draws `Color_2` at `navigationRingAdjustWidth`, navigating `Color_1` at `navigationRingWidth`, via `drawRoundedRectangle` with `navigationRingCornerRadius`.
- [x] Commit `feat(navigation): the two-state navigation ring`; tick; update Status.

## 6. The editor's root

The editor is the root level, holding the four regions the developer chose.

- [x] `python scripts/new_file.py --name NavigationRegionComponent --type cpp --dest src/Graphics/Navigation`, header:

```cpp
#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>

#include "Graphics/Components/BaseComponent.h"

/**
    A mouse-transparent level over components that share no common parent of their own, such as the
    tab row's buttons and the preset browser.

    Its children are whatever `members` returns at the moment of asking, each resolved through
    Navigable::appendResolved(), so a member hidden later simply drops out.
    Threading: message thread only.
*/
class NavigationRegionComponent  : public BaseComponent
{
public:
    explicit NavigationRegionComponent(std::function<std::vector<juce::Component*>()> members);

    [[nodiscard]] std::vector<Navigable*> getNavigationChildren() override;

private:
    std::function<std::vector<juce::Component*>()> members;
};
```

- [x] Constructor: `setInterceptsMouseClicks(false, false)`, `setNavigationRole(Role::Level)`; `getNavigationChildren` resolves each visible member with `appendResolved`.
- [x] `AddictiveAudioProcessorEditor` derives `public Navigable` after `juce::AudioProcessorEditor`, with:

```cpp
    /** The editor itself, as the root level. */
    [[nodiscard]] juce::Component& asNavigableComponent() override { return *this; }
    [[nodiscard]] Role getNavigationRole() const override { return Role::Level; }

    /** The four root regions: plugin header, tab content, modulation dock, keyboard strip. */
    [[nodiscard]] std::vector<Navigable*> getNavigationChildren() override;
```

- [x] Private members, declared after `presetBrowser` and before `testGenerator`, each with a one-line comment:

```cpp
    std::unique_ptr<NavigationRegionComponent> headerRegion;
    std::unique_ptr<NavigationRegionComponent> tabContentRegion;
```

  and after `console`, so it is destroyed first:

```cpp
    std::unique_ptr<NavigationController> navigation;
    std::unique_ptr<NavigationOverlayComponent> navigationOverlay;
```

- [x] In the constructor, after the tab buttons and `presetBrowser` exist: `headerRegion` returns the four tab buttons and `presetBrowser`; `tabContentRegion` returns `{ generateViewport, mixPanel, effectPanel, matrixPanel }`; both are `mainPanel->addAndMakeVisible`d.
- [x] `modulatorPanel->setNavigationLevel(true);` beside its other wiring.
- [x] `getNavigationChildren` resolves `headerRegion`, `tabContentRegion`, `modulatorPanel` and `keyboardStrip` in that order with `appendResolved`.
- [x] At the end of the constructor: `navigation = std::make_unique<NavigationController>(*this);`, `navigationOverlay = std::make_unique<NavigationOverlayComponent>(*navigation);`, `addAndMakeVisible(navigationOverlay.get());`.
- [x] In `resized()`: `headerRegion->setBounds(0, 0, getWidth(), Constants::headerHeight)`, `tabContentRegion->setBounds` to the same rectangle `layoutTabArea()` gives `generateViewport`, and after the `floatingLayer` lines `navigationOverlay->setBounds(getLocalBounds()); navigationOverlay->toFront(false);`.
- [x] In `keyPressed`, after the console key and before the Escape-disarm check: `if (navigation->keyPressed(key)) return true;`.
- [x] `mouseDown` begins with `navigation->mousePressed(event.originalComponent);` before its armed check, and its header doc gains `Also re-seeds keyboard navigation at the pressed component.`
- [x] Commit `feat(navigation): the editor root, its regions, and key and mouse wiring`; tick; update Status.

## 7. Documentation

- [x] Replace the conventions bullet `**There is no keyboard route *to* a focusable component yet**...` with `**The keyboard route to a component is the navigation grammar**: selection is focus, and the editor hands the controller only keys the focused component declined.`
- [x] Add `src/Graphics/Navigation/` and its four files, and `NavigationTests.cpp`, to `docs/structure.md`.
- [x] Write `docs/human-documentation/src/Graphics/Navigation/{Navigable,NavigationController,NavigationOverlayComponent,NavigationRegionComponent}.md`, and update the six existing docs named in the table.
- [x] Run `python scripts/check_comments.py` and `python scripts/check_doc_links.py`; fix every finding.
- [x] Commit `docs: keyboard navigation substrate`; tick; set Status to finished and nav-2-parameters as next.
