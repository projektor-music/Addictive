# Overtone lower bar — 3 of 4: the floating-window system

## Plan order

This is the **third** of a four-plan set written in one grilling session on 2026-09-05. The order is
fixed:

1. `2026-09-05_overtone-lower-bar-1-frame-and-locked-slot.md`
2. `2026-09-05_overtone-lower-bar-2-insert-infrastructure.md`
3. **this plan**
4. `2026-09-05_overtone-lower-bar-4-remap-insert.md`

All four share a date, so "the most recently touched plan is active" cannot distinguish them. This
plan's own Status section is the authority on where it stands.

## Status

**FINISHED 2026-09-05.** All three chapters implemented, tested and committed.

- **Plans 1 and 2 are finished.** The pop-out button exists on `HeaderComponent` and is built only
  when an occupant declares an expanded editor; it is wired to nothing until Chapter 3.
- **The tab question is settled** (2026-09-05, by the developer) — see "Settled before Chapter 1".
- **One thing the plan assumes that is not true:** there is no `createExpandedEditor()` seam on
  `HarmonicInsert`. Plan 2 moved every piece of insert metadata off that interface onto
  `InsertDescription`, which carries `hasExpandedEditor` — the flag the pop-out button is already
  built from. Whatever creates the editor will hang off the type library, not off an insert instance.
- **Chapter 1:** `FloatingLayerComponent` and `FloatingWindowConfig`, wired into `PluginEditor` as
  its frontmost child and asked to close a hidden owner's windows on every tab switch. Nine unit
  cases, three neuterings, two real bugs caught by them.
- **Chapter 2:** `FloatingWindowComponent`, and the layer opening real windows and deferring their
  closes. Six unit cases, four neuterings, one screenshot baseline.
- **Last completed:** Chapter 3. The slot's pop-out button opens its effect's editor through the
  layer and raises the one already open; the editor dies with the effect; Escape closes a focused
  window and F6 cycles focus in and out. Eight unit cases, two neuterings watched to fail.
  §22.3 rewritten, and the layer-ownership rule added to `conventions.md`.
- **Next:** nothing in this plan. `2026-09-05_overtone-lower-bar-4-remap-insert.md` is the last of
  the set. **Read this plan's Known issues first.**
- **Not done, and deliberately:** none of this has been seen or used outside the test harness. In
  particular the keyboard round trip cannot be verified headlessly and is owed a manual check.

---

## Settled before Chapter 1

**A floating editor HIDES WITH ITS OWNING TAB AND DOES NOT COME BACK.** The developer's words:
*"hide with the tab, no restore on return."* Leaving an insert's editor floating over the Mixer tab
would show a control surface for something not on screen; restoring it on return was offered and
declined.

**Because it never returns, the window is CLOSED rather than hidden.** That is an implementation
consequence of the answer rather than a second decision — the observable behaviour is identical, and
a window that is invisible forever is a leaked component and a place for keyboard focus to disappear
into.

**The layer therefore knows about OWNERS, not about tabs.** A window is opened on behalf of a
component, and any window whose owner has been destroyed or is no longer showing is closed. That
covers the tab case exactly — the four tabs are `PanelComponent`s toggled with `setVisible()`, so a
slot inside a hidden tab stops showing — and it covers an owner that went away for any other reason,
which a tab-tag would not. Nothing in the layer names a tab.

---

---

## Why this exists, and why it is not a nice-to-have

This subsystem is a **prerequisite for the remap insert**, not a general improvement scheduled
alongside it. The developer's reasoning, given verbatim during the grilling session:

> *"floating is needed for the remap, so we should implement it. I don't see why we should spend time
> trying to make the remap work without it as that won't work, there is already very little space on
> the interface, it will be essentially useless without a floating window you can open to edit the
> curve."*

**The rejected alternative was "swap the insert's editor into the generator's content area"**, with a
`createExpandedEditor()` seam so a real floating window could take over later at no loss. It lost not
on cost but on outcome: it produces work that gets thrown away rather than a stepping stone, because
the in-place surface would never be the thing that ships. The planning session had recommended it and
was wrong about the trade — that recommendation had costed the floating system as "a whole subsystem
the demo does not otherwise need," which understates how badly a 182 px slot serves a 512-point curve.

The concrete number behind that: a remap curve drawn in a compact slot gets **0.36 px per harmonic**.

---

## Decisions this plan inherits

From the 2026-09-05 grilling session; full reasoning in `docs/plugin-vision.md` §22.8.

- **Pop-out editors only, not detach-in-place.** A floating window hosts a *second, larger*
  presentation while the compact face **stays in its slot**. §22.3's wording implies detach-in-place
  (a panel leaves its slot), and §4.3's implies pop-out; they are different features. Only pop-out is
  built here, because an insert that detached would leave a hole in the very signal-flow diagram the
  bar exists to draw. Detach-in-place shares this overlay layer, so adding it later for the Modulator
  Panel is cheap rather than a rewrite.
- **An overlay child inside the plugin editor, not an OS window.** §22.3 already stages "detach to its
  own OS window" as a later, conditional step — *"only if JUCE supports it cleanly (no hacks)"*.
- **Many windows at once, cascading from centre, click-to-front.** Chosen over one-at-a-time because
  §4.3's effect editors will land in this same layer and comparing two of them side by side is an
  obvious want there; building single-window now means revisiting z-order and cross-window focus
  later, and §10 demands keyboard reachability across them either way. A **slot-anchored** spawn
  variant was offered and declined.
- **Geometry is session state, not preset state.** §4.3 already draws this line for the patcher's
  pan/zoom, and a preset that rearranged the user's windows would be a surprise.

---

## Files to be touched

**Created**

| File | What it is |
|---|---|
| `src/Graphics/Components/General/FloatingLayerComponent.h/.cpp` | The overlay host: owns windows, z-order, cascade, bounds clamping |
| `src/Graphics/Components/General/FloatingWindowComponent.h/.cpp` | One window: title bar drag, resize, close, content hosting |
| `src/Graphics/Configs/Components/FloatingWindowConfig.h` | Default size, min size, cascade offset, resize-grip size |
| `src/Tests/UnitTests/FloatingLayerTests.cpp` | Spawn, cascade, z-order, bounds clamping, close |
| `src/Tests/UnitTests/FloatingWindowTests.cpp` | Drag, resize, min size, content sizing |
| `docs/human-documentation/src/Graphics/Components/General/FloatingLayerComponent.md` | Mirrored doc |
| `docs/human-documentation/src/Graphics/Components/General/FloatingWindowComponent.md` | Mirrored doc |

**Modified**

| File | Change |
|---|---|
| `src/PluginEditor.h/.cpp` | Owns the layer, sized to the whole editor, kept frontmost |
| `src/Graphics/Components/General/PanelComponent.h/.cpp` | `setFloating()` gains real meaning; document the split |
| `src/Generate/Overtone/Units/InsertSlotComponent.h/.cpp` | Pop-out button asks the layer to open an editor |
| `src/Graphics/Configs/ConfigKeys.h`, `ConfigFactory.h/.cpp` | The new config type |
| `docs/plugin-vision.md` §22.3 | Record that pop-out shipped and detach-in-place did not |
| `docs/structure.md`, `docs/glossary.md`, `docs/conventions.md` | New files, terms, the layer-ownership rule |

---

## Chapter 1 — the overlay layer

`FloatingLayerComponent` is a transparent child of `PluginEditor` covering the entire editor, kept at
the front of the child order. It owns every floating window and nothing else.

**Design pattern.** A single always-present host with an owned list, rather than windows parenting
themselves to whatever component opened them. One owner is what makes z-order, cascade placement and
bounds clamping answerable in one place — and what stops a window dying because the component that
spawned it was rebuilt underneath it, which is a real hazard here since a slot's face is rebuilt
whenever its occupant changes.

**Mouse transparency is the first thing to get right.** The layer covers the whole editor, so it must
not swallow clicks where there is no window: `setInterceptsMouseClicks(false, true)` — false for
itself, true for children. Getting this wrong makes the entire plugin unclickable, which is also the
easiest thing to test.

**Bounds clamping.** A window is constrained so its **title bar** stays inside the editor. Clamping the
whole frame would make a window larger than the editor unmovable; clamping nothing would let a user
lose a window off-screen with no way back. The title bar is the part that must stay reachable.

**Contract once done.** The layer's public surface is roughly:

```cpp
    /** Opens `content` in a new window titled `title`, cascaded from the last. Returns its id. */
    WindowId open(std::unique_ptr<juce::Component> content, const juce::String& title);

    /** Closes one window, or all of them. Safe to call for an id that is already gone. */
    void close(WindowId id);
    void closeAll();

    /** Brings a window to the front of the layer's own child order. */
    void bringToFront(WindowId id);
```

The layer takes **ownership of the content**, which is what lets a slot open an editor and then stop
caring about it.

### Checkboxes

- [x] **Tests first.** `src/Tests/UnitTests/FloatingLayerTests.cpp`:
  - [x] With no windows open, a click at any point passes through the layer to what is beneath it.
  - [x] `open()` places the first window centred and each subsequent one offset by the cascade step.
  - [x] A cascade that would run off the edge wraps back rather than marching off-screen — swept
        across 200 indices rather than sampled, since one index that fits says nothing about the
        twentieth.
  - [x] `bringToFront()` reorders — asserted through JUCE's child order, which IS the z-order, rather
        than through a simulated click that only proves the order where it lands.
  - [x] A window dragged hard toward an edge keeps its title bar inside the editor bounds, including
        a window LARGER than the editor, which a whole-frame clamp would make unmovable.
  - [x] `close()` on an already-closed id is a no-op, not a crash.
  - [x] Resizing the editor smaller re-clamps open windows.
  - [x] Four cases the list did not ask for: a null content is refused; an ownerless window survives
        while a deleted owner's does not; a hidden owner's window closes and **does not come back**;
        and `findWindowForOwner()` answers.
- [x] Build `FloatingLayerComponent`, and `FloatingWindowConfig` with it — the layer needs the
      default size and cascade step to place a window before the window type exists.
- [x] Add it to `PluginEditor`, sized to the full editor and kept frontmost across `resized()`, and
      have every tab callback close windows whose owner has just stopped being visible.
- [x] `run_unit_tests.py` green; every existing screenshot unchanged.
- [x] Commit.

---

## Chapter 2 — the window itself

`FloatingWindowComponent` derives `PanelComponent`, so it gets the header, the border, the padding and
the config-driven styling for free, and it sets `setFloating(true)` so the header draws its floating
variant — which is what that existing flag was always for.

**This is where `PanelComponent::setFloating()` stops being decorative.** Today it is a flag plus a
header restyle (`PanelComponent.cpp:144-149`) and nothing else. Its doc comment must be updated to say
what floating now *means* and, importantly, what it still does **not** mean: setting it on an ordinary
laid-out panel does not detach that panel, because detach-in-place was not built. A future reader
finding the flag will otherwise assume it does.

**Composition, not inheritance, for content.** The window holds a `unique_ptr<Component>` and sizes it
to the content bounds. An editor therefore knows nothing about windows — which is what keeps
`createExpandedEditor()` reusable if §4.3's effects, or a later detach-in-place feature, want the same
content in a different host.

**Resize.** A grip in the bottom-right corner, with a minimum size from config. `juce::ResizableCorner`
plus a `ComponentBoundsConstrainer` is the vendored-JUCE way and should be preferred over hand-rolling
drag arithmetic — check `lib/JUCE/modules/juce_gui_basics/` for the current API rather than recalling it.

**Drag.** Press-and-drag anywhere on the header that is not a button. `juce::ComponentDragger`, again
from the vendored copy.

### Checkboxes

- [x] **Tests first.** `src/Tests/UnitTests/FloatingWindowTests.cpp`:
  - [x] Content is sized to the content bounds, respecting header height and padding.
  - [x] Dragging the header moves the window by the drag delta.
  - [x] Dragging a header **button** does not move the window.
  - [x] A drag begun on the CONTENT does not move it either — not on the list, and the case that
        matters most once a real editor is inside one.
  - [x] Resizing below the configured minimum clamps instead of inverting.
  - [x] Close destroys the content, asserted via a content object that records its destruction —
        **and that the close is DEFERRED**, since doing it inside the button's own click is the
        plugin's only crash bug's exact shape.
  - [x] Pressing a window raises it, including a press on its content.
- [x] Build `FloatingWindowComponent`. `FloatingWindowConfig` and its registration landed in
      Chapter 1, which needed its numbers to place a window at all.
- [x] Update `PanelComponent::setFloating()`'s doc comment to say what floating means now and what it
      still does not mean.
- [x] Screenshot baseline of a window with placeholder content.
- [x] Commit.

---

## Chapter 3 — wiring, focus, and the tab question

The pop-out button on an occupied slot's header calls `layer.open(insert.createExpandedEditor(), name)`.
The slot keeps no pointer to the window: reopening while one is already open should **bring the
existing one to front** rather than spawn a duplicate, so the layer needs a way to answer "is there
already a window for this owner". A small owner-key map on the layer is enough.

**§10 keyboard model.** Keyboard reachability is a build-early obligation, not a follow-up:

- A dedicated shortcut cycles focus **into** the frontmost floating window and back out.
- Escape closes the focused window.
- Tab order inside a window stays inside it while it has focus, so a window is not a hole in the
  editor's navigation.

**Open sub-decision — confirm before implementing this chapter.** What happens to a floating insert
editor when the user switches away from the OSC tab? Two coherent answers:

- **Hide with the owning tab, restore on return** *(recommended)*. The editor belongs to a component
  that is itself hidden, so leaving it floating over the Mixer tab shows a control surface for
  something not on screen. Restoring on return keeps the workflow.
- **Persist across tabs.** Lets a user keep a remap curve visible while working in the mixer, which is
  a real cross-referencing want.

This is a genuine fork with no obviously-wrong side, so it is flagged rather than decided. It affects
the layer's API (windows would need an owning-tab tag) so answer it before Chapter 1 is finalised, not
here.

### Checkboxes

- [x] Confirm the tab-visibility decision above — settled before Chapter 1 and implemented there.
- [x] **Tests first.** `src/Tests/UnitTests/InsertEditorWindowTests.cpp`:
  - [x] The pop-out button opens exactly one window; pressing it again brings that one to front.
  - [x] Closing the window and pressing again opens a fresh one.
  - [x] Removing the effect while its editor is open closes the editor — **and replacing it does
        too**, which is not on the list and is the case that would have leaked an editor onto a
        different effect.
  - [x] An effect declaring no expanded editor gets no pop-out button at all.
  - [x] Escape closes the focused window, and every other key passes through it.
  - [x] The focus shortcut reports whether it has anywhere to go, and a window is a keyboard focus
        container. **Whether focus actually LANDS is not headless-testable** — see Known issues.
  - [x] The tab-visibility rule, asserted directly in `FloatingLayerTests` where it was implemented.
- [x] Wire the slot's pop-out button. The owner lookup the layer already had is the "owner-key map"
      the chapter asks for, so nothing was added for it.
- [x] Implement the keyboard model.
- [x] Update §22.3 in `docs/plugin-vision.md`: pop-out shipped, detach-in-place did not, and the two
      are different features.
- [x] Update `docs/structure.md`, both mirrored docs, `docs/glossary.md` and `docs/conventions.md`.
- [x] `check_comments.py` and `check_doc_links.py` at 0.
- [x] Commit.

---

## Known issues

*(Append anything found during implementation. This plan is finished; what is here is the first input
to whatever comes next.)*

**From Chapter 3, 2026-09-05.**

- **The `createExpandedEditor()` seam this plan assumes does not exist and never could.** Plan 2 moved
  every piece of insert metadata off `HarmonicInsert` onto `InsertDescription`, because the engine
  owns each instance privately and on the audio thread — so there is nothing on screen to call such a
  method on. `InsertLibrary::createEditor(type)` is where it went, beside the `hasExpandedEditor` flag
  that decides whether a slot even shows the button.
- **Whether keyboard focus LANDS is not headless-testable**, and is stated rather than skipped:
  `grabKeyboardFocus()` does nothing without a window peer. That is the same peer requirement that
  made `isShowing()` the wrong predicate in Chapter 1. **The F6 round trip is owed a manual check.**
- **F6 is an unjustified feel choice.** It is the platform-conventional "cycle panes" key and nothing
  depends on it; a DAW that already claims it would be reason to change it.
- **Right-click on a slot header and the pop-out button are now both spent.** §22.6's per-parameter
  popup owns right-click on parameter controls; the header owns right-click for move-left/right; the
  pop-out owns the editor. A later per-slot action has nowhere obvious left to go.
- **`EffectsStripComponent`'s library argument lost its default.** `check_comments.py`'s signature
  parser cannot match a `@param` past a default argument containing parentheses
  (`= HarmonicInsertTypeInfo::shipping()`), and reported a name mismatch that was not real. Removing
  the default is the better code anyway — every caller states its library — but the blind spot is
  worth knowing before adding another such default.
- **Nothing here has been used.** The shipping library is empty, so the pop-out path runs only in
  tests until the remap insert lands.

**From Chapter 2, 2026-09-05.**

- **`resized()` chained `PanelComponent::resized()` FIRST, and it was silently wrong.** The reasoning
  was that the base's pass places the header and so decides the content band. It does not —
  `getContentTop()` reads the header's *config* height. What chaining it first actually did was run
  the base's child-visibility sweep while the resize grip was still at (0, 0), so the grip was hidden
  as "inside the header" and never drew. **Nothing failed.** Only the screenshot showed it, and only
  after its corner pixels were counted rather than eyeballed.
- **The resize grip is drawn by JUCE's LookAndFeel in hardcoded `lightgrey`/`darkgrey`.** It is the
  one mark on screen that will not follow a skin. Left as-is: the fix is a LookAndFeel override whose
  scope is wider than this window.
- **A window's close is deferred through an `AsyncUpdater`**, and `handleUpdateNowIfNeeded()` is
  re-exposed publicly on the layer so a caller that needs the window gone deterministically does not
  have to pump the message loop.
- **The layer re-clamps in `childBoundsChanged()`**, not inside the drag. The drag deliberately passes
  no constrainer, because keeping the title bar reachable is the layer's rule in the layer's
  coordinates — a constrainer on the window would clamp against a second, disagreeing set of limits.
- **The screenshot baseline hosts a plain placeholder**, so it holds the chrome and says nothing about
  how a real editor will sit inside one.

**From Chapter 1, 2026-09-05.**

- **`juce::Component::isShowing()` is the wrong predicate for "is the owner's tab shown", and was the
  first implementation.** It walks to the top of the hierarchy and then requires a window PEER, so it
  answers false for every component in a headless render — it would have closed every open window
  during a screenshot pass or a unit test. Replaced with a parent-chain visibility walk. Caught by a
  test, not by review.
- **That walk then reported a NULL owner as visible**, because a loop over parents falls straight
  through on null — the opposite of what a destroyed owner means. Also caught by a test.
- **The layer is told, not observing.** `closeWindowsWithHiddenOwner()` is called from each of the
  editor's four tab callbacks. Anything else that hides an owner without going through those will
  leave a window open over a hidden tab until the next switch.
- **`FloatingWindowConfig` was written in this chapter, not the next**, because the layer needs the
  default size and the cascade step before a window type exists. `resizeGripSize` has no consumer
  until then.
- **Every value in that config is an untuned feel value**, 520x300 included — nothing has been drawn
  in a window yet.

- Detach-in-place is deliberately not built. §22.3 promises it for the Modulator Panel; that promise is
  unmet after this plan and the vision text must say so rather than reading as delivered.
