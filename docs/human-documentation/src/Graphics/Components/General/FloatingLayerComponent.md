# FloatingLayerComponent

## Related docs
- [`docs/human-documentation/src/Graphics/Configs/Components/FloatingWindowConfig.md`](docs/human-documentation/src/Graphics/Configs/Components/FloatingWindowConfig.md) — the numbers it places windows by
- [`docs/human-documentation/src/PluginEditor.md`](docs/human-documentation/src/PluginEditor.md) — the only thing that owns one
- [`docs/human-documentation/src/Graphics/Components/General/PanelComponent.md`](docs/human-documentation/src/Graphics/Components/General/PanelComponent.md) — where `floating` has lived until now
- [`docs/glossary.md#pop-out-editor--detach-in-place`](docs/glossary.md#pop-out-editor--detach-in-place)

## Role
The transparent overlay every floating window lives in: one owner for z-order, cascade placement,
bounds clamping, and the rule that a window dies with the thing it belongs to.

## Design reasoning

**One owner, not many.** A window could parent itself to whatever component opened it. It does not,
and that is the whole design: z-order, cascade placement and bounds clamping are each answerable in
exactly one place only if one object holds them all. The decisive argument is lifetime — a window
parented to its opener dies when that opener is rebuilt, and an insert slot rebuilds its entire face
every time its occupant changes. A window would vanish mid-edit for a reason the user did nothing to
cause.

**Mouse transparency is the first thing to get right, and the cheapest thing to get wrong.** The
layer covers the whole editor, so `setInterceptsMouseClicks(false, true)` — false for itself, true
for children. Backwards, the entire plugin becomes unclickable: every panel, every knob. It has its
own test for that reason, asked of the flag rather than of a simulated click, because a click only
proves the behaviour at the point it lands.

**A window belongs to an OWNER, and dies with it.** `closeWindowsWithHiddenOwner()` closes any window
whose owner has been destroyed or is no longer visible. That covers the tab case exactly — the four
tabs are panels toggled with `setVisible()`, so a slot inside a hidden one stops being visible — and
it covers an owner that went away for any other reason, which a tab tag would not. **Nothing here
names a tab.**

**A hidden owner's window is closed, not hidden.** The developer settled that a floating editor hides
with its tab and *does not come back*: *"hide with the tab, no restore on return."* Given that, a
window kept alive but invisible forever is a leaked component and somewhere for keyboard focus to
disappear into. The observable behaviour is identical either way, so the version with nothing left
over wins.

**`juce::Component::isShowing()` is the obvious predicate and is wrong.** It walks to the top of the
hierarchy and then requires a window *peer*, so it answers false for every component in a headless
render — which would close every open window during a screenshot pass or a unit test. What this
actually needs to know is whether the owner sits on a tab that is currently shown, which is a
visibility question about the parent chain and has nothing to do with peers. Hence
`isVisibleThroughParents()`. Its null case is stated explicitly, because a loop that simply walks
parents falls through on null and reports *true* — the opposite of what a destroyed owner means, and
a bug the tests caught rather than review.

**Ids, not pointers, and never reused.** A caller holding an id after its window is gone is the
normal case, not an error: nothing tells the opener that the user pressed close. Every method
answers benignly for a stale id.

**The layer owns the content.** That is what lets a slot open an editor and then stop caring about
it — no back-pointer to keep valid, nothing to clean up when the slot's face is rebuilt.

**Z-order is JUCE's child order, and is not tracked separately.** `bringToFront()` raises the
component, and that *is* the state change. A parallel order list would be a second source of truth
for something JUCE already answers.

**Clamping keeps the TITLE BAR inside the editor, not the frame.** Clamping the whole frame makes a
window larger than the editor unmovable; clamping nothing lets a user lose a window off-screen with
no way back. The title bar is the part that has to stay reachable, because it is the part you drag.
`resized()` re-clamps, because the editor shrinking is exactly the case that strands a window without
the user having dragged anything.

**The cascade wraps rather than clamping.** Clamping would stack every window past the fourth in one
corner; wrapping keeps producing distinguishable positions however many are opened.

**Placement and clamping are pure statics**, so both rules can be swept across every size and index
rather than sampled at whatever size a component happened to be given — the same split the chain
strip's slot arithmetic already makes.

**Geometry is session state.** Nothing here is written to a preset. A preset that rearranged the
user's windows would be a surprise, and the patcher's pan/zoom already draws the same line.

## History & evolution

**Created 2026-09-05**, as the first chapter of the floating-window system. It has no prior form.

**The system exists because the remap insert needs it, not as a general improvement.** The developer's
words: *"floating is needed for the remap … there is already very little space on the interface, it
will be essentially useless without a floating window you can open to edit the curve."* The rejected
alternative was swapping an insert's editor into the generator's content area behind a seam, so a real
floating window could take over later. It lost on outcome rather than cost: the in-place surface would
never have been the thing that ships, so it produces work that gets thrown away. The number behind it
is that a remap curve in a compact slot gets **0.36 px per harmonic**.

**Pop-out only; detach-in-place was not built.** A floating window hosts a *second, larger*
presentation while the compact face stays in its slot. An insert that detached would leave a hole in
the very signal-flow diagram the bar exists to draw. The two are different features that both get
called "floating", and this layer is reusable for the other one.

**An overlay child, not an OS window.** `docs/plugin-vision.md` §22.3 already stages a real OS window
as a later, conditional step — *"only if JUCE supports it cleanly (no hacks)"*.

## Open questions / friction with Plugin-vision

- **Nothing places an effect with an editor yet.** The shipping library is empty, so the preview-band path
  is exercised only by tests until the remap insert lands.
- **The keyboard model is built and only half-verified.** `toggleWindowFocus()` reports whether it had
  anywhere to go, a window is a keyboard focus container, and Escape closes one. Whether focus
  actually lands cannot be checked headlessly — `grabKeyboardFocus()` needs a window peer — so that
  round trip is owed a manual check.
- **`closeWindowsWithHiddenOwner()` is called, not observed.** The editor calls it after a tab switch.
  Anything else that hides an owner without going through those callbacks will leave a window open
  over a hidden tab until the next switch.

## Reference

- `WindowId` — identifies one open window. A counter; never reused.
- `invalidWindowId` — the id no window has. Returned when an open is refused.
- `FloatingLayerComponent()` — mouse-transparent for itself, opaque for its children.
- `~FloatingLayerComponent()` — closes every window explicitly, so the order is stated.
- `resized()` — re-clamps every open window.
- `open(content, title, owner)` — takes ownership of the content, cascades, clamps, returns an id.
- `close(id)` — closes one window. A no-op for an id that is already gone.
- `closeAll()` — closes every window.
- `closeWindowsWithHiddenOwner()` — closes windows whose owner is destroyed or not visible.
- `bringToFront(id)` — raises the window in JUCE's child order.
- `getWindowCount()` — how many are open.
- `getWindow(id)` — the window with that id, or nullptr.
- `findWindowForOwner(owner)` — the first window opened for that owner, or `invalidWindowId`.
- `requestClose(id)` — queues a close for after the current callback. What a window's own X uses.
- `handleUpdateNowIfNeeded()` — re-exposed from `AsyncUpdater`, so a caller can force the queue.
- `toggleWindowFocus()` — focus into the frontmost window, or out of one that has it.
- `aWindowHasFocus()` — whether any open window holds keyboard focus.
- `childBoundsChanged(child)` — re-clamps a window that has just been dragged or resized.
- `handleAsyncUpdate()` *(private)* — runs the queued closes.
- `cascadePosition(layerSize, windowSize, index, step)` — pure; where the nth window goes.
- `clampToLayer(bounds, layerSize, titleBarHeight)` — pure; the least move keeping the title bar in.
- `isVisibleThroughParents(component)` — pure; visibility up the chain, with no peer requirement.
- `Entry` *(private)* — one window: its id, the component, its owner `SafePointer`, and `hasOwner`.
- `indexOf(id)` *(private)* — the index of an entry, or -1.
- `windows`, `nextId` *(private)* — the open windows and the id counter.

## Source files

**Documents this file:**
- [`src/Graphics/Components/General/FloatingLayerComponent.h`](src/Graphics/Components/General/FloatingLayerComponent.h)
- [`src/Graphics/Components/General/FloatingLayerComponent.cpp`](src/Graphics/Components/General/FloatingLayerComponent.cpp)

**Related — source for files this doc refers to:**
- [`src/Graphics/Configs/Components/FloatingWindowConfig.h`](src/Graphics/Configs/Components/FloatingWindowConfig.h)
- [`src/PluginEditor.h`](src/PluginEditor.h)
- [`src/PluginEditor.cpp`](src/PluginEditor.cpp)

## Why a window can report its own close

A caller that tracks whether its window is open, like the console, has to hear about a close the user made, so open() takes an onClosed called by every user-driven close path but not by closeAll() or the layer's destruction.


## focusWindow (2026-10-04)

`focusWindow()` gives one window keyboard focus, so a window opened by a key press takes the selection with it.

`open()` sizes a window to a content that already has a size, and leaves one without at the config's default, which keeps the LFO, insert, console and manual windows unchanged.

Since 2026-10-18 the layer also owns detached windows and keeps their ids, so every opener keeps asking the layer by id, and a detached window closes only with its owner's destruction.
